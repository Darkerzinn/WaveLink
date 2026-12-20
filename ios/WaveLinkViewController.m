#import "WaveLinkViewController.h"

#import <arpa/inet.h>
#import <AVFoundation/AVFoundation.h>
#import <errno.h>
#import <netinet/in.h>
#import <sys/select.h>
#import <sys/socket.h>
#import <sys/time.h>
#import <unistd.h>

#define WAVELINK_DISCOVERY_GROUP "239.255.74.73"
#define WAVELINK_DISCOVERY_PORT 49770U
#define WAVELINK_DATA_PORT 49771U
#define WAVELINK_SAMPLE_RATE 44100U
#define WAVELINK_FRAMES_PER_PACKET 441U
#define WAVELINK_PCM_BYTES (WAVELINK_FRAMES_PER_PACKET * 2U)
#define WAVELINK_AUDIO_HEADER_BYTES 16U
#define WAVELINK_AUDIO_PACKET_BYTES (WAVELINK_AUDIO_HEADER_BYTES + WAVELINK_PCM_BYTES)
#define WAVELINK_AUDIO_QUEUE_BUFFER_BYTES 4410U

static const uint8_t kDiscoveryQuery[] = "WAVECUE_DISCOVER_V1";
static const uint8_t kSubscribePacket[8] = { 'W', 'V', 'C', '1', 1, 1, 0, 0 };
static const uint8_t kAudioMagic[4] = { 'W', 'V', 'C', '1' };
static const char kDiscoveryResponsePrefix[] = "WAVECUE_SERVER_V1|";

@interface WaveLinkViewController ()
@property(nonatomic, strong) UILabel *titleLabel;
@property(nonatomic, strong) UIImageView *appIconView;
@property(nonatomic, strong) UIView *serverCard;
- (void)applyAppearance;
- (void)fillAudioBuffer:(AudioQueueBufferRef)buffer;
- (void)appendPCMBytes:(const uint8_t *)bytes length:(size_t)length;
- (BOOL)ensureAudioQueue;
- (void)disposeAudioQueue;
- (BOOL)isStopping;
- (void)setStatus:(NSString *)status server:(NSString *)server;
@end

static uint16_t ReadUInt16BE(const uint8_t *bytes)
{
    return (uint16_t)(((uint16_t)bytes[0] << 8) | (uint16_t)bytes[1]);
}

static uint32_t ReadUInt32BE(const uint8_t *bytes)
{
    return ((uint32_t)bytes[0] << 24) |
           ((uint32_t)bytes[1] << 16) |
           ((uint32_t)bytes[2] << 8) |
           (uint32_t)bytes[3];
}

static void WaveLinkAudioCallback(void *userData,
                                 AudioQueueRef queue,
                                 AudioQueueBufferRef buffer)
{
    WaveLinkViewController *controller = (__bridge WaveLinkViewController *)userData;
    [controller fillAudioBuffer:buffer];
    AudioQueueEnqueueBuffer(queue, buffer, 0, NULL);
}

@implementation WaveLinkViewController

- (instancetype)init
{
    self = [super init];
    if (self != nil) {
        pthread_mutex_init(&_stateMutex, NULL);
        pthread_mutex_init(&_audioMutex, NULL);
        _stopping = 0;
        _workerRunning = 0;
        _audioQueue = NULL;
        _ringReadIndex = 0;
        _ringWriteIndex = 0;
        _ringUsedBytes = 0;
        _hasSequence = 0;
    }
    return self;
}

- (void)dealloc
{
    [self disposeAudioQueue];
    pthread_mutex_destroy(&_audioMutex);
    pthread_mutex_destroy(&_stateMutex);
}

