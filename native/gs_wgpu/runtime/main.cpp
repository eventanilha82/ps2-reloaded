// SPDX-License-Identifier: GPL-3.0-or-later
#include "RuntimeBridge.h"
#include "macos_autorelease.hpp"
#include "ps2/system.hpp"
#include <cstdio>
#include <cstdlib>
#include <exception>

int ps2_reloaded_aot_main(int, char**);
int main(int argc, char** argv) {
    try {
#ifdef __APPLE__
        const ps2::host::AutoreleasePool pool;
#endif
        const int result = ps2_reloaded_aot_main(argc, argv);
        ps2::gs::native_backend::shutdown();
        std::fprintf(stderr, "[aot] vu1_interpreted_calls=%llu\n", (unsigned long long)ps2::vu1_interpreted_calls());
        std::fprintf(stderr, "EXPLICIT_STOP: AOT GS/%s returned result=%d\n", ps2::gs::native_backend::backend_name(), result);
        return result;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "EXPLICIT_STOP: AOT GS/%s exception at frame=%llu: %s\n",
            ps2::gs::native_backend::backend_name(), (unsigned long long)ps2::frame_count(), error.what());
        std::fflush(nullptr); std::_Exit(2);
    }
}
