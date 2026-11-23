// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>

// Numeric EE result only. The caller owns FCR31; VU keeps its existing helper.
extern "C" std::uint32_t ps2_reloaded_ee_div(std::uint32_t a, std::uint32_t b);
extern "C" std::uint32_t ps2_reloaded_ee_sqrt(std::uint32_t b);
extern "C" std::uint32_t ps2_reloaded_ee_rsqrt(std::uint32_t a, std::uint32_t b);
// Arithmetic result: raw encoding in bits 0..31, overflow in bit 32,
// underflow in bit 33. Bits 34..63 are zero. Only overflow enters ACC history;
// the caller owns FCR31 and decides whether to write ACC.
extern "C" std::uint64_t ps2_reloaded_ee_mul(std::uint32_t a, std::uint32_t b);
extern "C" std::uint64_t ps2_reloaded_ee_add(std::uint32_t a, std::uint32_t b);
extern "C" std::uint64_t ps2_reloaded_ee_sub(std::uint32_t a, std::uint32_t b);
extern "C" std::uint64_t ps2_reloaded_ee_madd(std::uint64_t acc, std::uint32_t a, std::uint32_t b);
extern "C" std::uint64_t ps2_reloaded_ee_msub(std::uint64_t acc, std::uint32_t a, std::uint32_t b);