- (void)viewDidLoad
{
    [super viewDidLoad];
    self.title = @"WaveLink";
    self.view.opaque = YES;

    self.titleLabel = [[UILabel alloc] initWithFrame:CGRectZero];
    self.titleLabel.text = @"WaveLink";
    self.titleLabel.font = [UIFont boldSystemFontOfSize:25.0];
    self.titleLabel.adjustsFontSizeToFitWidth = YES;
    [self.view addSubview:self.titleLabel];

    self.appIconView = [[UIImageView alloc] initWithFrame:CGRectZero];
    self.appIconView.image = [UIImage imageNamed:@"Icon-60"];
    self.appIconView.contentMode = UIViewContentModeScaleAspectFit;
    self.appIconView.layer.cornerRadius = 7.0;
    self.appIconView.clipsToBounds = YES;
    self.appIconView.accessibilityLabel = @"WaveLink";
    [self.view addSubview:self.appIconView];

    _statusLabel = [[UILabel alloc] initWithFrame:CGRectZero];
    _statusLabel.text = @"Pronto. Toque em Conectar para iniciar.";
    _statusLabel.font = [UIFont systemFontOfSize:16.0];
    _statusLabel.numberOfLines = 3;
    [self.view addSubview:_statusLabel];

    self.serverCard = [[UIView alloc] initWithFrame:CGRectZero];
    self.serverCard.layer.cornerRadius = 8.0;
    self.serverCard.layer.borderWidth = 0.5;
    [self.view addSubview:self.serverCard];

    _serverLabel = [[UILabel alloc] initWithFrame:CGRectZero];
    _serverLabel.text = @"Nenhum servidor conectado";
    _serverLabel.font = [UIFont systemFontOfSize:14.0];
    _serverLabel.numberOfLines = 3;
    [self.serverCard addSubview:_serverLabel];

    _toggleButton = [UIButton buttonWithType:UIButtonTypeSystem];
    [_toggleButton setTitle:@"Conectar" forState:UIControlStateNormal];
    [_toggleButton setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    _toggleButton.titleLabel.font = [UIFont boldSystemFontOfSize:17.0];
    _toggleButton.layer.cornerRadius = 8.0;
    _toggleButton.clipsToBounds = YES;
    [_toggleButton addTarget:self action:@selector(togglePlayback) forControlEvents:UIControlEventTouchUpInside];
    [self.view addSubview:_toggleButton];

    _hintLabel = [[UILabel alloc] initWithFrame:CGRectZero];
    _hintLabel.text = @"Descoberta automática ou IP manual em Ajustes. Áudio PCM mono, 44,1 kHz.";
    _hintLabel.font = [UIFont systemFontOfSize:12.0];
    _hintLabel.numberOfLines = 3;
    [self.view addSubview:_hintLabel];
    [self applyAppearance];
}

- (void)viewWillAppear:(BOOL)animated
{
    [super viewWillAppear:animated];
    [self applyAppearance];
}

- (void)viewDidLayoutSubviews
{
    [super viewDidLayoutSubviews];
    CGFloat width = CGRectGetWidth(self.view.bounds);
    CGFloat height = CGRectGetHeight(self.view.bounds);
    if (width >= height) {
        CGFloat margin = 22.0;
        CGFloat rightX = width * 0.52;
        CGFloat leftWidth = rightX - 2.0 * margin;
        CGFloat rightWidth = width - rightX - margin;
        self.appIconView.hidden = NO;
        self.appIconView.frame = CGRectMake(margin, 17.0, 34.0, 34.0);
        self.titleLabel.frame = CGRectMake(margin + 46.0, 16.0, leftWidth - 46.0, 36.0);
        _statusLabel.frame = CGRectMake(margin, 59.0, leftWidth, 86.0);
        _hintLabel.frame = CGRectMake(margin, height - 58.0, leftWidth, 48.0);
        self.serverCard.frame = CGRectMake(rightX, 42.0, rightWidth, 92.0);
        _serverLabel.frame = CGRectMake(12.0, 8.0, rightWidth - 24.0, 76.0);
        _toggleButton.frame = CGRectMake(rightX, 153.0, rightWidth, 50.0);
        _statusLabel.textAlignment = NSTextAlignmentLeft;
        _serverLabel.textAlignment = NSTextAlignmentLeft;
        _hintLabel.textAlignment = NSTextAlignmentLeft;
    } else {
        CGFloat margin = 24.0;
        CGFloat contentWidth = width - 2.0 * margin;
        self.appIconView.hidden = YES;
        self.titleLabel.frame = CGRectMake(margin, 25.0, contentWidth, 38.0);
        _statusLabel.frame = CGRectMake(margin + 4.0, 78.0, contentWidth - 8.0, 80.0);
        self.serverCard.frame = CGRectMake(margin, 176.0, contentWidth, 78.0);
        _serverLabel.frame = CGRectMake(12.0, 7.0, contentWidth - 24.0, 64.0);
        _toggleButton.frame = CGRectMake(margin, 274.0, contentWidth, 50.0);
        _hintLabel.frame = CGRectMake(margin + 5.0, 344.0, contentWidth - 10.0, 58.0);
        self.titleLabel.textAlignment = NSTextAlignmentCenter;
        _statusLabel.textAlignment = NSTextAlignmentCenter;
        _serverLabel.textAlignment = NSTextAlignmentCenter;
        _hintLabel.textAlignment = NSTextAlignmentCenter;
    }
}

- (void)applyAppearance
{
    BOOL dark = [[NSUserDefaults standardUserDefaults] boolForKey:@"WaveLinkDarkModeEnabled"];
    UIColor *background = dark ? [UIColor colorWithWhite:0.08 alpha:1.0] : [UIColor whiteColor];
    UIColor *card = dark ? [UIColor colorWithWhite:0.14 alpha:1.0] : [UIColor colorWithWhite:0.98 alpha:1.0];
    UIColor *primary = dark ? [UIColor colorWithWhite:0.95 alpha:1.0] : [UIColor colorWithWhite:0.12 alpha:1.0];
    UIColor *secondary = dark ? [UIColor colorWithWhite:0.72 alpha:1.0] : [UIColor colorWithWhite:0.35 alpha:1.0];
    UIColor *border = dark ? [UIColor colorWithWhite:0.27 alpha:1.0] : [UIColor colorWithWhite:0.86 alpha:1.0];
    UIColor *accent = [UIColor colorWithWhite:0.20 alpha:1.0];
    self.view.backgroundColor = background;
    self.view.tintColor = accent;
    self.titleLabel.textColor = primary;
    _statusLabel.textColor = secondary;
    self.serverCard.backgroundColor = card;
    self.serverCard.layer.borderColor = border.CGColor;
    _serverLabel.textColor = primary;
    _toggleButton.backgroundColor = accent;
    _hintLabel.textColor = secondary;
    if (self.tabBarController != nil) {
        self.tabBarController.tabBar.barTintColor = dark ? [UIColor colorWithWhite:0.10 alpha:1.0] : [UIColor whiteColor];
        self.tabBarController.tabBar.tintColor = accent;
        self.tabBarController.tabBar.translucent = NO;
    }
}

- (BOOL)isStopping
{
    int stopping;
    pthread_mutex_lock(&_stateMutex);
    stopping = _stopping;
    pthread_mutex_unlock(&_stateMutex);
    return stopping != 0;
}

- (void)setStatus:(NSString *)status server:(NSString *)server
{
    NSString *statusCopy = [status copy];
    NSString *serverCopy = [server copy];
    dispatch_async(dispatch_get_main_queue(), ^{
        self->_statusLabel.text = statusCopy;
        self->_serverLabel.text = serverCopy;
    });
}

- (void)togglePlayback
{
    pthread_mutex_lock(&_stateMutex);
    if (_workerRunning) {
        _stopping = 1;
        pthread_mutex_unlock(&_stateMutex);
        [_toggleButton setTitle:@"Encerrando…" forState:UIControlStateNormal];
        [self setStatus:@"Parando a recepção…" server:@"" ];
        return;
    }

    _stopping = 0;
    _workerRunning = 1;
    pthread_mutex_unlock(&_stateMutex);

    [_toggleButton setTitle:@"Parar" forState:UIControlStateNormal];
    [self setStatus:@"Iniciando conexão…" server:@"Nenhum servidor conectado"] ;

    dispatch_async(dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0), ^{
        [self runDiscoveryAndPlayback];
    });
}

