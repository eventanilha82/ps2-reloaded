// SPDX-License-Identifier: GPL-3.0-or-later
// Own GIF/VRAM input on the actual runtime seam. No game or guest CPU is run.
#include "gs_wgpu/runtime/RuntimeBridge.h"
#include "gs_wgpu/runtime/Services.h"
#include "gs_wgpu/MetalDevice.h"
#include "PerformanceMetrics.h"
#include "GS/GSRegs.h"
#include "GS/Renderers/Common/GSDevice.h"
#include "ps2/state.hpp"
#include "macos_autorelease.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <span>
#include <stdexcept>
#include <thread>

namespace gs = ps2::gs::native_backend;
namespace {
unsigned checks = 0;
void require(bool ok, const char* label) {
    ++checks;
    if (!ok) throw std::runtime_error(label);
    std::printf("CASE %s ok=1\n", label);
}
struct alignas(16) Qword { u64 lo, hi; };
using Reg = std::pair<u8, u64>;
void ad(std::initializer_list<Reg> values) {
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
std::vector<u32> pixels() {
    ad({{GIF_A_D_REG_BITBLTBUF, 1ULL << 16}, {GIF_A_D_REG_TRXPOS, 0},
        {GIF_A_D_REG_TRXREG, 64ULL | (64ULL << 32)}, {GIF_A_D_REG_TRXDIR, 1}});
    std::vector<u32> result(64 * 64);
    gs::read_fifo(reinterpret_cast<u8*>(result.data()), result.size() / 4);
    gs::wait(); return result;
}
}
int main(int argc, char** argv) {
    if (argc != 2) { std::fprintf(stderr, "usage: gs-runtime-checks METAL_RESOURCES\n"); return 2; }
    const ps2::host::AutoreleasePool pool;
    try {
        setenv("PS2_GS_RESOURCES", argv[1], 1);
        require(!gs::gpu_timing_available(), "no_timing_before_device");
        gs::init(); gs::reset(true);
        require(gs::gpu_timing_available(), "real_Metal_command_timing_available");
        require(gs::gpu_busy_ms() == 0, "new_session_counter_is_zero");
        draw(0x80703010, 1);
        require(pixels() == std::vector<u32>(4096, 0x80703010), "timed_drawing_pixels");
        const double first = gs::gpu_busy_ms();
        require(std::isfinite(first) && first > 0, "completed_GPU_work_is_measured");
        require(g_gs_device->GetAndResetAccumulatedGPUTime() == 0, "bridge_wait_drains_original_counter_once");
        bool same = false;
        std::thread reader([&] { same = gs::gpu_timing_available() && gs::gpu_busy_ms() == first; });
        reader.join();
        require(same && gs::gpu_busy_ms() == first, "cross_thread_queries_are_nondestructive");
        gs::stats(); gs::stats();
        require(gs::gpu_busy_ms() == first, "repeated_stats_do_not_double_count");
        draw(0x80703010, 2);
        const double callback_start = gs::gpu_busy_ms();
        // Exercise the original Present -> host handoff with a real measured
        // interval. No surface is opened; window presentation is a separate gate.
        gswgpu::metal::wait();
        const float presented = g_gs_device->GetAndResetAccumulatedGPUTime();
        require(presented > 0, "real_completed_interval_for_present_handoff");
        PerformanceMetrics::OnGPUPresent(presented, 0, 0);
        gs::stats(); gs::stats();
        require(gs::gpu_busy_ms() == callback_start + presented, "present_and_tail_collection_do_not_double_count");
        ps2::state::Writer before; gs::state(before);
        const double saved_time = gs::gpu_busy_ms();
        gs::stats();
        ps2::state::Writer after; gs::state(after);
        require(before.out == after.out, "telemetry_preserves_snapshot_bytes");
        gs::wait();
        // Original device toggle is a test control, not a product option.
        require(g_gs_device->SetGPUTimingEnabled(false), "original_timing_disable_control");
        const double disabled = gs::gpu_busy_ms();
        draw(0x801070b0, 3);
        require(pixels() == std::vector<u32>(4096, 0x801070b0), "disabled_timing_still_renders");
        require(gs::gpu_busy_ms() == disabled, "disabled_control_excludes_CPU_elapsed_time");
        require(g_gs_device->SetGPUTimingEnabled(true), "original_timing_reenabled");
        draw(0x80703010, 4);
        require(pixels() == std::vector<u32>(4096, 0x80703010), "timing_toggle_preserves_rendering");
        require(gs::gpu_busy_ms() > disabled, "new_completed_work_advances_counter");
        const double prior_load = gs::gpu_busy_ms();
        ps2::state::Reader restore(before.out.data(), before.out.size()); gs::state(restore);
        require(gs::gpu_busy_ms() >= prior_load && gs::gpu_busy_ms() >= saved_time,
            "guest_load_does_not_rewind_host_GPU_time");
        gs::wait(); gs::shutdown();
        require(!gs::gpu_timing_available() && !g_gs_device, "owner_teardown_releases_timing_capability");
        gs::init();
        require(gs::gpu_timing_available() && gs::gpu_busy_ms() == 0, "next_session_has_fresh_counter");
        gs::shutdown();
        require(host_errors == 0, "no_host_errors");
        std::printf("RESULT runtime_timing_checks=%u failures=0 host_errors=%u\n", checks, host_errors);
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAIL %s\n", error.what()); gs::shutdown(); return 1;
    }
}
