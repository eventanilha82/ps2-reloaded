// Expose the actual family gate for an independent contract matrix in Python.
#include "state_format.hpp"
#include <cstdio>
int main() {
    std::printf("{\"current\":%u,\"accepted\":[", ps2::state::kCurrentFormat);
    bool comma = false;
    for (unsigned v = 0; v < 32; ++v) if (ps2::state::accepts_format(v)) {
        std::printf("%s%u", comma ? "," : "", v);
        comma = true;
    }
    std::puts("]}");
}