- (BOOL)discoverOnSocket:(int)socketFD
               address:(struct sockaddr_in *)serverAddress
             serverName:(NSString **)serverName
{
    struct sockaddr_in groupAddress;
    struct sockaddr_in sourceAddress;
    socklen_t sourceLength;
    fd_set readable;
    struct timeval timeout;
    uint8_t response[512];
    ssize_t received;
    int selected;

    memset(&groupAddress, 0, sizeof(groupAddress));
    groupAddress.sin_family = AF_INET;
    groupAddress.sin_port = htons(WAVELINK_DISCOVERY_PORT);
    if (inet_pton(AF_INET, WAVELINK_DISCOVERY_GROUP,
                  &groupAddress.sin_addr) != 1) {
        return NO;
    }

    if (sendto(socketFD, kDiscoveryQuery, sizeof(kDiscoveryQuery) - 1U, 0,
               (const struct sockaddr *)&groupAddress,
               (socklen_t)sizeof(groupAddress)) !=
        (ssize_t)(sizeof(kDiscoveryQuery) - 1U)) {
        return NO;
    }

    FD_ZERO(&readable);
    FD_SET(socketFD, &readable);
    timeout.tv_sec = 1;
    timeout.tv_usec = 0;
    selected = select(socketFD + 1, &readable, NULL, NULL, &timeout);
    if (selected <= 0) {
        return NO;
    }

    sourceLength = (socklen_t)sizeof(sourceAddress);
    received = recvfrom(socketFD, response, sizeof(response), 0,
                        (struct sockaddr *)&sourceAddress, &sourceLength);
    if (received <= (ssize_t)(sizeof(kDiscoveryResponsePrefix) - 1U)) {
        return NO;
    }
    if (memcmp(response, kDiscoveryResponsePrefix,
                sizeof(kDiscoveryResponsePrefix) - 1U) != 0) {
        return NO;
    }

    NSString *text = [[NSString alloc] initWithBytes:response
                                               length:(NSUInteger)received
                                             encoding:NSUTF8StringEncoding];
    if (text == nil) {
        return NO;
    }
    NSArray *parts = [text componentsSeparatedByString:@"|"];
    if (parts.count != 3U || ![parts[0] isEqualToString:@"WAVECUE_SERVER_V1"]) {
        return NO;
    }

    unsigned long portValue = [parts[1] integerValue];
    if (portValue == 0UL || portValue > 65535UL) {
        return NO;
    }

    memset(serverAddress, 0, sizeof(*serverAddress));
    serverAddress->sin_family = AF_INET;
    serverAddress->sin_port = htons((uint16_t)portValue);
    serverAddress->sin_addr = sourceAddress.sin_addr;
    if (serverName != NULL) {
        *serverName = parts[2];
    }
    return YES;
}

