// Exact resource boundaries; no GPU, renderer or commercial input required.
#include "native/gpu_scale.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>
int main() {
    using namespace ps2::host::scale;
    std::uint32_t value = 99;
    assert(parse(nullptr, value) && value == 1);
    assert(fit(1, scratch_bytes, scratch_bytes, 2048) == 0);
    for (const char *bad : {"", "0", "9", "-1", "2x", " 2", "2 ", "99999999999999999999"})
        assert(!parse(bad, value));
    constexpr std::array<std::uint64_t, 8> largest_mib{16, 40, 80, 136, 208, 296, 400, 520};
    for (std::uint32_t scale = 1; scale <= maximum; ++scale) {
        const char text[] = {static_cast<char>('0' + scale), '\0'};
        assert(parse(text, value) && value == scale);
        const std::uint64_t bytes = largest_mib[scale - 1] * 1024 * 1024;
        assert(fit(scale, bytes, bytes, 2048u * scale) == scale);
        assert(fit(scale, bytes - 1, bytes, 2048u * scale) == scale - 1);
        assert(fit(scale, bytes, bytes - 1, 2048u * scale) == scale - 1);
        assert(fit(scale, bytes, bytes, 2048u * scale - 1) == scale - 1);
    }
    constexpr auto unlimited = std::numeric_limits<std::uint64_t>::max();
    assert(fit(8, unlimited, unlimited, 16384) == 8);
    assert(fit(8, unlimited, unlimited, 8192) == 4);
    assert(fit(8, unlimited, 128ull * 1024 * 1024, 16384) == 3);
    assert(fit(0, unlimited, unlimited, 16384) == 0);
    assert(fit(9, unlimited, unlimited, 16384) == 0);
    assert(fit(1, 0, unlimited, 16384) == 0);
    std::puts("[gpu-scale] parse and exact buffer/binding/texture boundaries passed (1x-8x)");
}
