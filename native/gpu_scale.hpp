// Resource planning for the existing GS renderer; no pixel or game rules.
#pragma once
#include <cstdint>

namespace ps2::host::scale {
constexpr std::uint32_t maximum = 8;
constexpr std::uint64_t scratch_bytes = 8ull * 1024 * 1024;
constexpr std::uint64_t fixed_bytes = 16ull * 1024 * 1024;

inline bool parse(const char *text, std::uint32_t &requested) {
    requested = 1;
    if (!text) return true;
    if (text[0] < '1' || text[0] > '8' || text[1] != '\0') return false;
    requested = static_cast<std::uint32_t>(text[0] - '0');
    return true;
}

constexpr std::uint32_t fit(std::uint32_t requested, std::uint64_t buffer_limit,
                            std::uint64_t binding_limit, std::uint32_t texture_limit) {
    if (requested == 0 || requested > maximum) return 0;
    for (std::uint32_t scale = requested; scale; --scale) {
        const std::uint64_t scaled = scratch_bytes * scale * scale + (scale > 1 ? scratch_bytes : 0);
        const std::uint64_t bytes = scaled > fixed_bytes ? scaled : fixed_bytes;
        // Cover scratch plus the fixed texture/decode buffers. Dynamic draw
        // buffers still depend on the scene. Reserve the full GS
        // coordinate range for any scanout, rather than assume one game's size.
        if (bytes <= buffer_limit && bytes <= binding_limit && 2048u * scale <= texture_limit)
            return scale;
    }
    return 0;
}
} // namespace ps2::host::scale