- (void)sendSubscribeToAddress:(const struct sockaddr_in *)serverAddress
                     socketFD:(int)socketFD
{
    sendto(socketFD, kSubscribePacket, sizeof(kSubscribePacket), 0,
           (const struct sockaddr *)serverAddress,
           (socklen_t)sizeof(*serverAddress));
}

- (BOOL)ensureAudioQueue
{
    if (_audioQueue != NULL) {
        return YES;
    }

    AVAudioSession *audioSession = [AVAudioSession sharedInstance];
    NSError *sessionError = nil;
    if (![audioSession setCategory:AVAudioSessionCategoryPlayback error:&sessionError] ||
        ![audioSession setActive:YES error:&sessionError]) {
        return NO;
    }

    AudioStreamBasicDescription format;
    memset(&format, 0, sizeof(format));
    format.mSampleRate = WAVELINK_SAMPLE_RATE;
    format.mFormatID = kAudioFormatLinearPCM;
    format.mFormatFlags = kAudioFormatFlagIsSignedInteger | kAudioFormatFlagIsPacked;
    format.mBytesPerPacket = 2U;
    format.mFramesPerPacket = 1U;
    format.mBytesPerFrame = 2U;
    format.mChannelsPerFrame = 1U;
    format.mBitsPerChannel = 16U;

    OSStatus status = AudioQueueNewOutput(&format, WaveLinkAudioCallback,
        (__bridge void *)self, NULL, NULL, 0, &_audioQueue);
    if (status != noErr) {
        _audioQueue = NULL;
        return NO;
    }

    for (NSUInteger index = 0; index < 3U; index++) {
        status = AudioQueueAllocateBuffer(_audioQueue,
            WAVELINK_AUDIO_QUEUE_BUFFER_BYTES, &_audioBuffers[index]);
        if (status != noErr) {
            [self disposeAudioQueue];
            return NO;
        }
        memset(_audioBuffers[index]->mAudioData, 0,
               WAVELINK_AUDIO_QUEUE_BUFFER_BYTES);
        _audioBuffers[index]->mAudioDataByteSize = WAVELINK_AUDIO_QUEUE_BUFFER_BYTES;
        status = AudioQueueEnqueueBuffer(_audioQueue, _audioBuffers[index], 0, NULL);
        if (status != noErr) {
            [self disposeAudioQueue];
            return NO;
        }
    }

    status = AudioQueueStart(_audioQueue, NULL);
    if (status != noErr) {
        [self disposeAudioQueue];
        return NO;
    }
    return YES;
}

- (void)disposeAudioQueue
{
    if (_audioQueue != NULL) {
        AudioQueueStop(_audioQueue, true);
        AudioQueueDispose(_audioQueue, true);
        _audioQueue = NULL;
        memset(_audioBuffers, 0, sizeof(_audioBuffers));
    }
    [[AVAudioSession sharedInstance] setActive:NO error:nil];
    pthread_mutex_lock(&_audioMutex);
    _ringReadIndex = 0;
    _ringWriteIndex = 0;
    _ringUsedBytes = 0;
    pthread_mutex_unlock(&_audioMutex);
}

