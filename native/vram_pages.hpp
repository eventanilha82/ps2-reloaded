// Conservative native-decode hint, not authority over texture filtering.
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

namespace ps2::host::vram_pages {
constexpr std::uint64_t page_bytes = 8192;
constexpr std::uint64_t page_count = 512;
constexpr std::uint64_t memory_bytes = page_bytes * page_count;
using Bits = std::array<bool, page_count>;

struct Span { std::uint32_t lo = 0, hi = 0; };

// GS transfer coordinates wrap independently in an 11-bit space.
inline std::array<Span, 2> wrapped(std::uint32_t start, std::uint32_t length) {
    if (!length) return {};
    if (length >= 2048) return {{{0, 2048}, {0, 0}}};
    start &= 2047;
    const auto end = start + length;
    if (end <= 2048) return {{{start, end}, {0, 0}}};
    return {{{start, 2048}, {0, end - 2048}}};
}

inline void mark(Bits &bits, std::uint64_t lo, std::uint64_t hi) {
    if (lo >= hi) return;
    const auto first = lo / page_bytes;
    const auto count = std::min(page_count, (hi - 1) / page_bytes - first + 1);
    for (std::uint64_t i = 0; i < count; ++i) bits[(first + i) % page_count] = true;
}

inline bool any(const Bits &bits, std::uint64_t lo, std::uint64_t hi) {
    if (lo >= hi) return false;
    const auto first = lo / page_bytes;
    const auto count = std::min(page_count, (hi - 1) / page_bytes - first + 1);
    for (std::uint64_t i = 0; i < count; ++i)
        if (bits[(first + i) % page_count]) return true;
    return false;
}

// Caller must prove that every bit of each byte in [lo,hi) was replaced
// uniformly in all sample planes. Partial boundary pages remain marked.
inline void clear_complete(Bits &bits, std::uint64_t lo, std::uint64_t hi) {
    if (lo >= hi) return;
    if (hi - lo >= memory_bytes) { bits.fill(false); return; }
    const auto first = lo / page_bytes + (lo % page_bytes != 0);
    const auto end = hi / page_bytes;
    for (auto page = first; page < end; ++page) bits[page % page_count] = false;
}
} // namespace ps2::host::vram_pages
