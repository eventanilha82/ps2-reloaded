// SPDX-License-Identifier: GPL-3.0-or-later
// Submission/drain and lossless snapshot planes on the original GSDeviceVK.
#pragma once
#include <memory>
#include <cstdint>
#include <span>
#include <vector>
class GSDevice;
class GSTexture;
namespace gswgpu::vulkan {
std::unique_ptr<GSDevice> create();
void flush();
void wait();
// Bit 0 explicitly records absence of a native stencil plane.
std::uint32_t snapshot_flags();
void validate_depth_planes(std::span<const std::uint8_t> planes, std::uint32_t width, std::uint32_t height);
std::vector<std::uint8_t> read_depth(GSTexture& texture);
void write_depth(GSTexture& texture, std::span<const std::uint8_t> planes);
}
