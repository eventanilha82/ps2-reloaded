// Original parsed-input scenarios -> runtime input stage -> SIO2 response.
// The staged source is included to advance frame boundaries without a game.
#include "system.cpp"
#include <array>

namespace {
unsigned cases = 0, mismatches = 0;

std::array<std::uint8_t, 9> transfer(std::uint8_t command, std::uint8_t value = 0, int port = 0) {
    namespace sio = ps2::iop::sio2;
    sio::write(0x1F808268, 0xC);
    sio::write(0x1F808200, (9u << 8) | (9u << 18) | static_cast<unsigned>(port));
    const std::uint8_t request[9]{1, command, 0, value, 0, 0, 0, 0, 0};
    for (auto byte : request) sio::write(0x1F808260, byte);
    std::array<std::uint8_t, 9> response{};
    for (auto& byte : response) byte = static_cast<std::uint8_t>(sio::read(0x1F808264));
    return response;
}

void configure(std::initializer_list<const char*> buttons, std::initializer_list<const char*> axes) {
    ps2::g_options.presses.clear();
    ps2::g_options.axis_presses.clear();
    for (const char* text : buttons) {
        ps2::Press press{};
        if (!ps2::parse_press(text, press)) std::exit(2);
        ps2::g_options.presses.push_back(press);
    }
    for (const char* text : axes) {
        ps2::AxisPress press{};
        if (!ps2::parse_axis(text, press)) std::exit(2);
        ps2::g_options.axis_presses.push_back(press);
    }
}

void expect(const char* name, unsigned frame, std::uint16_t pressed,
            std::uint8_t rx, std::uint8_t ry, std::uint8_t lx, std::uint8_t ly, int port = 0) {
    ps2::g_frames = frame;
    ps2::apply_presses();
    const auto got = transfer(0x42, 0, port);
    const auto released = static_cast<std::uint16_t>(~pressed);
    const std::array<std::uint8_t, 9> want{255, 0x73, 0x5A,
        static_cast<std::uint8_t>(released), static_cast<std::uint8_t>(released >> 8), rx, ry, lx, ly};
    ++cases;
    if (got == want) return;
    ++mismatches;
    std::fprintf(stderr, "[script-input] FAIL: %s frame=%u\n got:", name, frame);
    for (auto byte : got) std::fprintf(stderr, " %02X", byte);
    std::fputs("\nwant:", stderr);
    for (auto byte : want) std::fprintf(stderr, " %02X", byte);
    std::fputc('\n', stderr);
}
}

int main() {
    namespace sio = ps2::iop::sio2;
    sio::reset();
    for (int port = 0; port < 2; ++port) {
        sio::set_connected(port, true);
        transfer(0x43, 1, port); transfer(0x44, 1, port); transfer(0x43, 0, port);
    }
    configure({"10:square+lleft:40"}, {"20:rx:0:6"});
    expect("before both holds", 9, 0, 128, 128, 128, 128);
    expect("left move before right hold", 10, 0x8000, 128, 128, 0, 128);
    expect("left move plus right hold", 21, 0x8000, 0, 128, 0, 128);
    expect("right release keeps left move", 26, 0x8000, 128, 128, 0, 128);
    expect("left hold continues after right script", 27, 0x8000, 128, 128, 0, 128);
    expect("last button boundary releases", 50, 0, 128, 128, 128, 128);
    sio::set_buttons(0, 0x4000); sio::set_axis(0, 2, 33); sio::set_axis(0, 1, 200);
    expect("live pad after both scripts", 51, 0x4000, 128, 200, 33, 128);

    configure({"10:circle+lleft+ldown:40"}, {"20:ry:255:6"});
    expect("diagonal plus right Y", 21, 0x2000, 128, 255, 0, 255);
    configure({"10:lleft:40"}, {"20:lx:222:6"});
    expect("explicit left axis wins while held", 21, 0, 128, 128, 222, 128);
    expect("expired explicit left axis restores move", 26, 0, 128, 128, 0, 128);

    configure({"1:circle+ldown:10"}, {"5:rx:9:2", "5:ry:10:2", "5:lx:11:2", "5:ly:12:2"});
    expect("all explicit axes and button", 5, 0x2000, 9, 10, 11, 12);
    expect("explicit release restores digital move", 7, 0x2000, 128, 128, 128, 255);
    configure({"10:lright:30"}, {"20:rx:0:10", "25:rx:255:2"});
    expect("last overlapping explicit event wins", 26, 0, 255, 128, 255, 128);
    expect("earlier hold resumes after overlap", 27, 0, 0, 128, 255, 128);
    expect("axis end releases", 30, 0, 128, 128, 255, 128);

    configure({}, {"10:rx:0:2"});
    expect("axis-only hold", 10, 0, 0, 128, 128, 128);
    expect("axis-only end releases", 12, 0, 128, 128, 128, 128);
    sio::set_axis(0, 0, 77); sio::set_axis(0, 3, 22);
    expect("axis-only script yields to live pad", 13, 0, 77, 128, 128, 22);
    configure({}, {});
    expect("empty scripts preserve live pad", 14, 0, 77, 128, 128, 22);

    sio::set_buttons(1, 0x0800); sio::set_axis(1, 0, 99); sio::set_axis(1, 2, 27);
    configure({"10:square+lleft:10"}, {"10:rx:0:10"});
    expect("scripts do not affect port two", 15, 0x0800, 99, 128, 27, 128, 1);
    std::printf("[script-input] %u cases, %u mismatches: parsed buttons/axes -> SIO2 bytes\n", cases, mismatches);
    return mismatches ? 1 : 0;
}
