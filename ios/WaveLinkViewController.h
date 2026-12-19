#import <UIKit/UIKit.h>
#import <AudioToolbox/AudioToolbox.h>
#import <pthread.h>
#include <stddef.h>
#include <stdint.h>

@interface WaveLinkViewController : UIViewController {
@private
    pthread_mutex_t _stateMutex;
    pthread_mutex_t _audioMutex;
    int _stopping;
    int _workerRunning;

    AudioQueueRef _audioQueue;
    AudioQueueBufferRef _audioBuffers[3];
    uint8_t _audioRing[176400];
    size_t _ringReadIndex;
    size_t _ringWriteIndex;
    size_t _ringUsedBytes;
    uint32_t _lastSequence;
    int _hasSequence;

    UILabel *_statusLabel;
    UILabel *_serverLabel;
    UIButton *_toggleButton;
    UILabel *_hintLabel;
}
- (void)togglePlayback;
@end
