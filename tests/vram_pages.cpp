#include "../native/vram_pages.hpp"
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

int main() {
    namespace pages = ps2::host::vram_pages;
    using Range = std::pair<std::uint64_t, std::uint64_t>;
    constexpr auto p = pages::page_bytes, m = pages::memory_bytes;
    std::vector<Range> ranges{{0, 0}, {1, 0}, {0, 1}, {p - 1, p}, {p, p + 1},
        {p - 1, p + 1}, {0, p}, {256, p + 256}, {256, 2 * p + 256},
        {m - 256, m + 256}, {m - 256, m + 2 * p + 256},
        {1, m + 1}, {256, 2 * m + 256}, {0, 3 * m},
        {std::numeric_limits<std::uint64_t>::max() - 9000, std::numeric_limits<std::uint64_t>::max()}};
    std::uint64_t random = 0x9E3779B97F4A7C15ull;
    for (unsigned i = 0; i < 128; ++i) {
        random = random * 6364136223846793005ull + 1442695040888963407ull;
        const auto lo = random % (3 * m);
        ranges.push_back({lo, lo + (random >> 32) % (3 * p)});
    }
    try {
        unsigned axes = 0;
        for (auto start : {0u, 1u, 63u, 2040u, 2047u, 2048u, 4095u, std::numeric_limits<std::uint32_t>::max()})
            for (auto length : {0u, 1u, 8u, 32u, 128u, 2047u, 2048u, 4095u, std::numeric_limits<std::uint32_t>::max()}) {
                std::array<bool, 2048> actual{}, expected{};
                for (std::uint64_t i = 0; i < std::min<std::uint64_t>(length, 2048); ++i)
                    expected[(std::uint64_t(start) + i) % 2048] = true;
                for (const auto span : pages::wrapped(start, length)) {
                    if (span.lo > span.hi || span.hi > 2048) throw std::runtime_error("invalid coordinate span");
                    for (auto at = span.lo; at < span.hi; ++at) actual[at] = true;
                }
                if (actual != expected) throw std::runtime_error("wrapped coordinates differ from byte enumeration");
                ++axes;
            }
        for (const auto &[lo, hi] : ranges) {
            // Enumerate physical bytes, independently of the helper's page
            // boundary arithmetic. At most one complete VRAM period is needed.
            std::array<unsigned, pages::page_count> covered{};
            if (lo < hi) for (std::uint64_t i = 0; i < std::min(hi - lo, m); ++i)
                ++covered[((lo + i) % m) / p];
            for (unsigned pattern = 0; pattern < 3; ++pattern) {
                pages::Bits initial{};
                for (unsigned page = 0; page < initial.size(); ++page)
                    initial[page] = pattern == 1 || (pattern == 2 && page % 7 == 0);
                bool expected_any = false;
                auto marked = initial, cleared = initial;
                for (unsigned page = 0; page < initial.size(); ++page) {
                    expected_any |= initial[page] && covered[page] != 0;
                    if (covered[page]) marked[page] = true;
                    if (covered[page] == p) cleared[page] = false;
                }
                if (pages::any(initial, lo, hi) != expected_any)
                    throw std::runtime_error("query missed a touched physical page");
                auto actual = initial;
                pages::mark(actual, lo, hi);
                if (actual != marked) throw std::runtime_error("mark differs from byte coverage");
                actual = initial;
                pages::clear_complete(actual, lo, hi);
                if (actual != cleared) throw std::runtime_error("clear changed an incomplete physical page");
            }
        }
        std::printf("[vram-pages] passed: %zu byte-oracle ranges, three initial masks, mark/query/complete-clear, %u wrapped axes\n", ranges.size(), axes);
        return 0;
    } catch (const std::exception &e) {
        std::fprintf(stderr, "[vram-pages] FAIL: %s\n", e.what());
        return 1;
    }
}
