#import "WaveLinkAppDelegate.h"
#import "WaveLinkViewController.h"

@implementation WaveLinkAppDelegate

- (BOOL)application:(UIApplication *)application
        didFinishLaunchingWithOptions:(NSDictionary *)launchOptions
{
    (void)application;
    (void)launchOptions;

    self.window = [[UIWindow alloc] initWithFrame:[[UIScreen mainScreen] bounds]];
    self.window.rootViewController = [[WaveLinkViewController alloc] init];
    [self.window makeKeyAndVisible];
    return YES;
}

@end
