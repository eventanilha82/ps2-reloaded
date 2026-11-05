// Synthetic inputs and fragment goldens from a separate pinned PCSX2 SW tool.
#include "native/aa1_geometry.hpp"
#include <cstdio>
#include <fstream>
#include <vector>

int main(int argc, char **argv) {
    using namespace ps2::gs::aa1;
    if (argc != 2) return 2;
    std::ifstream input(argv[1]);
    unsigned cases = 0;
    if (!(input >> cases) || cases > 10000) return 2;
    std::uint64_t fragments = 0;
    for (unsigned n = 0; n < cases; ++n) {
        int kind;
        Point p[3];
        unsigned count;
        if (!(input >> kind >> p[0].x >> p[0].y >> p[1].x >> p[1].y >> p[2].x >> p[2].y >> count) || count > 8192) return 2;
        std::vector<Fragment> expected(count), actual;
        for (auto &f : expected) if (!(input >> f.x >> f.y >> f.coverage)) return 2;
        const auto emit = [&](Fragment f) { actual.push_back(f); };
        const Clip clip{0, 0, 63, 63};
        if (kind == 1) line(p[0], p[1], clip, emit);
        else {
            unsigned order[3]{0, 1, 2};
            std::stable_sort(order, order + 3, [&](auto a, auto b) { return p[a].y < p[b].y; });
            const auto edge = [&](unsigned i, unsigned j, unsigned k) {
                const auto a = p[i], b = p[j], c = p[k];
                const float area = (b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y);
                if (area) triangle_edge(a, b, c, area > 0 ? 1 : -1, clip, emit);
            };
            edge(order[0], order[1], order[2]);
            edge(order[0], order[2], order[1]);
            edge(order[1], order[2], order[0]);
        }
        if (actual.size() != expected.size() || !std::equal(actual.begin(), actual.end(), expected.begin(), expected.end(),
                [](auto a, auto b) { return a.x == b.x && a.y == b.y && a.coverage == b.coverage; })) {
            std::fprintf(stderr, "[aa1-reference] FAIL: case %u, kind %d, expected %zu fragments, got %zu\n", n, kind, expected.size(), actual.size());
            return 1;
        }
        fragments += count;
    }
    std::printf("[aa1-reference] %u cases, %llu fragments matched pinned PCSX2 SW coordinates and coverage exactly\n",
                cases, static_cast<unsigned long long>(fragments));
}
