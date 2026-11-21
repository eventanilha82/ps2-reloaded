// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <atomic>
namespace ps2 { struct WindowTarget; }
bool set_gs_window(const ps2::WindowTarget& target);
extern unsigned host_errors, present_callbacks;
// Completed GS command-buffer time in milliseconds; never serialized with the guest.
extern std::atomic<double> host_gpu_time;
void set_gs_window(void* layer, unsigned width, unsigned height, float scale);
void resize_gs_window(unsigned width, unsigned height);
void release_gs_host_memory();
