#import <AppKit/AppKit.h>

void tezSetStandaloneDockIcon();

void tezSetStandaloneDockIcon()
{
    @autoreleasepool
    {
        NSURL* iconURL = [[NSBundle mainBundle] URLForResource:@"AppIcon" withExtension:@"icns"];
        if (iconURL == nil)
            return;

        NSImage* icon = [[NSImage alloc] initWithContentsOfURL:iconURL];
        if (icon != nil && [icon isValid])
            [NSApp setApplicationIconImage:icon];
#if !__has_feature(objc_arc)
        [icon release];
#endif
    }
}
