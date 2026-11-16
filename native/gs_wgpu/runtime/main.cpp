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
        const ps2::host::AutoreleasePool pool;
        const int result = ps2_reloaded_aot_main(argc, argv);
        ps2::gs::native_backend::shutdown();
        std::fprintf(stderr, "EXPLICIT_STOP: AOT GS/wgpu returned result=%d\n", result);
        return result;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "EXPLICIT_STOP: AOT GS/wgpu exception at frame=%llu: %s\n",
            (unsigned long long)ps2::frame_count(), error.what());
        std::fflush(nullptr); std::_Exit(2);
    }
}
