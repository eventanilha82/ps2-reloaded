// SPDX-License-Identifier: GPL-3.0-or-later
// Host submission/drain operations; rendering stays in the original GSDeviceMTL.
#pragma once
#include <memory>
#include <cstdint>
#include <span>
#include <vector>
class GSDevice;
class GSTexture;
namespace gswgpu::metal {
std::unique_ptr<GSDevice> create();
void flush();
void wait();
// Lossless planes of the existing Depth32Float_Stencil8 target. Only used at
// snapshot boundaries; no conversion shader or per-frame synchronization.
std::vector<std::uint8_t> read_depth(GSTexture& texture);
void write_depth(GSTexture& texture, std::span<const std::uint8_t> planes);
}
