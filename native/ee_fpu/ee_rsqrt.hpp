// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>

// Numeric EE result only. The caller owns FCR31; VU keeps its existing helper.
extern "C" std::uint32_t ps2_reloaded_ee_div(std::uint32_t a, std::uint32_t b);
extern "C" std::uint32_t ps2_reloaded_ee_sqrt(std::uint32_t b);
extern "C" std::uint32_t ps2_reloaded_ee_rsqrt(std::uint32_t a, std::uint32_t b);
extern "C" std::uint32_t ps2_reloaded_ee_mul(std::uint32_t a, std::uint32_t b);
