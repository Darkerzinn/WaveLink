#import "WaveLinkAppDelegate.h"
#import "WaveLinkViewController.h"
#import "WaveLinkSettingsViewController.h"

@implementation WaveLinkAppDelegate

- (BOOL)application:(UIApplication *)application
        didFinishLaunchingWithOptions:(NSDictionary *)launchOptions
{
    (void)application;
    (void)launchOptions;

    BOOL dark = [[NSUserDefaults standardUserDefaults] boolForKey:@"WaveLinkDarkModeEnabled"];
    UIColor *accent = [UIColor colorWithRed:0.0 green:0.45 blue:0.91 alpha:1.0];
    self.window = [[UIWindow alloc] initWithFrame:[[UIScreen mainScreen] bounds]];
    self.window.backgroundColor = dark ? [UIColor colorWithWhite:0.08 alpha:1.0] : [UIColor colorWithWhite:0.97 alpha:1.0];

    UITabBarController *tabs = [[UITabBarController alloc] init];
    tabs.view.backgroundColor = self.window.backgroundColor;
    tabs.tabBar.tintColor = accent;
    tabs.tabBar.barTintColor = dark ? [UIColor colorWithWhite:0.10 alpha:1.0] : [UIColor whiteColor];
    tabs.tabBar.translucent = NO;
    tabs.tabBar.opaque = YES;

    WaveLinkViewController *player = [[WaveLinkViewController alloc] init];
    player.tabBarItem = [[UITabBarItem alloc] initWithTitle:@"Reproduzir" image:nil tag:0];
    WaveLinkSettingsViewController *settings = [[WaveLinkSettingsViewController alloc] init];
    settings.tabBarItem = [[UITabBarItem alloc] initWithTitle:@"Ajustes" image:nil tag:1];
    tabs.viewControllers = @[player, settings];

    self.window.rootViewController = tabs;
    [self.window makeKeyAndVisible];
    return YES;
}

@end
