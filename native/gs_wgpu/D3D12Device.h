// SPDX-License-Identifier: GPL-3.0-or-later
// Host submission/drain and lossless snapshot planes on the original GSDevice12.
#pragma once
#include <memory>
#include <cstdint>
#include <span>
#include <vector>
class GSDevice;
class GSTexture;
namespace gswgpu::direct3d12 {
std::unique_ptr<GSDevice> create();
void flush();
void wait();
std::vector<std::uint8_t> read_depth(GSTexture& texture);
void write_depth(GSTexture& texture, std::span<const std::uint8_t> planes);
}
