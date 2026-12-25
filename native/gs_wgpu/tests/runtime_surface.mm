// Own GIF/VRAM fixture on the actual Metal runtime seam. Never creates a window.
#import <AppKit/AppKit.h>
#include <CoreFoundation/CoreFoundation.h>
#import <QuartzCore/CAMetalLayer.h>
#include "gs_wgpu/MetalDrawableHandoff.h"
#include "gs_wgpu/runtime/RuntimeBridge.h"
#include "gs_wgpu/runtime/Services.h"
#include "GS/GSRegs.h"
#include "GS/Renderers/Common/GSDevice.h"
#include "ps2/state.hpp"
#include "ps2/system.hpp"
#include "presentation_state.hpp"
#include "macos_autorelease.hpp"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <span>
#include <stdexcept>
#include <thread>

// Only identity and lifetime are used. The fixture never presents this token.
@interface PS2ReloadedDrawableToken : NSObject <CAMetalDrawable>
@end
@implementation PS2ReloadedDrawableToken
- (id<MTLTexture>)texture { return nil; }
- (CAMetalLayer*)layer { return nil; }
- (void)present {}
- (void)presentAtTime:(CFTimeInterval)time { (void)time; }
- (void)presentAfterMinimumDuration:(CFTimeInterval)duration { (void)duration; }
- (void)addPresentedHandler:(MTLDrawablePresentedHandler)handler { (void)handler; }
- (CFTimeInterval)presentedTime { return 0; }
- (NSUInteger)drawableID { return 0; }
@end

@interface PS2ReloadedHeldDrawableLayer : CAMetalLayer {
@public
    dispatch_semaphore_t entered, resume, returned;
    std::atomic<bool> first_requested;
}
@end

@implementation PS2ReloadedHeldDrawableLayer
- (instancetype)init {
    self = [super init];
    if (self) {
        first_requested.store(false, std::memory_order_relaxed);
        entered = dispatch_semaphore_create(0);
        resume = dispatch_semaphore_create(0);
        returned = dispatch_semaphore_create(0);
    }
    return self;
}
- (void)dealloc {
    dispatch_release(entered);
    dispatch_release(resume);
    dispatch_release(returned);
    [super dealloc];
}
- (id<CAMetalDrawable>)nextDrawable {
    const bool first = !first_requested.exchange(true);
    dispatch_semaphore_signal(entered);
    if (!first) return nil;
    dispatch_semaphore_wait(resume, dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC));
    dispatch_semaphore_signal(returned);
    return [[[PS2ReloadedDrawableToken alloc] init] autorelease];
}
@end

namespace gs = ps2::gs::native_backend;
using Clock = std::chrono::steady_clock;
void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }

void check_drawable_wait() {
    auto owned_layer = MRCTransfer([[PS2ReloadedHeldDrawableLayer alloc] init]);
    auto* layer = owned_layer.Get();
    ps2::gs::MetalDrawableHandoff handoff;
    handoff.request(layer);
    require(dispatch_semaphore_wait(layer->entered, dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC)) == 0,
        "drawable worker did not start");
    require(!handoff.take(layer), "held drawable was returned");
    handoff.detach();
    require(dispatch_semaphore_wait(layer->returned, DISPATCH_TIME_NOW) != 0,
        "drawable take or detach waited for the blocked worker");
    dispatch_semaphore_signal(layer->resume);
    require(dispatch_semaphore_wait(layer->returned, dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC)) == 0,
        "drawable worker did not finish");
}

double check_drawable_invalidation(bool change_epoch) {
    auto owned_layer = MRCTransfer([[PS2ReloadedHeldDrawableLayer alloc] init]);
    auto* layer = owned_layer.Get();
    ps2::gs::MetalDrawableHandoff handoff;
    handoff.request(layer);
    require(dispatch_semaphore_wait(layer->entered, dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC)) == 0,
        "initial drawable request did not start");
    if (change_epoch) {
        // No GS call observes the suspended state.
        ps2::host::set_presentation_available(false);
        ps2::host::set_presentation_available(true);
    } else {
        handoff.invalidate(); // Resize while presentation stays available.
    }
    // One old acquisition is still blocked. A stale request must not spend
    // 64 frame waits or allow concurrent acquisitions on the same layer.
    const auto start = Clock::now();
    for (int frame = 0; frame < 64; ++frame)
        require(!handoff.take(layer), "held drawable escaped after invalidation");
    const double elapsed = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    require(dispatch_semaphore_wait(layer->entered, DISPATCH_TIME_NOW) != 0,
        "invalidated drawable request allowed concurrent acquisition");
    require(dispatch_semaphore_wait(layer->returned, DISPATCH_TIME_NOW) != 0,
        "old acquisition finished before the test released it");
    dispatch_semaphore_signal(layer->resume);
    require(dispatch_semaphore_wait(layer->returned, dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC)) == 0,
        "initial drawable request did not return");
    std::fprintf(stderr, "DRAWABLE_INVALIDATION %s %.6f ms for 64 calls\n", change_epoch ? "epoch" : "resize", elapsed);
    require(elapsed < 256.0, "invalidated drawable still used the current frame wait");
    const auto deadline = Clock::now() + std::chrono::seconds(1);
    do {
        require(!handoff.take(layer), "old drawable escaped after invalidation");
        require(Clock::now() < deadline, "new drawable request did not start");
    } while (dispatch_semaphore_wait(layer->entered, DISPATCH_TIME_NOW) != 0);
    handoff.detach();
    return elapsed;
}

