// Test-only path reporter; it reads an existing counter and changes no VU state.
#include "ps2/system.hpp"
#include <cstdio>

namespace {
struct Report {
    ~Report() {
        std::fprintf(stderr, "[vu-oracle] fast_interpreted_calls=%llu\n",
                     static_cast<unsigned long long>(ps2::vu1_interpreted_calls()));
    }
} report;
}

// Supplying this symbol before libps2game.a prevents pulling its registry.
// The same synthetic EE program then exercises the existing fallback path.
#ifdef PS2_TEST_EMPTY_VU_REGISTRY
void register_generated_vu() {}
#endif
