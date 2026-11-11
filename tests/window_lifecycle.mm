// Headless AppKit wiring: real notifications, a synthetic SDL/Cocoa window.
#include <SDL.h>
#include <SDL_syswm.h>
#include <cstdio>
#include "presentation_state.hpp"
#import <AppKit/AppKit.h>

@interface ProbeWindow : NSObject
@property(assign) id<NSWindowDelegate> delegate;
@property BOOL visible;
@property BOOL miniaturized;
@property NSWindowOcclusionState occlusion;
- (BOOL)isVisible;
- (BOOL)isMiniaturized;
- (NSWindowOcclusionState)occlusionState;
@end
@implementation ProbeWindow
- (BOOL)isVisible { return self.visible; }
- (BOOL)isMiniaturized { return self.miniaturized; }
- (NSWindowOcclusionState)occlusionState { return self.occlusion; }
@end

@interface ProbeDelegate : NSObject <NSWindowDelegate>
@property unsigned enteredFailures, exitedFailures, resizeCalls;
@property BOOL lateSuspend, prematureResume;
@end
@implementation ProbeDelegate
- (BOOL)windowShouldClose:(NSWindow *)sender { (void)sender; return NO; }
- (void)windowDidResize:(NSNotification *)notice { (void)notice; ++_resizeCalls; }
- (void)windowWillEnterFullScreen:(NSNotification *)notice {
    (void)notice;
    _lateSuspend |= ps2::host::presentation_available();
}
- (void)windowWillExitFullScreen:(NSNotification *)notice {
    (void)notice;
    _lateSuspend |= ps2::host::presentation_available();
}
- (void)windowDidEnterFullScreen:(NSNotification *)notice {
    [[NSNotificationCenter defaultCenter] postNotificationName:NSWindowDidExposeNotification object:notice.object];
    _prematureResume |= ps2::host::presentation_available();
}
- (void)windowDidExitFullScreen:(NSNotification *)notice {
    [[NSNotificationCenter defaultCenter] postNotificationName:NSWindowDidChangeOcclusionStateNotification object:notice.object];
    _prematureResume |= ps2::host::presentation_available();
}
- (void)windowDidFailToEnterFullScreen:(NSWindow *)sender {
    ++_enteredFailures;
    [(ProbeWindow *)sender setVisible:NO]; // Recovery must finish before refresh.
}
- (void)windowDidFailToExitFullScreen:(NSWindow *)sender {
    ++_exitedFailures;
    [(ProbeWindow *)sender setVisible:NO];
}
@end

static ProbeWindow *testWindow;
static SDL_bool window_info(SDL_Window *, SDL_SysWMinfo *info) {
    info->subsystem = SDL_SYSWM_COCOA;
    info->info.cocoa.window = (NSWindow *)testWindow;
    return SDL_TRUE;
}
#define SDL_GetWindowWMInfo window_info
#ifndef PS2_MACOS_WINDOW_SOURCE
#define PS2_MACOS_WINDOW_SOURCE "macos_window.mm"
#endif
#include PS2_MACOS_WINDOW_SOURCE
#undef SDL_GetWindowWMInfo

static void notify(NSString *name) {
    // Exercise the legal observer-before-delegate order at the AppKit boundary.
    [[NSNotificationCenter defaultCenter] postNotificationName:name object:testWindow];
    NSNotification *notice = [NSNotification notificationWithName:name object:testWindow];
    id<NSWindowDelegate> delegate = testWindow.delegate;
    if ([name isEqualToString:NSWindowWillEnterFullScreenNotification] && [delegate respondsToSelector:@selector(windowWillEnterFullScreen:)]) [delegate windowWillEnterFullScreen:notice];
    if ([name isEqualToString:NSWindowDidEnterFullScreenNotification] && [delegate respondsToSelector:@selector(windowDidEnterFullScreen:)]) [delegate windowDidEnterFullScreen:notice];
    if ([name isEqualToString:NSWindowWillExitFullScreenNotification] && [delegate respondsToSelector:@selector(windowWillExitFullScreen:)]) [delegate windowWillExitFullScreen:notice];
    if ([name isEqualToString:NSWindowDidExitFullScreenNotification] && [delegate respondsToSelector:@selector(windowDidExitFullScreen:)]) [delegate windowDidExitFullScreen:notice];
}
static bool expect(bool available, const char *step) {
    if (ps2::host::presentation_available() == available) return true;
    std::fprintf(stderr, "[macos-window] FAIL: %s; expected availability=%d\n", step, available);
    return false;
}

