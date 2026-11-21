// SPDX-License-Identifier: GPL-3.0-or-later
// Host backing for the original GS's repeated VRAM aliases; one GS owner thread.
#pragma once
#include <cstddef>
namespace gswgpu::host_memory {
void* allocate(std::size_t size, std::size_t repeat) noexcept;
bool release(void* base, std::size_t size, std::size_t repeat) noexcept;
}
