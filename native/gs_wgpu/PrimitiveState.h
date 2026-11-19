// SPDX-License-Identifier: GPL-3.0-or-later
// Data transport for the existing GS frontend's unfinished primitive.
#pragma once
#include <array>
#include <cstdint>
#include <span>
#include <vector>
namespace gswgpu::primitive_state {
inline constexpr std::uint32_t max_vertices = 1u << 20;
inline constexpr std::size_t max_bytes = 108 + std::size_t(max_vertices) * 32;
struct State {
    std::uint32_t head{}, next{}, xy_tail{}, flags{};
    std::uint64_t prim{};
    std::array<std::array<std::uint32_t, 4>, 5> xy{};
    std::vector<std::array<std::uint32_t, 8>> vertices;
};
State capture();
std::vector<std::uint8_t> encode(const State& state);
State decode(std::span<const std::uint8_t> bytes);
void validate_frontend(const State& state, std::span<const std::uint8_t> raw);
void restore(const State& state);
}
