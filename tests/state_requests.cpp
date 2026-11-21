// SPDX-License-Identifier: GPL-3.0-or-later
// Own integration caller for the unchanged host and public state-request API.
#include "ps2/state_request.hpp"
#include "ps2/system.hpp"
#include <atomic>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

int ps2_reloaded_original_aot_main(int, char**);
namespace {
std::string mode, path;
std::atomic<int> accepted{0}, rejected{0}, completed{0};
std::atomic<int> was_loading{-1}, succeeded{-1}, reentered{-1};
std::thread producer;
bool requested = false;

void complete(bool loading, bool success) {
    was_loading.store(loading);
    succeeded.store(success);
    completed.fetch_add(1);
    if (mode != "save-early") {
        reentered.store(ps2::request_state_operation(false, path.c_str(), nullptr));
    }
}
void enqueue() {
    const bool loading = mode == "load-tail" || mode == "bad-load";
    if (ps2::request_state_operation(loading, path.c_str(), complete)) accepted.fetch_add(1);
    else rejected.fetch_add(1);
}
}

int ps2_reloaded_aot_main(int argc, char** argv) {
    if (argc < 5) return 2;
    mode = argv[1];
    path = argv[2];
    if (mode != "save-early" && mode != "save-tail" && mode != "load-tail" &&
        mode != "save-error-tail" && mode != "bad-load" && mode != "contended-tail" &&
        mode != "closing-race") return 2;
    const bool early = mode == "save-early" || mode == "bad-load";
    ps2::g_options.on_vblank = [early] {
        if (requested || ps2::frame_count() != (early ? 6u : 8u)) return;
        requested = true;
        producer = std::thread(enqueue);
        if (mode == "contended-tail") {
            std::thread other(enqueue);
            other.join();
        }
        if (mode != "closing-race") producer.join();
    };
    std::vector<char*> args{argv[0]};
    for (int i = 3; i < argc; ++i) args.push_back(argv[i]);
    args.push_back(nullptr);
    const int result = ps2_reloaded_original_aot_main(static_cast<int>(args.size() - 1), args.data());
    if (producer.joinable()) producer.join();
    const bool post_accepted = ps2::request_state_operation(false, path.c_str(), nullptr);
    const bool loading = mode == "load-tail" || mode == "bad-load";
    const bool success = mode != "load-tail" && mode != "save-error-tail" && mode != "bad-load";
    const int wanted_result = mode == "save-error-tail" || mode == "bad-load" ? 1 : 0;
    const int wanted_producers = mode == "contended-tail" ? 2 : 1;
    bool passed = requested && !post_accepted && accepted.load() + rejected.load() == wanted_producers &&
                  result == wanted_result && ps2::frame_count() == (mode == "bad-load" ? 6u : 8u);
    if (mode != "closing-race") passed = passed && accepted.load() == 1;
    passed = passed && completed.load() == accepted.load();
    if (completed.load()) {
        passed = passed && was_loading.load() == loading && succeeded.load() == success;
        if (mode != "save-early") passed = passed && reentered.load() == 0;
    }
    std::fprintf(stderr, "STATE_REQUEST_TEST mode=%s accepted=%d rejected=%d completed=%d loading=%d success=%d reentry=%d post_accepted=%d runtime_result=%d passed=%d\n",
        mode.c_str(), accepted.load(), rejected.load(), completed.load(), was_loading.load(), succeeded.load(),
        reentered.load(), post_accepted, result, passed);
    // Keep the real runtime result for expected I/O failures; checker failures are distinct.
    return passed ? result : 3;
}
