// SPDX-License-Identifier: GPL-3.0-or-later
// Integration seam to the original PS2 Web Recomp queue/GS; no guest CPU ABI.
#pragma once
#include <array>
#include <cstdint>
#include <vector>
namespace ps2::state { class Stream; }
namespace ps2::gs::native_backend {
struct Registers {
    std::array<std::uint64_t, 19> values{};
    std::uint64_t frame = 0;
    std::uint32_t field = 0;
};
void init();
void shutdown();
// Report the real result/counter after owner shutdown, before return or _Exit.
void report_exit(int result);
void release_owner();
void claim_owner();
// Transport the existing SDL/PS2 window descriptor; GS owns the native surface.
bool attach_window(int kind, void* display, std::uint64_t window, void* native_surface, std::uint32_t width, std::uint32_t height);
const char* backend_name();
void resize_window(std::uint32_t width, std::uint32_t height);
void stop_presentation();
// Asynchronous, cumulative completed-command time; not whole-GPU utilization.
bool gpu_timing_available();
double gpu_busy_ms();
void reset(bool hard);
void gif_reset();
void transfer(int path, const std::uint8_t* data, std::uint32_t qwords);
void read_fifo(std::uint8_t* data, std::uint32_t qwords);
void frame(const Registers& registers);
bool display(std::vector<std::uint32_t>& pixels, std::uint32_t& width, std::uint32_t& height);
void wait();
void state(ps2::state::Stream& stream);
std::uint64_t primitives();
void stats();
}
