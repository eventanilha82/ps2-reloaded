// Own DMA-condition contracts through the real MMIO handlers and serializers.
// Published console values are tested separately by cpcond_fixture.py.
#include "hw.hpp"
#include "dmac.hpp"
#include "ps2/generated.hpp"
#include "ps2/state.hpp"
#include <array>
#include <cstdio>
#include <vector>

namespace {
constexpr std::uint32_t stat = 0x1000E010u, pcr = 0x1000E020u;
unsigned checks = 0, failures = 0;
void check(bool good, const char *message) {
    ++checks;
    if (!good && ++failures <= 8) std::fprintf(stderr, "FAIL: %s\n", message);
}
void complete(std::uint32_t bits) {
    // W1C acknowledges old status and toggles any enabled masks off.
    ps2::hw::write32(stat, ps2::hw::read32(stat));
    for (unsigned channel = 0; channel < 10; ++channel)
        if (bits & (1u << channel)) ps2::hw::dmac_raise(channel);
}
std::vector<std::uint8_t> snapshot(unsigned version) {
    ps2::state::Writer writer;
    writer.set_version(version);
    ps2::hw::state(writer);
    ps2::dmac::state(writer);
    return writer.out;
}
void restore(const std::vector<std::uint8_t> &data, unsigned version) {
    ps2::state::Reader reader(data.data(), data.size());
    reader.set_version(version);
    ps2::hw::state(reader);
    ps2::dmac::state(reader);
}
}

int main() {
    ps2::Cpu cpu{};
    cpu.pc = 0x12345678;
    cpu.fcr31 = 0x01000001;
    ps2::dmac::reset();
    std::vector<std::uint32_t> completed{0, 0x3FF, 0x155, 0x2AA};
    for (unsigned channel = 0; channel < 10; ++channel) {
        completed.push_back(1u << channel);
        completed.push_back(0x3FFu ^ (1u << channel));
    }
    constexpr std::array<std::uint32_t, 4> priorities{0, 0x03FF0000, 0x80000000, 0x83FF0000};
    for (const auto done : completed) for (const bool irq_masks : {false, true}) {
        complete(done);
        if (irq_masks) ps2::hw::write32(stat, 0x03FF0000);
        for (std::uint32_t selected = 0; selected < 1024; ++selected) {
            // The manual specifies a conjunction across selected channels.
            bool expected = true;
            for (unsigned channel = 0; channel < 10; ++channel)
                if ((selected & (1u << channel)) && !(done & (1u << channel))) expected = false;
            for (const auto priority : priorities) {
                ps2::hw::write32(pcr, selected | priority);
                check(ps2::cpcond0(cpu) == expected, "selected channel completion, independent of priority/IRQ masks");
            }
        }
        const auto before = snapshot(13);
        (void)ps2::cpcond0(cpu);
        check(snapshot(13) == before, "condition query must not acknowledge or mutate DMA state");
        check(cpu.pc == 0x12345678 && cpu.fcr31 == 0x01000001, "query must not modify CPU state");
    }
    for (unsigned version : {7, 12, 13}) for (unsigned channel = 0; channel < 10; ++channel) {
        const auto selected = 1u << channel;
        complete(selected);
        ps2::hw::write32(pcr, selected | 0x80000000u);
        check(ps2::cpcond0(cpu), "completed selected channel");
        const auto before = snapshot(version);
        ps2::hw::write32(stat, selected);
        check(!ps2::cpcond0(cpu), "W1C makes the selected channel incomplete");
        restore(before, version);
        check(ps2::cpcond0(cpu), "restored CIS/PCR must determine condition immediately");
        check(snapshot(version) == before, "condition state roundtrip is byte exact");
        ps2::hw::dmac_set_mask(channel, true);
        check(ps2::cpcond0(cpu), "interrupt mask does not gate the condition");
        ps2::hw::dmac_ack(channel);
        check(!ps2::cpcond0(cpu), "ack through owner API updates condition");
        ps2::hw::write32(pcr, 0);
        check(ps2::cpcond0(cpu), "no selected channels is true after acknowledge");
    }
    std::fprintf(stderr, "[cpcond-state] checks=%u failures=%u; own MMIO/state contracts only\n", checks, failures);
    return failures ? 1 : 0;
}
