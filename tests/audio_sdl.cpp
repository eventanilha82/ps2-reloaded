// Exercise the actual SDL host adapter with a dummy output device, no window.
#define SDL_MAIN_HANDLED
#include "window.cpp"

int main() {
    if (SDL_Init(SDL_INIT_AUDIO) != 0) return 1;
    SDL_AudioSpec want{}, have{};
    want.freq = 48000;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 256;
    want.callback = audio_callback;
    want.userdata = &g_audio_output;
    g_audio = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (!g_audio || SDL_GetAudioDeviceStatus(g_audio) != SDL_AUDIO_PAUSED) return 1;
    std::int16_t block[64];
    for (unsigned i = 0; i < 32; ++i) { block[i * 2] = 1000; block[i * 2 + 1] = -1000; }
    for (unsigned frame = 0; frame < 2048; frame += 32) queue_audio(block, 32);
    if (g_audio_started || SDL_GetAudioDeviceStatus(g_audio) != SDL_AUDIO_PAUSED) return 1;
    for (unsigned frame = 2048; frame < 4800; frame += 32) queue_audio(block, 32);
    if (!g_audio_started) return 1;
    close_audio();
    const auto statistics = g_audio_output.statistics();
    if (!g_audio_output.drained() || statistics.written != 4800 || statistics.consumed != 4800 ||
        !statistics.callbacks || statistics.underruns || statistics.write_stalls) {
        std::fputs("[audio-sdl] FAIL: prefill, callback or drain lost frames\n", stderr);
        return 1;
    }
    SDL_Quit();
    std::puts("[audio-sdl] passed: paused prefill, actual callback, all 4800 PCM frames drained, no underrun/drop");
}