struct alignas(16) Qword { u64 lo, hi; };
void ad(std::initializer_list<std::pair<u8, u64>> values) {
    std::vector<Qword> words{{u64(values.size()) | (1ULL << 15) | (1ULL << 60), GIF_REG_A_D}};
    for (auto [reg, value] : values) words.push_back({value, reg});
    gs::transfer(3, reinterpret_cast<const u8*>(words.data()), words.size());
}
void draw(u32 color, u64 number) {
    ad({{GIF_A_D_REG_PRMODECONT, 1}, {GIF_A_D_REG_FRAME_1, 1ULL << 16},
        {GIF_A_D_REG_ZBUF_1, 1ULL << 32}, {GIF_A_D_REG_XYOFFSET_1, 0},
        {GIF_A_D_REG_SCISSOR_1, (63ULL << 16) | (63ULL << 48)},
        {GIF_A_D_REG_TEST_1, 0x30000}, {GIF_A_D_REG_COLCLAMP, 1}, {GIF_A_D_REG_PRIM, 3},
        {GIF_A_D_REG_RGBAQ, u64(color) | (0x3f800000ULL << 32)},
        {GIF_A_D_REG_XYZ2, 0}, {GIF_A_D_REG_XYZ2, 128ULL * 16},
        {GIF_A_D_REG_XYZ2, (128ULL * 16) << 16}});
    GSPrivRegSet regs{}; regs.PMODE.EN1 = 1; regs.SMODE1.LC = 32; regs.SMODE1.SPML = 2;
    regs.DISP[0].DISPFB.FBW = 1; regs.DISP[0].DISPLAY.DW = 63; regs.DISP[0].DISPLAY.DH = 63;
    gs::Registers frame; frame.frame = number;
    frame.values[0] = regs.PMODE.U64; frame.values[1] = regs.SMODE1.U64;
    frame.values[7] = regs.DISP[0].DISPFB.U64; frame.values[8] = regs.DISP[0].DISPLAY.U64;
    gs::frame(frame);
}
void pixels(u32 color) {
    ad({{GIF_A_D_REG_BITBLTBUF, 1ULL << 16}, {GIF_A_D_REG_TRXPOS, 0},
        {GIF_A_D_REG_TRXREG, 64ULL | (64ULL << 32)}, {GIF_A_D_REG_TRXDIR, 1}});
    std::vector<u32> result(64 * 64);
    gs::read_fifo(reinterpret_cast<u8*>(result.data()), result.size() / 4);
    gs::wait();
    require(result == std::vector<u32>(4096, color), "VRAM pixels differ");
}
struct Phase { bool before_ui; double elapsed_ms; unsigned completed_before_ui; };
template<class Work> Phase occupied_main(Work work) {
    std::atomic<bool> entered{false}, done{false}, resumed{false};
    std::atomic<unsigned> completed{0};
    double elapsed = 0;
    bool before_ui = false;
    std::exception_ptr error;
    gs::release_owner();
    std::thread worker([&] {
        {
            const ps2::host::AutoreleasePool pool;
            try {
                gs::claim_owner();
                entered.store(true, std::memory_order_release);
                const auto start = Clock::now();
                work(resumed, completed);
                elapsed = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
                before_ui = !resumed.load(std::memory_order_acquire);
                gs::release_owner();
            } catch (...) {
                error = std::current_exception();
                try { gs::release_owner(); } catch (...) {}
            }
        } // Drain before main is allowed to stop servicing its queue and join.
        done.store(true, std::memory_order_release);
    });
    const auto deadline = Clock::now() + std::chrono::seconds(10);
    while (!entered.load(std::memory_order_acquire) && !done.load(std::memory_order_acquire)) {
        if (Clock::now() >= deadline) { std::fputs("SURFACE_PROBE_TIMEOUT: owner handoff\n", stderr); std::_Exit(3); }
        std::this_thread::yield();
    }
    // Deliberately do not service dispatch_get_main_queue during this interval.
    std::this_thread::sleep_for(std::chrono::milliseconds(400));
    const unsigned progress = completed.load(std::memory_order_acquire);
    resumed.store(true, std::memory_order_release);
    while (!done.load(std::memory_order_acquire)) {
        if (Clock::now() >= deadline) { std::fputs("SURFACE_PROBE_TIMEOUT: main queue resume\n", stderr); std::_Exit(3); }
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.001, true);
    }
    worker.join();
    gs::claim_owner();
    if (error) std::rethrow_exception(error);
    return {before_ui, elapsed, progress};
}
int main(int argc, char** argv) {
    const ps2::host::AutoreleasePool pool;
    try {
        require(argc == 3, "usage: surface-probe RESOURCES STATE");
        check_drawable_wait();
        const double restored_epoch_ms = check_drawable_invalidation(true);
        const double resized_generation_ms = check_drawable_invalidation(false);
        setenv("PS2_GS_RESOURCES", argv[1], 1);
        gs::init(); gs::reset(true);
        draw(0x80553311, 1); pixels(0x80553311); // Warm actual shaders while surfaceless.
        NSView* view = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 64, 64)];
        require([view window] == nil, "probe must never have a window");
        require(gs::attach_window(int(ps2::WindowTarget::Metal), nullptr, 0, view, 64, 64), "attach failed");
        require(g_gs_device->HasSurface(), "original Metal surface was not created");
        id initial = [[view layer] retain];
        require(initial != nil, "Metal layer was not attached");
        require([initial isKindOfClass:[CAMetalLayer class]], "surface is not a Metal layer");
        const unsigned presents = present_callbacks;
        ps2::host::set_presentation_available(false);
        const Phase minimized = occupied_main([&](const auto& resumed, auto& completed) {
            for (unsigned i = 0; i < 8; ++i) {
                draw(0x80553311 + i, 2 + i); pixels(0x80553311 + i);
                if (!resumed.load(std::memory_order_acquire)) completed.fetch_add(1, std::memory_order_release);
            }
        });
        require(present_callbacks - presents == 8, "original presentation path was not exercised");
        const bool retained = [view layer] == initial;
        ps2::host::set_presentation_available(true);
        const Phase restored = occupied_main([&](const auto& resumed, auto& completed) {
            gs::resize_window(80, 64);
            draw(0x80602818, 10);
            pixels(0x80602818);
            if (!resumed.load(std::memory_order_acquire)) completed.fetch_add(1, std::memory_order_release);
        });
        require(present_callbacks - presents == 9, "restored frame did not reach presentation");
        const bool same_after_restore = [view layer] == initial;
        require(g_gs_device->HasSurface() && [view layer] != nil, "surface missing after restore");
        const CGSize restored_size = [static_cast<CAMetalLayer*>(initial) drawableSize];
        require(CGSizeEqualToSize(restored_size, CGSizeMake(80, 64)), "Metal drawable size did not change");
        require([view window] == nil, "probe unexpectedly has a window");
        ps2::state::Writer state; gs::state(state);
        std::ofstream saved(argv[2], std::ios::binary);
        saved.write(reinterpret_cast<const char*>(state.out.data()), state.out.size()); saved.close();
        require(bool(saved), "snapshot write failed");
        gs::stop_presentation();
        require([view layer] == nil, "owner stop did not detach layer");
        gs::shutdown();
        [initial release]; [view release];
        require(minimized.before_ui && minimized.completed_before_ui == 8 && retained,
            "temporary unavailability stalled GS or replaced its layer");
        require(restored.before_ui && restored.completed_before_ui == 1 && same_after_restore,
            "resize or first frame waited for the main queue or replaced its layer");
        std::printf("SURFACE_PROBE_RESULT {"
            "\"unavailable_ms\":%.6f,\"unavailable_finished_before_ui\":%s,"
            "\"frames_before_ui\":%u,\"frames_total\":8,\"pixels_per_frame\":4096,"
            "\"layer_retained\":%s,\"restore_resize_and_frame_ms\":%.6f,"
            "\"restore_frame_finished_before_ui\":%s,\"layer_same_after_restore\":%s,"
            "\"restore_drawable_width\":80,\"restore_drawable_height\":64,\"snapshot_bytes\":%zu,"
            "\"owner_stop_detached\":true,\"drawable_worker_wait_bounded\":true,"
            "\"stale_drawable_rejected\":true,\"stale_drawable_epoch_64_takes_ms\":%.6f,"
            "\"stale_drawable_resize_64_takes_ms\":%.6f,\"window_created\":false,\"audio_device_opened\":false}\n",
            minimized.elapsed_ms, minimized.before_ui ? "true" : "false", minimized.completed_before_ui,
            retained ? "true" : "false", restored.elapsed_ms, restored.before_ui ? "true" : "false",
            same_after_restore ? "true" : "false", state.out.size(), restored_epoch_ms, resized_generation_ms);
        return 0;
    } catch (const std::exception& error) { std::fprintf(stderr, "SURFACE_PROBE_ERROR: %s\n", error.what()); return 2; }
}
