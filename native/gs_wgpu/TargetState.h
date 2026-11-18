// SPDX-License-Identifier: GPL-3.0-or-later
// Supplement to Freeze: target pixels/metadata and their GS epochs/cursors.
// Data-only transport; cache policy and command decoding stay in the core.
#pragma once
#include <array>
#include <cstdint>
#include <span>
#include <vector>
namespace gswgpu::target_state {
inline constexpr std::size_t max_pixel_bytes = 512u << 20;
inline constexpr std::uint32_t max_targets = 256, max_dirty = 65536;
struct Dirty {
    std::array<std::int32_t, 4> rect{};
    std::uint32_t psm{}, bw{}, rgba{}, linear{};
};
struct Target {
    std::uint32_t type{};
    std::uint64_t tex0{}, texa{}, last_draw{};
    std::int32_t width{}, height{}, age{}, alpha_min{}, alpha_max{}, readbacks{};
    float scale{}, offset{};
    std::uint32_t end_block{}, flags{}, physical_width{}, physical_height{};
    std::array<std::int32_t, 4> valid{}, drawn{};
    std::vector<Dirty> dirty;
    // Color: tightly packed RGBA8. Depth: f32 bit plane, then stencil u8 plane.
    std::vector<std::uint8_t> pixels;
};
using Targets = std::vector<Target>;
struct Transfer {
    std::uint64_t blit{}, draw{};
    std::array<std::int32_t, 4> rect{};
    std::uint32_t type{};
};
struct PathState {
    std::uint32_t loops{}, nreg{}, reg{}, type{};
    std::array<std::uint8_t, 16> regs{};
};
struct State {
    std::array<PathState, 4> paths{};
    std::uint64_t draw_epoch{}, last_transfer_draw{}, transfer_epoch{};
    std::vector<Transfer> transfers;
    Targets targets;
};
State capture();
void append(std::vector<std::uint8_t>& output, const State& state);
State decode(std::span<const std::uint8_t> input);
void validate_paths(const State& state, std::span<const std::uint8_t> frontend);
void restore(const State& state);
}
