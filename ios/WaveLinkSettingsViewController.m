#import "WaveLinkSettingsViewController.h"
#import <arpa/inet.h>
#import <errno.h>
#import <stdlib.h>

@interface WaveLinkSettingsViewController ()
@property(nonatomic, strong) UITextField *ipField;
@property(nonatomic, strong) UITextField *portField;
@property(nonatomic, strong) UISwitch *discoverySwitch;
@property(nonatomic, strong) UILabel *messageLabel;
@end

@implementation WaveLinkSettingsViewController

- (void)viewDidLoad
{
    [super viewDidLoad];
    self.title = @"Ajustes";
    self.view.backgroundColor = [UIColor colorWithRed:0.055 green:0.075 blue:0.12 alpha:1.0];
    CGFloat width = self.view.bounds.size.width;
    CGFloat margin = 22.0;

    UILabel *heading = [[UILabel alloc] initWithFrame:CGRectMake(margin, 24, width-2*margin, 34)];
    heading.text = @"Conexão WaveLink";
    heading.textColor = [UIColor whiteColor];
    heading.font = [UIFont boldSystemFontOfSize:23];
    [self.view addSubview:heading];

    UILabel *desc = [[UILabel alloc] initWithFrame:CGRectMake(margin, 62, width-2*margin, 55)];
    desc.text = @"Informe o IPv4 e a porta UDP do servidor. Com descoberta desligada, conecta somente pelo endereço manual.";
    desc.textColor = [UIColor colorWithWhite:0.78 alpha:1];
    desc.font = [UIFont systemFontOfSize:14];
    desc.numberOfLines = 0;
    [self.view addSubview:desc];

    UILabel *ipLabel = [[UILabel alloc] initWithFrame:CGRectMake(margin, 132, width-2*margin, 22)];
    ipLabel.text = @"Endereço IPv4";
    ipLabel.textColor = [UIColor whiteColor];
    [self.view addSubview:ipLabel];

    self.ipField = [[UITextField alloc] initWithFrame:CGRectMake(margin, 158, width-2*margin, 42)];
    self.ipField.borderStyle = UITextBorderStyleRoundedRect;
    self.ipField.placeholder = @"192.168.1.10";
    self.ipField.keyboardType = UIKeyboardTypeNumbersAndPunctuation;
    self.ipField.returnKeyType = UIReturnKeyDone;
    self.ipField.delegate = self;
    [self.view addSubview:self.ipField];

    UILabel *portLabel = [[UILabel alloc] initWithFrame:CGRectMake(margin, 216, width-2*margin, 22)];
    portLabel.text = @"Porta UDP";
    portLabel.textColor = [UIColor whiteColor];
    [self.view addSubview:portLabel];

    self.portField = [[UITextField alloc] initWithFrame:CGRectMake(margin, 242, width-2*margin, 42)];
    self.portField.borderStyle = UITextBorderStyleRoundedRect;
    self.portField.placeholder = @"49771";
    self.portField.keyboardType = UIKeyboardTypeNumberPad;
    self.portField.inputAccessoryView = [self keyboardToolbar];
    [self.view addSubview:self.portField];

    UILabel *switchLabel = [[UILabel alloc] initWithFrame:CGRectMake(margin, 306, width-95, 46)];
    switchLabel.text = @"Descoberta automática";
    switchLabel.textColor = [UIColor whiteColor];
    switchLabel.numberOfLines = 2;
    [self.view addSubview:switchLabel];

    self.discoverySwitch = [[UISwitch alloc] initWithFrame:CGRectMake(width-70, 310, 51, 31)];
    [self.view addSubview:self.discoverySwitch];

    self.messageLabel = [[UILabel alloc] initWithFrame:CGRectMake(margin, 360, width-2*margin, 55)];
    self.messageLabel.textColor = [UIColor colorWithWhite:0.75 alpha:1];
    self.messageLabel.font = [UIFont systemFontOfSize:13];
    self.messageLabel.numberOfLines = 0;
    [self.view addSubview:self.messageLabel];

    UIButton *save = [UIButton buttonWithType:UIButtonTypeSystem];
    save.frame = CGRectMake(margin, 430, width-2*margin, 48);
    save.backgroundColor = [UIColor colorWithRed:0.48 green:0.27 blue:0.85 alpha:1];
    save.layer.cornerRadius = 9;
    [save setTitle:@"Salvar ajustes" forState:UIControlStateNormal];
    [save setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    save.titleLabel.font = [UIFont boldSystemFontOfSize:17];
    [save addTarget:self action:@selector(saveSettings) forControlEvents:UIControlEventTouchUpInside];
    [self.view addSubview:save];

    NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
    self.ipField.text = [defaults stringForKey:@"WaveLinkManualIP"] ?: @"";
    self.portField.text = [defaults stringForKey:@"WaveLinkManualPort"] ?: @"49771";
    self.discoverySwitch.on = [defaults objectForKey:@"WaveLinkDiscoveryEnabled"] ?
        [defaults boolForKey:@"WaveLinkDiscoveryEnabled"] : YES;
    [self.ipField addTarget:self action:@selector(saveSettings) forControlEvents:UIControlEventEditingDidEnd];
    [self.portField addTarget:self action:@selector(saveSettings) forControlEvents:UIControlEventEditingDidEnd];
}

- (UIToolbar *)keyboardToolbar
{
    UIToolbar *toolbar = [[UIToolbar alloc] initWithFrame:CGRectMake(0, 0, self.view.bounds.size.width, 44)];
    UIBarButtonItem *flexibleSpace = [[UIBarButtonItem alloc]
        initWithBarButtonSystemItem:UIBarButtonSystemItemFlexibleSpace target:nil action:nil];
    UIBarButtonItem *done = [[UIBarButtonItem alloc]
        initWithTitle:@"Concluído" style:UIBarButtonItemStyleDone target:self action:@selector(dismissKeyboard)];
    toolbar.items = @[flexibleSpace, done];
    return toolbar;
}

- (void)dismissKeyboard
{
    [self.view endEditing:YES];
}

- (BOOL)textFieldShouldReturn:(UITextField *)textField
{
    [textField resignFirstResponder];
    return YES;
}

- (void)saveSettings
{
    NSString *ip = [self.ipField.text stringByTrimmingCharactersInSet:
        [NSCharacterSet whitespaceAndNewlineCharacterSet]];
    NSString *portText = [self.portField.text stringByTrimmingCharactersInSet:
        [NSCharacterSet whitespaceAndNewlineCharacterSet]];
    struct in_addr parsed;
    if (ip.length && inet_pton(AF_INET, ip.UTF8String, &parsed) != 1) {
        self.messageLabel.text = @"IPv4 inválido. Use o formato 192.168.1.10.";
        return;
    }

    unsigned long port = 49771;
    if (portText.length) {
        const char *portBytes = portText.UTF8String;
        char *end = NULL;
        errno = 0;
        port = strtoul(portBytes, &end, 10);
        if (errno != 0 || end == portBytes || *end != '\0' || port == 0 || port > 65535) {
            self.messageLabel.text = @"A porta deve conter apenas números entre 1 e 65535.";
            return;
        }
    }

    NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
    [defaults setObject:ip forKey:@"WaveLinkManualIP"];
    [defaults setObject:[NSString stringWithFormat:@"%lu", port] forKey:@"WaveLinkManualPort"];
    [defaults setBool:self.discoverySwitch.on forKey:@"WaveLinkDiscoveryEnabled"];
    [defaults synchronize];
    self.messageLabel.text = @"Ajustes salvos. Se não encontrar o servidor, informe aqui o IP mostrado no PC.";
}

@end
