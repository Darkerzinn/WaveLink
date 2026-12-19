#import "WaveLinkAppDelegate.h"
#import "WaveLinkViewController.h"
#import "WaveLinkSettingsViewController.h"

@implementation WaveLinkAppDelegate

- (BOOL)application:(UIApplication *)application
        didFinishLaunchingWithOptions:(NSDictionary *)launchOptions
{
    (void)application;
    (void)launchOptions;

    self.window = [[UIWindow alloc] initWithFrame:[[UIScreen mainScreen] bounds]];
    UITabBarController *tabs = [[UITabBarController alloc] init];
    tabs.tabBar.tintColor = [UIColor colorWithRed:0.72 green:0.53 blue:1.0 alpha:1.0];
    tabs.tabBar.barTintColor = [UIColor colorWithRed:0.09 green:0.07 blue:0.14 alpha:1.0];
    tabs.tabBar.translucent = NO;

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
