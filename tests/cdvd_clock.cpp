// Original synthetic fixture: execute both real CDVD clock callbacks.
#include "iop/kernel.hpp"
#include "iop/sif.hpp"
#include "ps2/memory.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <ctime>
#include <map>
#include <string>
#include <utility>

namespace {
std::time_t frozen_time;
std::map<std::pair<std::string, std::uint32_t>, ps2::iop::HleFunction> exports;
std::map<std::uint32_t, ps2::sif::HleServer> servers;
}

// Test-only wall-clock boundary. No product clock override is installed.
extern "C" std::time_t time(std::time_t *out) noexcept(noexcept(std::time(nullptr))) {
    if (out) *out = frozen_time;
    return frozen_time;
}

namespace ps2::iop {
std::uint32_t clock_test_register_hle(const std::string &library, std::uint32_t index, HleFunction body) {
    exports[{library, index}] = std::move(body);
    return 0;
}
}
namespace ps2::sif {
void clock_test_register_server(std::uint32_t id, HleServer body) {
    servers[id] = std::move(body);
}
}

int main() {
    ps2::iop::kernel::install_cdvd();
    ps2::iop::kernel::install_cdvdfsv();
    struct Case { const char *utc; std::time_t epoch; std::array<std::uint8_t, 8> bcd; };
    // Explicit UTC inputs and full GMT+9 calendar expectations, including leap/year carries.
    const Case cases[] = {
        {"2024-02-28T14:59:59Z", 1709132399, {0x00, 0x59, 0x59, 0x23, 0x00, 0x28, 0x02, 0x24}},
        {"2024-02-28T15:00:00Z", 1709132400, {0x00, 0x00, 0x00, 0x00, 0x00, 0x29, 0x02, 0x24}},
        {"2024-02-29T15:00:00Z", 1709218800, {0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x03, 0x24}},
        {"2025-02-28T15:00:00Z", 1740754800, {0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x03, 0x25}},
        {"2026-04-30T15:00:00Z", 1777561200, {0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x05, 0x26}},
        {"2026-12-31T15:00:00Z", 1798729200, {0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x27}},
        {"2026-11-13T23:51:12Z", 1794613872, {0x00, 0x12, 0x51, 0x08, 0x00, 0x14, 0x11, 0x26}},
        {"2026-11-14T00:00:00Z", 1794614400, {0x00, 0x00, 0x00, 0x09, 0x00, 0x14, 0x11, 0x26}},
    };
    constexpr unsigned checks = sizeof(cases) / sizeof(cases[0]) * 2;
    unsigned failures = 0;
    constexpr std::uint32_t address = 0x1000;
    for (const auto &test : cases) {
        frozen_time = test.epoch;
        for (bool rpc : {false, true}) {
            auto *area = rpc ? ps2::g_ram + address : ps2::iop::g_ram + address;
            std::fill(area - 1, area + 16, 0xA5);
            ps2::iop::Cpu cpu{};
            cpu.r[4] = address;
            bool success;
            if (rpc) success = servers.at(0x80000593u)(1, 0, 0, address, 16) && ps2::load<std::uint32_t>(area) == 1;
            else { exports.at({"cdvdman", 24})(cpu); success = cpu.r[2] == 1; }
            auto *clock = area + (rpc ? 4 : 0);
            const bool same = std::equal(test.bcd.begin(), test.bcd.end(), clock);
            const bool guards = area[-1] == 0xA5 && std::all_of(clock + 8, area + 16, [](auto v) { return v == 0xA5; });
            if (!success || !same || !guards) {
                ++failures;
                std::printf("[clock] FAIL %s %s expected", test.utc, rpc ? "CDVDFSV RPC" : "cdvdman");
                for (auto v : test.bcd) std::printf(" %02X", v);
                std::printf(" got");
                for (unsigned i = 0; i < 8; ++i) std::printf(" %02X", clock[i]);
                std::printf(" status=%d guards=%d\n", success, guards);
            }
        }
    }
    if (failures) { std::printf("[clock] %u/%u cases failed\n", failures, checks); return 1; }
    std::printf("[clock] %u cases passed: cdvdman/CDVDFSV, BCD, status, canaries, leap/month/year carries\n", checks);
}
