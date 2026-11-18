// SPDX-License-Identifier: GPL-3.0-or-later
// Include the actual hardware body only to seed own pending-flag states.
// No fixture seed hook enters the game runtime.
#include "../HwWrapper.cpp"
#include "IrqInputs.hpp"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <vector>

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    std::vector<std::uint32_t> inputs, readback, delivery;
    std::vector<std::uint32_t> completion_inputs, completion_flags, completion_delivery;
    std::vector<std::uint32_t> late_flags, late_delivery;
    ps2_reloaded::iop_fixture::own_irq_inputs(
        [&](unsigned index, unsigned bank, unsigned seed, unsigned value) {
            ps2::iop::hw::g_dicr = bank ? 0 : seed;
            ps2::iop::hw::g_dicr2 = bank ? seed : 0;
            ps2::iop::hw::g_istat = 0;
            const auto address = bank ? 0x1f801574 : 0x1f8010f4;
            ps2::iop::hw::write(address, value, 4);
            inputs.insert(inputs.end(), {index, bank, seed, value});
            readback.push_back(ps2::iop::hw::read(address, 4));
            delivery.push_back(ps2::iop::hw::g_istat);
        });
    unsigned completions = 0;
    ps2_reloaded::iop_fixture::own_irq_inputs(
        [&](unsigned index, unsigned bank, unsigned seed, unsigned value) {
            for (unsigned channel = bank ? 7 : 0; channel < (bank ? 13u : 7u); ++channel) {
                ps2::iop::hw::g_dicr = bank ? 0 : seed;
                ps2::iop::hw::g_dicr2 = bank ? seed : 0;
                ps2::iop::hw::g_istat = 0;
                const auto address = bank ? 0x1f801574 : 0x1f8010f4;
                ps2::iop::hw::write(address, value, 4);
                ps2::iop::hw::write(0x1f801070, ~8u, 4);
                ps2::iop::hw::g_dma[channel].chcr = 0x01000000u;
                ps2::iop::hw::dma_done(channel);
                if (ps2::iop::hw::g_dma[channel].chcr & 0x01000000u) std::exit(7);
                completion_inputs.insert(completion_inputs.end(), {index, bank, channel, seed, value});
                completion_flags.push_back(ps2::iop::hw::read(address, 4));
                completion_delivery.push_back(ps2::iop::hw::g_istat);
                // Acknowledge I_STAT, then enable this channel without acknowledging DICR.
                ps2::iop::hw::write(0x1f801070, ~8u, 4);
                const std::uint32_t enable = (value & 0x00ffffffu) | 0x800000u |
                                            (1u << (16 + channel - (bank ? 7 : 0)));
                ps2::iop::hw::write(address, enable, 4);
                late_flags.push_back(ps2::iop::hw::read(address, 4));
                late_delivery.push_back(ps2::iop::hw::g_istat);
                ++completions;
            }
        });
    if (readback.size() != ps2_reloaded::iop_fixture::irq_cases || completions != 5148) return 3;
    const auto store = [&](const char* name, const auto& values) {
        std::ofstream out(std::filesystem::path(argv[1]) / name, std::ios::binary);
        out.write(reinterpret_cast<const char*>(values.data()), values.size() * sizeof(values[0]));
        if (!out) std::exit(6);
    };
    store("inputs.u32", inputs);
    store("readback.u32", readback);
    store("delivery.u32", delivery);
    store("completion-inputs.u32", completion_inputs);
    store("completion-flags.u32", completion_flags);
    store("completion-delivery.u32", completion_delivery);
    store("late-flags.u32", late_flags);
    store("late-delivery.u32", late_delivery);
    std::printf("EXPLICIT_STOP: own live IOP IRQ-register capture complete cases=%zu completions=%u\n",
                readback.size(), completions);
}