- (void)appendPCMBytes:(const uint8_t *)bytes length:(size_t)length
{
    const size_t capacity = sizeof(_audioRing);
    if (bytes == NULL || length == 0U || length > capacity) {
        return;
    }

    pthread_mutex_lock(&_audioMutex);
    if (_ringUsedBytes + length > capacity) {
        size_t discard = _ringUsedBytes + length - capacity;
        _ringReadIndex = (_ringReadIndex + discard) % capacity;
        _ringUsedBytes -= discard;
    }
    for (size_t index = 0; index < length; index++) {
        _audioRing[_ringWriteIndex] = bytes[index];
        _ringWriteIndex = (_ringWriteIndex + 1U) % capacity;
    }
    _ringUsedBytes += length;
    pthread_mutex_unlock(&_audioMutex);
}

- (void)fillAudioBuffer:(AudioQueueBufferRef)buffer
{
    size_t requested = buffer->mAudioDataBytesCapacity;
    size_t copied = 0U;
    uint8_t *destination = (uint8_t *)buffer->mAudioData;
    const size_t capacity = sizeof(_audioRing);

    pthread_mutex_lock(&_audioMutex);
    while (copied < requested && _ringUsedBytes > 0U) {
        size_t available = capacity - _ringReadIndex;
        size_t amount = requested - copied;
        if (amount > available) {
            amount = available;
        }
        if (amount > _ringUsedBytes) {
            amount = _ringUsedBytes;
        }
        memcpy(destination + copied, _audioRing + _ringReadIndex, amount);
        _ringReadIndex = (_ringReadIndex + amount) % capacity;
        _ringUsedBytes -= amount;
        copied += amount;
    }
    pthread_mutex_unlock(&_audioMutex);

    if (copied < requested) {
        memset(destination + copied, 0, requested - copied);
    }
    buffer->mAudioDataByteSize = (UInt32)requested;
}

