// SPDX-License-Identifier: GPL-3.0-or-later
// Candidate DSP API. Original DSP code stays in its pinned source tree.
#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
namespace ps2_reloaded::spu2 {
struct Host {
    std::uint8_t* (*memory)(std::uint32_t);
    std::uint32_t& (*dma_register)(unsigned, bool);
    void (*irq)();
    void (*dma_done)(unsigned);
    void (*output)(const std::int16_t*, std::size_t);
};
void bind(Host);
void reset(std::uint64_t);
void advance(std::uint64_t);
void flush_output();
std::uint16_t* ram();
std::uint16_t read(std::uint32_t);
void write(std::uint32_t, std::uint16_t);
void dma(unsigned, std::uint32_t, bool);
void stop_dma(unsigned);
std::uint64_t deadline();
std::vector<std::uint8_t> save();
void load(std::span<const std::uint8_t>);
void dump_voices();
// Host bindings used by the original bus-access spelling in wrapper units.
std::uint8_t* bus_memory(std::uint32_t);
std::uint32_t& bus_dma_register(unsigned, bool);
}