int main() {
    @autoreleasepool {
        testWindow = [ProbeWindow new];
        testWindow.visible = YES;
        testWindow.occlusion = NSWindowOcclusionStateVisible;
        ProbeDelegate *original = [ProbeDelegate new];
        testWindow.delegate = original;
        ps2::host::watch_window(nullptr);
        bool passed = expect(true, "initial visibility");
        passed &= [testWindow.delegate respondsToSelector:@selector(windowShouldClose:)];
        passed &= ![testWindow.delegate windowShouldClose:(NSWindow *)testWindow];
        [testWindow.delegate windowDidResize:[NSNotification notificationWithName:NSWindowDidResizeNotification object:testWindow]];
        passed &= original.resizeCalls == 1;

        notify(NSWindowWillEnterFullScreenNotification);
        passed &= expect(false, "enter animation");
        [testWindow.delegate windowDidFailToEnterFullScreen:(NSWindow *)testWindow];
        passed &= original.enteredFailures == 1 && expect(false, "original recovery precedes refresh");
        testWindow.visible = YES;
        notify(NSWindowDidExposeNotification);
        passed &= expect(true, "failed entry recovers");

        notify(NSWindowWillExitFullScreenNotification);
        passed &= expect(false, "exit animation");
        [testWindow.delegate windowDidFailToExitFullScreen:(NSWindow *)testWindow];
        passed &= original.exitedFailures == 1 && expect(false, "original exit recovery precedes refresh");
        testWindow.visible = YES;
        notify(NSWindowDidExposeNotification);
        passed &= expect(true, "failed exit recovers");

        notify(NSWindowWillEnterFullScreenNotification);
        notify(NSWindowDidEnterFullScreenNotification);
        passed &= expect(true, "entry completes");
        notify(NSWindowWillExitFullScreenNotification);
        notify(NSWindowDidExitFullScreenNotification);
        passed &= expect(true, "exit completes");
        if (original.lateSuspend || original.prematureResume) {
            std::fputs("[macos-window] FAIL: SDL fullscreen callback ordering\n", stderr);
            passed = false;
        }
        notify(NSWindowWillMiniaturizeNotification);
        passed &= expect(false, "minimize starts before isMiniaturized");
        testWindow.miniaturized = YES;
        notify(NSWindowDidMiniaturizeNotification);
        passed &= expect(false, "minimized");
        testWindow.miniaturized = NO;
        notify(NSWindowDidDeminiaturizeNotification);
        passed &= expect(true, "restored");
        testWindow.occlusion = 0;
        notify(NSWindowDidChangeOcclusionStateNotification);
        passed &= expect(false, "occluded");
        testWindow.occlusion = NSWindowOcclusionStateVisible;
        notify(NSWindowDidChangeOcclusionStateNotification);
        passed &= expect(true, "uncovered");
        notify(NSWindowWillCloseNotification);
        passed &= expect(false, "closing");
        ps2::host::unwatch_window();
        passed &= testWindow.delegate == original && expect(true, "delegate restored");
        notify(NSWindowWillEnterFullScreenNotification);
        passed &= expect(true, "notifications unregistered");

        ps2::host::watch_window(nullptr);
        ProbeDelegate *replacement = [ProbeDelegate new];
        testWindow.delegate = replacement;
        ps2::host::unwatch_window();
        passed &= testWindow.delegate == replacement;
        testWindow.delegate = nil;
        ps2::host::watch_window(nullptr);
        notify(NSWindowWillEnterFullScreenNotification);
        [testWindow.delegate windowDidFailToEnterFullScreen:(NSWindow *)testWindow];
        passed &= expect(true, "recovery without an original delegate");
        ps2::host::unwatch_window();
        passed &= testWindow.delegate == nil;
        [replacement release];
        [original release];
        [testWindow release];
        if (!passed) return 1;
        std::fputs("[macos-window] passed: lifecycle, delegated failure recovery, SDL forwarding/restoration\n", stderr);
    }
}
