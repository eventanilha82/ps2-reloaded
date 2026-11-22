// SPDX-License-Identifier: MIT
// Real SDL API contracts with dummy devices; no physical output or guest CPU.
#include <SDL.h>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

static void require(bool condition, const char* message)
{
    if (!condition) { std::fprintf(stderr, "%s: %s\n", message, SDL_GetError()); std::exit(1); }
}
struct Audio {
    std::atomic<unsigned> callbacks{0};
    std::atomic<unsigned> frames{0};
    std::atomic<bool> invalid{false};
};
static void SDLCALL fill_audio(void* opaque, Uint8* stream, int bytes)
{
    auto& audio = *static_cast<Audio*>(opaque);
    if (bytes <= 0 || bytes % 4 != 0) { audio.invalid = true; return; }
    auto* samples = reinterpret_cast<Sint16*>(stream);
    for (int i = 0; i < bytes / 2; i += 2) { samples[i] = 1024; samples[i + 1] = -1024; }
    audio.frames += static_cast<unsigned>(bytes / 4);
    ++audio.callbacks;
}
static void await_frames(Audio& audio, unsigned before)
{
    const auto end = SDL_GetTicks64() + 2000;
    while (audio.frames <= before && SDL_GetTicks64() < end) SDL_Delay(1);
    require(audio.frames > before && !audio.invalid, "SDL audio callback did not produce stereo PCM");
}
int main()
{
    SDL_SetMainReady();
    require(SDL_setenv("SDL_VIDEODRIVER", "dummy", 1) == 0, "Cannot select dummy video");
    require(SDL_setenv("SDL_AUDIODRIVER", "dummy", 1) == 0, "Cannot select dummy audio");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    require(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_JOYSTICK | SDL_INIT_EVENTS) == 0, "SDL_Init failed");
    SDL_version version{}; SDL_GetVersion(&version);
    require(version.major == 2 && version.minor == 32 && version.patch == 10, "Wrong linked SDL version");
    require(std::strcmp(SDL_GetCurrentVideoDriver(), "dummy") == 0 &&
        std::strcmp(SDL_GetCurrentAudioDriver(), "dummy") == 0, "Physical driver unexpectedly selected");
    auto* window = SDL_CreateWindow("PS2 Reloaded own SDL contract", 0, 0, 96, 64, SDL_WINDOW_HIDDEN);
    require(window && (SDL_GetWindowFlags(window) & SDL_WINDOW_HIDDEN), "Hidden dummy window failed");
    SDL_ShowWindow(window);
    require((SDL_GetWindowFlags(window) & SDL_WINDOW_SHOWN) != 0, "Dummy window show failed");
    SDL_SetWindowSize(window, 160, 90);
    int width = 0, height = 0; SDL_GetWindowSize(window, &width, &height);
    require(width == 160 && height == 90, "Dummy window resize failed");
    SDL_HideWindow(window);
    require((SDL_GetWindowFlags(window) & SDL_WINDOW_HIDDEN) != 0, "Dummy window hide failed");
    SDL_Event event{}; event.type = SDL_USEREVENT; event.user.code = 0x51A7;
    require(SDL_PushEvent(&event) == 1, "SDL event push failed");
    int delivered = 0;
    while (SDL_PollEvent(&event)) if (event.type == SDL_USEREVENT && event.user.code == 0x51A7) ++delivered;
    require(delivered == 1, "SDL event was not delivered exactly once");
    const int index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 6, 16, 1);
    require(index >= 0, "Cannot attach virtual joystick");
    auto* joystick = SDL_JoystickOpen(index);
    require(joystick && SDL_JoystickIsVirtual(index), "Cannot open virtual joystick");
    require(SDL_JoystickNumButtons(joystick) == 16 && SDL_JoystickNumAxes(joystick) == 6 &&
        SDL_JoystickNumHats(joystick) == 1, "Virtual joystick capabilities differ");
    for (int button = 0; button < 16; ++button) {
        require(SDL_JoystickSetVirtualButton(joystick, button, SDL_PRESSED) == 0, "Set virtual button failed");
        SDL_JoystickUpdate();
        for (int other = 0; other < 16; ++other)
            require(SDL_JoystickGetButton(joystick, other) == (other == button ? SDL_PRESSED : SDL_RELEASED), "Button state or isolation failed");
        require(SDL_JoystickSetVirtualButton(joystick, button, SDL_RELEASED) == 0, "Release virtual button failed");
        SDL_JoystickUpdate();
        require(SDL_JoystickGetButton(joystick, button) == SDL_RELEASED, "Button release was lost");
    }
    for (int axis = 0; axis < 6; ++axis) {
        for (Sint16 value : {Sint16(-32768), Sint16(0), Sint16(32767)}) {
            require(SDL_JoystickSetVirtualAxis(joystick, axis, value) == 0, "Set virtual axis failed");
            SDL_JoystickUpdate();
            require(SDL_JoystickGetAxis(joystick, axis) == value, "Virtual axis value changed");
        }
    }
    const Uint8 hats[] = {SDL_HAT_CENTERED, SDL_HAT_UP, SDL_HAT_RIGHTUP, SDL_HAT_RIGHT,
        SDL_HAT_RIGHTDOWN, SDL_HAT_DOWN, SDL_HAT_LEFTDOWN, SDL_HAT_LEFT, SDL_HAT_LEFTUP};
    for (const auto hat : hats) {
        require(SDL_JoystickSetVirtualHat(joystick, 0, hat) == 0, "Set virtual hat failed");
        SDL_JoystickUpdate();
        require(SDL_JoystickGetHat(joystick, 0) == hat, "Virtual hat value changed");
    }
    SDL_JoystickClose(joystick);
    require(SDL_JoystickDetachVirtual(index) == 0, "Detach virtual joystick failed");
    unsigned total_callbacks = 0, total_frames = 0;
    for (int cycle = 0; cycle < 2; ++cycle) {
        Audio audio; SDL_AudioSpec requested{}, actual{};
        requested.freq = 48000; requested.format = AUDIO_S16SYS; requested.channels = 2;
        requested.samples = 256; requested.callback = fill_audio; requested.userdata = &audio;
        const auto device = SDL_OpenAudioDevice(nullptr, 0, &requested, &actual, 0);
        require(device && actual.freq == 48000 && actual.format == AUDIO_S16SYS && actual.channels == 2,
            "SDL stereo PCM device contract failed");
        require(audio.frames == 0, "SDL audio started before unpause");
        SDL_PauseAudioDevice(device, 0); await_frames(audio, 0);
        SDL_PauseAudioDevice(device, 1);
        const auto paused = audio.frames.load(); SDL_Delay(20);
        require(audio.frames == paused, "SDL audio callback continued while paused");
        SDL_PauseAudioDevice(device, 0); await_frames(audio, paused);
        SDL_CloseAudioDevice(device);
        require(!audio.invalid && audio.callbacks >= 2, "SDL audio lifecycle failed");
        total_callbacks += audio.callbacks; total_frames += audio.frames;
    }
    SDL_DestroyWindow(window); SDL_Quit();
    std::printf("{\"format\":1,\"passed\":true,\"SDL_version\":\"2.32.10\","
        "\"video_driver\":\"dummy\",\"audio_driver\":\"dummy\",\"window_and_event_checks\":5,"
        "\"virtual_buttons\":16,\"virtual_axes\":6,\"virtual_hat_positions\":9,"
        "\"audio_open_close_cycles\":2,\"audio_pause_resume_cycles\":2,"
        "\"audio_callbacks\":%u,\"audio_frames\":%u,"
        "\"physical_AV_or_controller\":false,\"guest_CPU_or_game_started\":false}\n", total_callbacks, total_frames);
    return 0;
}
