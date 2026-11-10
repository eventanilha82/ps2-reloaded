// Real host producer/callback lifecycle with a deliberately slow UI teardown.
#include <SDL.h>
#include <atomic>
#include <cstdio>
#include <cstdlib>

std::atomic<bool> source_done{false};
std::atomic<bool> ui_entered{false};
bool transport_cleanly_drained();

int delayed_poll(SDL_Event *) {
    ui_entered.store(true, std::memory_order_release);
    while (!source_done.load(std::memory_order_acquire)) SDL_Delay(1);
    SDL_Delay(300); // UI/renderer cleanup must not look like ongoing production.
    if (!transport_cleanly_drained()) {
        std::fputs("[audio-shutdown] FAIL: EOF waits for UI teardown\n", stderr);
        std::exit(1);
    }
    std::puts("[audio-shutdown] passed: PCM drained before delayed UI teardown");
    return 0;
}

#define SDL_MAIN_HANDLED
#define SDL_PollEvent delayed_poll
#include "window.cpp"
#undef SDL_PollEvent

bool transport_cleanly_drained() {
    SDL_PauseAudioDevice(g_audio, 1); // Join any active callback before reading stats.
    const auto s = g_audio_output.statistics();
    return g_audio_output.drained() && g_audio_output.queued() == 0 &&
           s.written == 4800 && s.consumed == 4800 && s.callbacks != 0 &&
           s.underruns == 0 && s.concealed_frames == 0 &&
           s.refill_callbacks == 0 && s.write_stalls == 0;
}

int main() {
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) return 2;
    g_window = SDL_CreateWindow("synthetic audio lifecycle", 0, 0, 64, 64, 0);
    if (!g_window) return 2;
    SDL_AudioSpec want{}, have{};
    want.freq = 48000;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 256;
    want.callback = audio_callback;
    want.userdata = &g_audio_output;
    g_audio = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (!g_audio) return 2;
    return run_window([] {
        while (!ui_entered.load(std::memory_order_acquire)) SDL_Delay(1);
        std::int16_t block[64];
        for (unsigned i = 0; i < 32; ++i) {
            block[i * 2] = 1000;
            block[i * 2 + 1] = -1000;
        }
        for (unsigned frame = 0; frame < 4800; frame += 32) queue_audio(block, 32);
        source_done.store(true, std::memory_order_release);
        return 0;
    });
}
