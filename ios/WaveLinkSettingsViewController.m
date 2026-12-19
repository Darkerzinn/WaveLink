#import "WaveLinkSettingsViewController.h"
#import <arpa/inet.h>
#import <errno.h>
#import <stdlib.h>

@interface WaveLinkSettingsViewController ()
@property(nonatomic, strong) UILabel *headingLabel;
@property(nonatomic, strong) UILabel *descriptionLabel;
@property(nonatomic, strong) UILabel *ipLabel;
@property(nonatomic, strong) UILabel *portLabel;
@property(nonatomic, strong) UILabel *discoveryLabel;
@property(nonatomic, strong) UILabel *darkModeLabel;
@property(nonatomic, strong) UITextField *ipField;
@property(nonatomic, strong) UITextField *portField;
@property(nonatomic, strong) UISwitch *discoverySwitch;
@property(nonatomic, strong) UISwitch *darkModeSwitch;
@property(nonatomic, strong) UILabel *messageLabel;
@property(nonatomic, strong) UIButton *saveButton;
- (void)applyAppearance;
@end

@implementation WaveLinkSettingsViewController

- (void)viewDidLoad
{
    [super viewDidLoad];
    self.title = @"Ajustes";
    self.view.opaque = YES;

    self.headingLabel = [[UILabel alloc] initWithFrame:CGRectZero];
    self.headingLabel.text = @"Conexão WaveLink";
    self.headingLabel.font = [UIFont boldSystemFontOfSize:20.0];
    [self.view addSubview:self.headingLabel];

    self.descriptionLabel = [[UILabel alloc] initWithFrame:CGRectZero];
    self.descriptionLabel.text = @"Use descoberta na rede local ou informe o IPv4 e a porta do servidor.";
    self.descriptionLabel.font = [UIFont systemFontOfSize:12.0];
    self.descriptionLabel.numberOfLines = 3;
    [self.view addSubview:self.descriptionLabel];

    self.ipLabel = [[UILabel alloc] initWithFrame:CGRectZero];
    self.ipLabel.text = @"Endereço IPv4";
    self.ipLabel.font = [UIFont systemFontOfSize:13.0];
    [self.view addSubview:self.ipLabel];

    self.ipField = [[UITextField alloc] initWithFrame:CGRectZero];
    self.ipField.borderStyle = UITextBorderStyleRoundedRect;
    self.ipField.placeholder = @"192.168.1.10";
    self.ipField.keyboardType = UIKeyboardTypeNumbersAndPunctuation;
    self.ipField.returnKeyType = UIReturnKeyDone;
    self.ipField.autocorrectionType = UITextAutocorrectionTypeNo;
    self.ipField.autocapitalizationType = UITextAutocapitalizationTypeNone;
    self.ipField.delegate = self;
    self.ipField.inputAccessoryView = [self keyboardToolbar];
    [self.ipField addTarget:self action:@selector(saveSettings) forControlEvents:UIControlEventEditingDidEnd];
    [self.view addSubview:self.ipField];

    self.portLabel = [[UILabel alloc] initWithFrame:CGRectZero];
    self.portLabel.text = @"Porta UDP";
    self.portLabel.font = [UIFont systemFontOfSize:13.0];
    [self.view addSubview:self.portLabel];

    self.portField = [[UITextField alloc] initWithFrame:CGRectZero];
    self.portField.borderStyle = UITextBorderStyleRoundedRect;
    self.portField.placeholder = @"49771";
    self.portField.keyboardType = UIKeyboardTypeNumberPad;
    self.portField.inputAccessoryView = [self keyboardToolbar];
    self.portField.delegate = self;
    [self.portField addTarget:self action:@selector(saveSettings) forControlEvents:UIControlEventEditingDidEnd];
    [self.view addSubview:self.portField];

    self.discoveryLabel = [[UILabel alloc] initWithFrame:CGRectZero];
    self.discoveryLabel.text = @"Descoberta automática";
    self.discoveryLabel.font = [UIFont systemFontOfSize:13.0];
    self.discoveryLabel.numberOfLines = 2;
    [self.view addSubview:self.discoveryLabel];

    self.discoverySwitch = [[UISwitch alloc] initWithFrame:CGRectZero];
    [self.discoverySwitch addTarget:self action:@selector(saveSettings) forControlEvents:UIControlEventValueChanged];
    [self.view addSubview:self.discoverySwitch];

    self.darkModeLabel = [[UILabel alloc] initWithFrame:CGRectZero];
    self.darkModeLabel.text = @"Modo escuro";
    self.darkModeLabel.font = [UIFont systemFontOfSize:13.0];
    [self.view addSubview:self.darkModeLabel];

    self.darkModeSwitch = [[UISwitch alloc] initWithFrame:CGRectZero];
    [self.darkModeSwitch addTarget:self action:@selector(toggleDarkMode) forControlEvents:UIControlEventValueChanged];
    [self.view addSubview:self.darkModeSwitch];

    self.messageLabel = [[UILabel alloc] initWithFrame:CGRectZero];
    self.messageLabel.font = [UIFont systemFontOfSize:11.0];
    self.messageLabel.numberOfLines = 3;
    [self.view addSubview:self.messageLabel];

    self.saveButton = [UIButton buttonWithType:UIButtonTypeSystem];
    [self.saveButton setTitle:@"Salvar ajustes" forState:UIControlStateNormal];
    [self.saveButton setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    self.saveButton.titleLabel.font = [UIFont boldSystemFontOfSize:15.0];
    self.saveButton.layer.cornerRadius = 7.0;
    self.saveButton.clipsToBounds = YES;
    [self.saveButton addTarget:self action:@selector(saveSettings) forControlEvents:UIControlEventTouchUpInside];
    [self.view addSubview:self.saveButton];

    [self reloadSettings];
    [self applyAppearance];
}

- (void)viewWillAppear:(BOOL)animated
{
    [super viewWillAppear:animated];
    [self reloadSettings];
    [self applyAppearance];
}

- (void)viewDidLayoutSubviews
{
    [super viewDidLayoutSubviews];
    CGFloat width = CGRectGetWidth(self.view.bounds);
    CGFloat height = CGRectGetHeight(self.view.bounds);
    if (width >= height) {
        CGFloat margin = 20.0;
        CGFloat gap = 18.0;
        CGFloat columnWidth = (width - 2.0 * margin - gap) / 2.0;
        CGFloat rightX = margin + columnWidth + gap;
        self.headingLabel.frame = CGRectMake(margin, 8.0, columnWidth, 26.0);
        self.descriptionLabel.frame = CGRectMake(margin, 37.0, columnWidth, 39.0);
        self.ipLabel.frame = CGRectMake(margin, 81.0, columnWidth, 17.0);
        self.ipField.frame = CGRectMake(margin, 100.0, columnWidth, 36.0);
        self.portLabel.frame = CGRectMake(margin, 143.0, columnWidth, 17.0);
        self.portField.frame = CGRectMake(margin, 162.0, columnWidth, 36.0);
        self.discoveryLabel.frame = CGRectMake(rightX, 16.0, columnWidth - 70.0, 34.0);
        self.discoverySwitch.frame = CGRectMake(rightX + columnWidth - 54.0, 16.0, 51.0, 31.0);
        self.darkModeLabel.frame = CGRectMake(rightX, 57.0, columnWidth - 70.0, 31.0);
        self.darkModeSwitch.frame = CGRectMake(rightX + columnWidth - 54.0, 57.0, 51.0, 31.0);
        self.messageLabel.frame = CGRectMake(rightX, 100.0, columnWidth, 61.0);
        self.saveButton.frame = CGRectMake(rightX, 171.0, columnWidth, 42.0);
    } else {
        CGFloat margin = 22.0;
        CGFloat contentWidth = width - 2.0 * margin;
        self.headingLabel.frame = CGRectMake(margin, 14.0, contentWidth, 30.0);
        self.descriptionLabel.frame = CGRectMake(margin, 47.0, contentWidth, 45.0);
        self.ipLabel.frame = CGRectMake(margin, 105.0, contentWidth, 18.0);
        self.ipField.frame = CGRectMake(margin, 125.0, contentWidth, 38.0);
        self.portLabel.frame = CGRectMake(margin, 174.0, contentWidth, 18.0);
        self.portField.frame = CGRectMake(margin, 194.0, contentWidth, 38.0);
        self.discoveryLabel.frame = CGRectMake(margin, 249.0, contentWidth - 70.0, 34.0);
        self.discoverySwitch.frame = CGRectMake(width - margin - 51.0, 250.0, 51.0, 31.0);
        self.darkModeLabel.frame = CGRectMake(margin, 291.0, contentWidth - 70.0, 31.0);
        self.darkModeSwitch.frame = CGRectMake(width - margin - 51.0, 291.0, 51.0, 31.0);
        self.messageLabel.frame = CGRectMake(margin, 334.0, contentWidth, 42.0);
        self.saveButton.frame = CGRectMake(margin, 389.0, contentWidth, 46.0);
    }
}

- (UIToolbar *)keyboardToolbar
{
    UIToolbar *toolbar = [[UIToolbar alloc] initWithFrame:CGRectMake(0.0, 0.0, self.view.bounds.size.width, 44.0)];
    toolbar.autoresizingMask = UIViewAutoresizingFlexibleWidth;
    UIBarButtonItem *flexibleSpace = [[UIBarButtonItem alloc]
        initWithBarButtonSystemItem:UIBarButtonSystemItemFlexibleSpace target:nil action:nil];
    UIBarButtonItem *done = [[UIBarButtonItem alloc]
        initWithTitle:@"Concluído" style:UIBarButtonItemStyleDone target:self action:@selector(dismissKeyboard)];
    toolbar.items = @[flexibleSpace, done];
    return toolbar;
}

- (void)reloadSettings
{
    NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
    self.ipField.text = [defaults stringForKey:@"WaveLinkManualIP"] ?: @"";
    self.portField.text = [defaults stringForKey:@"WaveLinkManualPort"] ?: @"49771";
    self.discoverySwitch.on = [defaults objectForKey:@"WaveLinkDiscoveryEnabled"] ?
        [defaults boolForKey:@"WaveLinkDiscoveryEnabled"] : YES;
    self.darkModeSwitch.on = [defaults boolForKey:@"WaveLinkDarkModeEnabled"];
}

- (void)applyAppearance
{
    BOOL dark = [[NSUserDefaults standardUserDefaults] boolForKey:@"WaveLinkDarkModeEnabled"];
    UIColor *background = dark ? [UIColor colorWithWhite:0.08 alpha:1.0] : [UIColor colorWithWhite:0.97 alpha:1.0];
    UIColor *primary = dark ? [UIColor colorWithWhite:0.95 alpha:1.0] : [UIColor colorWithWhite:0.12 alpha:1.0];
    UIColor *secondary = dark ? [UIColor colorWithWhite:0.72 alpha:1.0] : [UIColor colorWithWhite:0.38 alpha:1.0];
    UIColor *fieldBackground = dark ? [UIColor colorWithWhite:0.17 alpha:1.0] : [UIColor whiteColor];
    self.view.backgroundColor = background;
    self.headingLabel.textColor = primary;
    self.descriptionLabel.textColor = secondary;
    self.ipLabel.textColor = primary;
    self.portLabel.textColor = primary;
    self.discoveryLabel.textColor = primary;
    self.darkModeLabel.textColor = primary;
    self.messageLabel.textColor = secondary;
    self.ipField.backgroundColor = fieldBackground;
    self.portField.backgroundColor = fieldBackground;
    self.ipField.textColor = primary;
    self.portField.textColor = primary;
    self.ipField.keyboardAppearance = dark ? UIKeyboardAppearanceDark : UIKeyboardAppearanceLight;
    self.portField.keyboardAppearance = dark ? UIKeyboardAppearanceDark : UIKeyboardAppearanceLight;
    self.discoverySwitch.onTintColor = [UIColor colorWithRed:0.0 green:0.45 blue:0.91 alpha:1.0];
    self.darkModeSwitch.onTintColor = [UIColor colorWithRed:0.0 green:0.45 blue:0.91 alpha:1.0];
    self.saveButton.backgroundColor = [UIColor colorWithRed:0.0 green:0.45 blue:0.91 alpha:1.0];
    if (self.tabBarController != nil) {
        self.tabBarController.tabBar.barTintColor = dark ? [UIColor colorWithWhite:0.10 alpha:1.0] : [UIColor whiteColor];
        self.tabBarController.tabBar.tintColor = [UIColor colorWithRed:0.0 green:0.45 blue:0.91 alpha:1.0];
        self.tabBarController.tabBar.translucent = NO;
    }
}

- (void)dismissKeyboard
{
    [self.view endEditing:YES];
}

- (BOOL)textFieldShouldReturn:(UITextField *)textField
{
    [textField resignFirstResponder];
    [self saveSettings];
    return YES;
}

- (void)toggleDarkMode
{
    [[NSUserDefaults standardUserDefaults] setBool:self.darkModeSwitch.on forKey:@"WaveLinkDarkModeEnabled"];
    [[NSUserDefaults standardUserDefaults] synchronize];
    [self applyAppearance];
    self.messageLabel.text = self.darkModeSwitch.on ? @"Modo escuro ativado." : @"Modo claro ativado.";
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
            self.messageLabel.text = @"A porta deve conter números entre 1 e 65535.";
            return;
        }
    }

    NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
    [defaults setObject:ip forKey:@"WaveLinkManualIP"];
    [defaults setObject:[NSString stringWithFormat:@"%lu", port] forKey:@"WaveLinkManualPort"];
    [defaults setBool:self.discoverySwitch.on forKey:@"WaveLinkDiscoveryEnabled"];
    [defaults synchronize];
    self.messageLabel.text = @"Ajustes salvos. Com descoberta ativa, o IP manual é usado se o multicast falhar.";
}

@end
