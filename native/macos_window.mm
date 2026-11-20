#include "macos_window.hpp"
#include "presentation_state.hpp"
#include <SDL.h>
#include <SDL_syswm.h>
#include <cstdlib>
#import <AppKit/AppKit.h>

@interface PS2ReloadedWindowMonitor : NSObject <NSWindowDelegate> {
@public
    NSWindow *window; // SDL owns it; unregister before SDL_Quit.
    id<NSWindowDelegate> original;
    BOOL transition, miniaturizing, closing;
}
- (void)change:(NSNotification *)notice;
- (void)refresh;
@end

@implementation PS2ReloadedWindowMonitor
- (BOOL)respondsToSelector:(SEL)selector {
    return [super respondsToSelector:selector] || [original respondsToSelector:selector];
}
- (id)forwardingTargetForSelector:(SEL)selector {
    return [original respondsToSelector:selector] ? original : [super forwardingTargetForSelector:selector];
}
// Order suspension around SDL, independent of notification observer ordering.
- (void)windowWillEnterFullScreen:(NSNotification *)notice {
    transition = YES;
    [self refresh];
    if ([original respondsToSelector:_cmd]) [original windowWillEnterFullScreen:notice];
}
- (void)windowWillExitFullScreen:(NSNotification *)notice {
    transition = YES;
    [self refresh];
    if ([original respondsToSelector:_cmd]) [original windowWillExitFullScreen:notice];
}
- (void)windowDidEnterFullScreen:(NSNotification *)notice {
    if ([original respondsToSelector:_cmd]) [original windowDidEnterFullScreen:notice];
    transition = NO;
    [self refresh];
}
- (void)windowDidExitFullScreen:(NSNotification *)notice {
    if ([original respondsToSelector:_cmd]) [original windowDidExitFullScreen:notice];
    transition = NO;
    [self refresh];
}
// AppKit reports failures through the delegate, with no public notification.
// Preserve SDL's recovery before publishing the resulting presentation state.
- (void)windowDidFailToEnterFullScreen:(NSWindow *)sender {
    if ([original respondsToSelector:_cmd]) [original windowDidFailToEnterFullScreen:sender];
    transition = NO;
    [self refresh];
}
- (void)windowDidFailToExitFullScreen:(NSWindow *)sender {
    if ([original respondsToSelector:_cmd]) [original windowDidFailToExitFullScreen:sender];
    transition = NO;
    [self refresh];
}
- (void)refresh {
    const bool available = !transition && !miniaturizing && !closing && [window isVisible] &&
        ![window isMiniaturized] && ([window occlusionState] & NSWindowOcclusionStateVisible);
    ps2::host::set_presentation_available(available);
}
- (void)change:(NSNotification *)notice {
    NSString *name = [notice name];
    if ([name isEqualToString:NSWindowWillMiniaturizeNotification]) miniaturizing = YES;
    if ([name isEqualToString:NSWindowDidMiniaturizeNotification] ||
        [name isEqualToString:NSWindowDidDeminiaturizeNotification]) miniaturizing = NO;
    if ([name isEqualToString:NSWindowWillCloseNotification]) closing = YES;
    [self refresh];
}
@end

namespace ps2::host {
namespace { PS2ReloadedWindowMonitor *monitor = nil; }

void unwatch_window() {
    if (monitor) {
        if ([monitor->window delegate] == monitor) [monitor->window setDelegate:monitor->original];
        [[NSNotificationCenter defaultCenter] removeObserver:monitor];
        [monitor->original release];
        [monitor release];
        monitor = nil;
    }
    set_presentation_available(true);
}

void watch_window(SDL_Window *window) {
    @autoreleasepool {
        unwatch_window();
        if (const char *path = std::getenv("PS2_RELOADED_APP_ICON")) {
            NSImage *icon = [[NSImage alloc] initWithContentsOfFile:[NSString stringWithUTF8String:path]];
            if (icon) [NSApp setApplicationIconImage:icon];
            [icon release];
        }
        SDL_SysWMinfo info;
        SDL_VERSION(&info.version);
        if (!SDL_GetWindowWMInfo(window, &info) || info.subsystem != SDL_SYSWM_COCOA) return;
        monitor = [PS2ReloadedWindowMonitor new];
        monitor->window = info.info.cocoa.window;
        monitor->original = [[monitor->window delegate] retain];
        NSArray *names = @[
            NSWindowWillMiniaturizeNotification, NSWindowDidMiniaturizeNotification,
            NSWindowDidDeminiaturizeNotification, NSWindowDidChangeOcclusionStateNotification,
            NSWindowDidExposeNotification, NSWindowWillCloseNotification
        ];
        for (NSString *name in names) [[NSNotificationCenter defaultCenter]
            addObserver:monitor selector:@selector(change:) name:name object:monitor->window];
        [monitor->window setDelegate:monitor];
        [monitor refresh];
    }
}
} // namespace ps2::host