- (void)runDiscoveryAndPlayback
{
    int socketFD = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socketFD < 0) {
        [self setStatus:@"Não foi possível abrir o socket UDP." server:@""];
        goto finished;
    }
    while (![self isStopping]) {
        NSUserDefaults *prefs = [NSUserDefaults standardUserDefaults];
        BOOL discovery = [prefs objectForKey:@"WaveLinkDiscoveryEnabled"] ? [prefs boolForKey:@"WaveLinkDiscoveryEnabled"] : YES;
        NSString *manualIP = [prefs stringForKey:@"WaveLinkManualIP"] ?: @"";
        NSString *portText = [prefs stringForKey:@"WaveLinkManualPort"] ?: @"49771";
        unsigned long manualPort = strtoul(portText.UTF8String, NULL, 10);
        if (manualPort == 0 || manualPort > 65535) manualPort = WAVELINK_DATA_PORT;
        struct sockaddr_in serverAddress; NSString *serverName = nil;
        BOOL found = NO;
        if (discovery) {
            [self setStatus:@"Procurando via multicast…" server:@"Se não responder, será usado o IPv4 manual configurado."];
            struct timeval deadline; gettimeofday(&deadline, NULL);
            deadline.tv_sec += 3;
            while (![self isStopping]) {
                struct timeval now; gettimeofday(&now, NULL);
                if (now.tv_sec >= deadline.tv_sec) break;
                if ([self discoverOnSocket:socketFD address:&serverAddress serverName:&serverName]) { found = YES; break; }
            }
        }
        if (!found && manualIP.length) {
            struct in_addr parsed;
            if (inet_pton(AF_INET, manualIP.UTF8String, &parsed) == 1) {
                memset(&serverAddress, 0, sizeof(serverAddress));
                serverAddress.sin_family = AF_INET; serverAddress.sin_port = htons((uint16_t)manualPort);
                serverAddress.sin_addr = parsed; serverName = @"Servidor manual"; found = YES;
                [self setStatus:@"Tentando conexão manual…" server:[NSString stringWithFormat:@"%@:%lu", manualIP, manualPort]];
            }
        }
        if (!found) {
            [self setStatus:discovery ? @"Servidor não encontrado; nova tentativa em breve…" : @"Informe um IPv4 válido em Ajustes para conectar manualmente." server:@""];
            [NSThread sleepForTimeInterval:1.0]; continue;
        }
        char addressText[INET_ADDRSTRLEN];
        const char *converted = inet_ntop(AF_INET, &serverAddress.sin_addr, addressText, sizeof(addressText));
        NSString *ipText = converted ? [NSString stringWithUTF8String:converted] : @"IPv4";
        NSString *display = [NSString stringWithFormat:@"%@ — %@:%u", serverName.length ? serverName : @"WaveLink server", ipText, (unsigned int)ntohs(serverAddress.sin_port)];
        [self setStatus:@"Servidor encontrado; iniciando recepção PCM mono 44,1 kHz…" server:display];
        pthread_mutex_lock(&_audioMutex);
        _hasSequence = 0;
        pthread_mutex_unlock(&_audioMutex);
        [self sendSubscribeToAddress:&serverAddress socketFD:socketFD];

        struct timeval lastAudio;
        gettimeofday(&lastAudio, NULL);
        struct timeval lastSubscribe = lastAudio;
        BOOL streamActive = YES;
        while (![self isStopping] && streamActive) {
            fd_set readable;
            struct timeval wait;
            FD_ZERO(&readable);
            FD_SET(socketFD, &readable);
            wait.tv_sec = 0;
            wait.tv_usec = 250000;
            int selected = select(socketFD + 1, &readable, NULL, NULL, &wait);
            if (selected < 0) {
                if (errno == EINTR) {
                    continue;
                }
                streamActive = NO;
                break;
            }
            if (selected == 0) {
                struct timeval now;
                gettimeofday(&now, NULL);
                if (now.tv_sec - lastSubscribe.tv_sec >= 2) {
                    [self sendSubscribeToAddress:&serverAddress socketFD:socketFD];
                    lastSubscribe = now;
                }
                if (now.tv_sec - lastAudio.tv_sec >= 4) {
                    streamActive = NO;
                }
                continue;
            }

            uint8_t packet[WAVELINK_AUDIO_PACKET_BYTES + 1U];
            struct sockaddr_in sourceAddress;
            socklen_t sourceLength = (socklen_t)sizeof(sourceAddress);
            ssize_t received = recvfrom(socketFD, packet, sizeof(packet), 0,
                (struct sockaddr *)&sourceAddress, &sourceLength);
            if (sourceAddress.sin_addr.s_addr != serverAddress.sin_addr.s_addr ||
                sourceAddress.sin_port != serverAddress.sin_port ||
                received != (ssize_t)WAVELINK_AUDIO_PACKET_BYTES ||
                memcmp(packet, kAudioMagic, sizeof(kAudioMagic)) != 0 ||
                packet[4] != 1U || packet[5] != 2U ||
                ReadUInt16BE(packet + 6) != 0U) {
                continue;
            }

            uint32_t sequence = ReadUInt32BE(packet + 8);
            (void)ReadUInt32BE(packet + 12); /* Sample clock; reserved for sync. */
            pthread_mutex_lock(&_audioMutex);
            int discardPacket = 0;
            if (_hasSequence && (int32_t)(sequence - _lastSequence) <= 0) {
                discardPacket = 1;
            } else {
                _lastSequence = sequence;
                _hasSequence = 1;
            }
            pthread_mutex_unlock(&_audioMutex);
            if (discardPacket) {
                continue;
            }

            if (![self ensureAudioQueue]) {
                [self setStatus:@"Core Audio não conseguiu iniciar a reprodução."
                         server:display];
                streamActive = NO;
                break;
            }
            [self appendPCMBytes:packet + WAVELINK_AUDIO_HEADER_BYTES
                          length:WAVELINK_PCM_BYTES];
            gettimeofday(&lastAudio, NULL);
        }

        [self disposeAudioQueue];
        if (![self isStopping]) {
            [self setStatus:@"Sem áudio recente; procurando o servidor novamente…"
                     server:@""];
        }
    }

    close(socketFD);

finished:
    [self disposeAudioQueue];
    pthread_mutex_lock(&_stateMutex);
    _workerRunning = 0;
    _stopping = 0;
    pthread_mutex_unlock(&_stateMutex);
    dispatch_async(dispatch_get_main_queue(), ^{
        [self->_toggleButton setTitle:@"Conectar"
                             forState:UIControlStateNormal];
        if (self->_statusLabel.text.length == 0 ||
            [self->_statusLabel.text isEqualToString:@"Parando a recepção…"]) {
            self->_statusLabel.text = @"Parado.";
        }
    });
}

@end
