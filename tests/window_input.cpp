// Synthetic SDL input -> actual host poller -> SIO2 controller response.
// No window, physical device, PS2 executable, BIOS, or game data is needed.
#define SDL_MAIN_HANDLED
#define SDL_GetKeyboardState fixture_keyboard
#define SDL_GameControllerGetAxis fixture_axis
#define SDL_GameControllerGetButton fixture_button
#define SDL_GameControllerRumble fixture_rumble
#include "window.cpp"
#undef SDL_GetKeyboardState
#undef SDL_GameControllerGetAxis
#undef SDL_GameControllerGetButton
#undef SDL_GameControllerRumble

#include "iop/sio2.hpp"
#include <array>

namespace {
Uint8 keys[SDL_NUM_SCANCODES]{};
Sint16 axes[SDL_CONTROLLER_AXIS_MAX]{};
Uint8 buttons[SDL_CONTROLLER_BUTTON_MAX]{};
unsigned checked = 0;

std::array<std::uint8_t, 9> transfer(std::uint8_t command, std::uint8_t value = 0, int port = 0) {
    using namespace ps2::iop::sio2;
    write(0x1F808268, 0xC);
    write(0x1F808200, (9u << 8) | (9u << 18) | static_cast<unsigned>(port));
    const std::uint8_t request[9]{1, command, 0, value, 0, 0, 0, 0, 0};
    for (auto byte : request) write(0x1F808260, byte);
    std::array<std::uint8_t, 9> response{};
    for (auto &byte : response) byte = static_cast<std::uint8_t>(read(0x1F808264));
    return response;
}

void expect(const char *name, std::uint16_t buttons, std::uint8_t rx, std::uint8_t ry,
            std::uint8_t lx = 128, std::uint8_t ly = 128, int port = 0) {
    poll_port(port);
    const auto got = transfer(0x42, 0, port);
    const std::array<std::uint8_t, 9> want{255, 0x73, 0x5A,
        static_cast<std::uint8_t>(buttons), static_cast<std::uint8_t>(buttons >> 8), rx, ry, lx, ly};
    if (got != want) {
        std::fprintf(stderr, "[window-input] FAIL: %s\n got:", name);
        for (auto byte : got) std::fprintf(stderr, " %02X", byte);
        std::fputs("\nwant:", stderr);
        for (auto byte : want) std::fprintf(stderr, " %02X", byte);
        std::fputc('\n', stderr);
        std::exit(1);
    }
    ++checked;
}

void press(std::initializer_list<SDL_Scancode> values) {
    std::memset(keys, 0, sizeof keys);
    for (auto key : values) keys[key] = 1;
}
}

extern "C" const Uint8 * SDLCALL fixture_keyboard(int *count) {
    if (count) *count = SDL_NUM_SCANCODES;
    return keys;
}
extern "C" Sint16 SDLCALL fixture_axis(SDL_GameController *, SDL_GameControllerAxis axis) { return axes[axis]; }
extern "C" Uint8 SDLCALL fixture_button(SDL_GameController *, SDL_GameControllerButton button) { return buttons[button]; }
extern "C" int SDLCALL fixture_rumble(SDL_GameController *, Uint16, Uint16, Uint32) { return 0; }

int main() {
    ps2::iop::sio2::reset();
    transfer(0x43, 1); transfer(0x44, 1); transfer(0x43, 0);
    expect("neutral", 0xFFFF, 128, 128);
    press({SDL_SCANCODE_J}); expect("right stick left", 0xFFFF, 0, 128);
    press({SDL_SCANCODE_L}); expect("right stick right", 0xFFFF, 255, 128);
    press({SDL_SCANCODE_I}); expect("right stick up", 0xFFFF, 128, 0);
    press({SDL_SCANCODE_K}); expect("right stick down", 0xFFFF, 128, 255);
    press({SDL_SCANCODE_I, SDL_SCANCODE_J}); expect("diagonal", 0xFFFF, 0, 0);
    press({}); expect("release returns to center", 0xFFFF, 128, 128);
    press({SDL_SCANCODE_I, SDL_SCANCODE_J, SDL_SCANCODE_K, SDL_SCANCODE_L});
    expect("opposite keys cancel", 0xFFFF, 128, 128);
    press({SDL_SCANCODE_U, SDL_SCANCODE_O}); expect("L3 and R3", 0xFFF9, 128, 128);
    press({SDL_SCANCODE_A}); expect("Square unchanged", 0x7FFF, 128, 128);
    press({SDL_SCANCODE_LEFT, SDL_SCANCODE_UP}); expect("left stick and D-pad unchanged", 0xFF6F, 128, 128, 0, 0);
    // Stand in for a gamepad at the SDL boundary; all protocol bytes below
    // still come from the real host polling and SIO2 implementation.
    g_pads[0] = reinterpret_cast<SDL_GameController *>(1);
    axes[SDL_CONTROLLER_AXIS_LEFTX] = -32768;
    axes[SDL_CONTROLLER_AXIS_LEFTY] = 32767;
    axes[SDL_CONTROLLER_AXIS_RIGHTX] = 16384;
    axes[SDL_CONTROLLER_AXIS_RIGHTY] = -16384;
    press({}); expect("gamepad axes", 0xFFFF, 192, 64, 0, 255);
    press({SDL_SCANCODE_L}); expect("gamepad owns right X", 0xFFFF, 192, 64, 0, 255);
    press({}); expect("gamepad unchanged after key release", 0xFFFF, 192, 64, 0, 255);
    press({SDL_SCANCODE_I}); expect("gamepad owns right Y", 0xFFFF, 192, 64, 0, 255);
    buttons[SDL_CONTROLLER_BUTTON_A] = 1;
    press({SDL_SCANCODE_A, SDL_SCANCODE_U, SDL_SCANCODE_RIGHT});
    expect("controller Cross wins over keyboard buttons and axes", 0xBFFF, 192, 64, 0, 255);
    buttons[SDL_CONTROLLER_BUTTON_A] = 0;
    press({});
    buttons[SDL_CONTROLLER_BUTTON_GUIDE] = 1;
    expect("Guide preserves the PS2 controller state", 0xFFFF, 192, 64, 0, 255);
    buttons[SDL_CONTROLLER_BUTTON_GUIDE] = 0;
    buttons[SDL_CONTROLLER_BUTTON_START] = 1;
    expect("Options maps to PS2 Start", 0xFFF7, 192, 64, 0, 255);
    buttons[SDL_CONTROLLER_BUTTON_START] = 0;
    g_pads[1] = reinterpret_cast<SDL_GameController *>(2);
    poll_port(1);
    transfer(0x43, 1, 1); transfer(0x44, 1, 1); transfer(0x43, 0, 1);
    press({SDL_SCANCODE_A, SDL_SCANCODE_U, SDL_SCANCODE_I});
    expect("keyboard does not affect player 2", 0xFFFF, 192, 64, 0, 255, 1);
    g_pads[0] = nullptr;
    press({SDL_SCANCODE_Z, SDL_SCANCODE_L});
    expect("disconnect restores keyboard Cross and right stick", 0xBFFF, 255, 128);
    std::printf("[window-input] %u cases passed: keyboard/gamepad -> SIO2 bytes\n", checked);
}
