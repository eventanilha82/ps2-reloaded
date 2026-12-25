// Own VIF contract controls over the real decoder/serializer.
// No physical-console, real-thread scheduling or game-state equivalence claim.
#include "vif.hpp"
#include "hw.hpp"
#include "gs/queue.hpp"
#include "ps2/memory.hpp"
#include "ps2/state.hpp"
#include "ps2/vu_ops.hpp"
#include "vu_micro.hpp"
#include <array>
#include <cstdio>
#include <stdexcept>
#include <vector>

namespace {
using Words = std::vector<std::uint32_t>;
unsigned checks = 0, failures = 0;
void check(bool good, const char *message) {
    ++checks;
    if (!good) { ++failures; std::fprintf(stderr, "FAIL: %s\n", message); }
}
std::uint32_t base(int unit) { return 0x11004000u + unit * 0x8000u; }
void clear(int unit) {
    ps2::vif::write(unit, 0x10, 1);
    for (unsigned j = 0; j < 16; ++j) ps2::slow_st32(base(unit) + j * 4, 0);
}
void send(int unit, const Words &packet) {
    if (packet.empty() || packet.size() % 4) throw std::runtime_error("unaligned own packet");
    ps2::vif::transfer(unit, reinterpret_cast<const std::uint8_t *>(packet.data()), packet.size() / 4);
}
std::array<std::uint32_t, 16> memory(int unit) {
    std::array<std::uint32_t, 16> out{};
    for (unsigned j = 0; j < out.size(); ++j) out[j] = ps2::slow_ld32(base(unit) + j * 4);
    return out;
}
std::array<std::uint32_t, 4> row(int unit) {
    std::array<std::uint32_t, 4> out{};
    for (unsigned j = 0; j < out.size(); ++j) out[j] = ps2::vif::read(unit, 0x100 + j * 16);
    return out;
}
Words setup(unsigned mode, bool masked, bool packed) {
    return {0, 0, 0x01000404, 0x30000000, 0x1000, 0x1000, 0x1000, 0x1000,
            0x20000000, masked ? 0x40100401u : 0u, 0x05000000u | mode,
            (packed ? 0x6F040000u : 0x6C040000u) | (masked ? 0x10000000u : 0u)};
}
Words values() {
    Words out;
    for (unsigned j = 0; j < 16; ++j) out.push_back(j);
    return out;
}
void packed_modes() {
    // V4_5 ignores MODE. Mode 0's first vector is additionally grounded in
    // the published FFFF -> F8/F8/F8/80 observation; other values are a
    // mode-invariance contract, not additional hardware observations.
    for (int unit = 0; unit < 2; ++unit) for (bool masked : {false, true}) {
        std::array<std::uint32_t, 16> original{};
        for (unsigned mode = 0; mode < 4; ++mode) {
            clear(unit);
            Words packet = setup(mode, masked, true);
            packet.insert(packet.end(), {0x0000FFFF, 0xABCD1234, 0, 0});
            send(unit, packet);
            const auto observed = memory(unit);
            if (mode == 0) {
                original = observed;
                if (!masked) check(std::array{observed[0], observed[1], observed[2], observed[3]} ==
                                   std::array<std::uint32_t, 4>{248, 248, 248, 128}, "packed published first vector");
            } else check(observed == original, "packed V4_5 must ignore MODE");
            check(row(unit) == std::array<std::uint32_t, 4>{4096, 4096, 4096, 4096}, "packed MODE must not update ROW");
            check(ps2::vif::read(unit, 0x50) == mode, "packed effective mode must not rewrite MODE register");
        }
    }
}
std::vector<std::uint8_t> snapshot() {
    ps2::state::Writer writer;
    writer.set_version(7);
    ps2::vif::state(writer);
    return writer.out;
}
void restore(const std::vector<std::uint8_t> &bytes) {
    ps2::state::Reader reader(bytes.data(), bytes.size());
    reader.set_version(7);
    ps2::vif::state(reader);
}
void pointer_state() {
    ps2::vu::set_tops(0, 0, 0x3A5);
    ps2::vu::set_tops(1, 0x440, 0x2FE);
    ps2::state::Writer legacy;
    legacy.set_version(7);
    ps2::vu::state(legacy);

    ps2::vu::set_tops(0, 0, 0);
    ps2::vu::set_tops(1, 0, 0);
    ps2::state::Reader reader(legacy.out.data(), legacy.out.size());
    reader.set_version(7);
    ps2::vu::state(reader);
    check(ps2::vu::top(1) == 0x40, "loaded VU1 TOP must read ten bits");
    check(ps2::vu::itop(0) == 0xA5, "loaded VU0 XITOP must read eight bits");
    check(ps2::vu::itop(1) == 0x2FE, "loaded VU1 XITOP must read ten bits");

    ps2::state::Writer restored;
    restored.set_version(7);
    ps2::vu::state(restored);
    check(restored.out == legacy.out, "reading loaded VU pointers preserves serialized fields");
}
void pending_state() {
    for (int unit = 0; unit < 2; ++unit) for (bool masked : {false, true})
    for (unsigned prefix = 0; prefix < 4; ++prefix) {
        clear(unit);
        send(unit, setup(3, masked, false));
        const auto data = values();
        if (prefix) send(unit, Words(data.begin(), data.begin() + prefix * 4));
        const Words remaining(data.begin() + prefix * 4, data.end());
        check((ps2::vif::read(unit, 0) & 3) == 1, "pending UNPACK must expose waiting state");
        // Four through one remaining: independently observed original-core NUM values.
        check(ps2::vif::read(unit, 0x60) == 4 - prefix, "partial NUM must survive snapshot");
        const auto before = snapshot();
        send(unit, remaining);
        const auto expected = memory(unit);
        const auto after = snapshot();
        clear(unit);
        restore(before);
        check(snapshot() == before, "VIF pending snapshot roundtrip");
        send(unit, remaining);
        check(memory(unit) == expected, "VIF restored pending payload must match continuous output");
        check(snapshot() == after, "VIF complete serialized state after resume");
        check((ps2::vif::read(unit, 0) & 3) == 0 && ps2::vif::read(unit, 0x60) == 0,
              "completed UNPACK must clear waiting and NUM");
    }
}
void drain_role_queue() {
    // Thin deterministic boundary driver using the same two event types as
    // run_vu_thread. Decoder and queue are production code; no thread is
    // spawned, and this control makes no claim about concurrent scheduling.
    auto &queue = ps2::gs::queue::vu();
    ps2::gs::queue::role() = ps2::gs::queue::Role::Vu;
    ps2::gs::queue::Header header{};
    const std::uint8_t *payload = nullptr;
    unsigned events = 0;
    while (queue.peek(header, payload)) {
        if (++events > 64) throw std::runtime_error("unexpected role queue length");
        if (header.type == ps2::gs::queue::kVif1) {
            if (header.bytes != header.arg0 * sizeof(std::uint32_t))
                throw std::runtime_error("VIF queue byte count disagrees with word count");
            ps2::vif::transfer_words(1, payload, header.arg0);
        } else if (header.type == ps2::gs::queue::kVif1Write)
            ps2::vif::write(1, header.arg0, header.arg1);
        else throw std::runtime_error("unexpected role event");
        queue.pop(header);
    }
    ps2::gs::queue::role() = ps2::gs::queue::Role::Emulation;
}
void shadow_row() {
    ps2::gs::queue::vu().start(65536);
    for (bool masked : {false, true}) {
        clear(1);
        send(1, setup(3, masked, false));
        send(1, values());
        const std::array<std::uint32_t, 4> expected_row{12, 13, 14, masked ? 11u : 15u};
        check(row(1) == expected_row, "EE shadow MODE3 must update ROW before consumer drain");
        drain_role_queue();
        check(memory(1) == (masked ? std::array<std::uint32_t, 16>{4096,1,2,3,4,1,6,7,8,9,6,11,12,13,14,11}
                                  : std::array<std::uint32_t, 16>{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15}),
              "role consumer output must retain published MODE3 values");
        ps2::gs::queue::role() = ps2::gs::queue::Role::Vu;
        check(row(1) == expected_row, "consumer MODE3 ROW");
        ps2::gs::queue::role() = ps2::gs::queue::Role::Emulation;
        check(row(1) == expected_row, "EE shadow remains consistent after drain");
    }
    // The packed mode exception must also hold in the shadow path.
    for (unsigned mode : {1u, 2u, 3u}) {
        clear(1);
        Words packet = setup(mode, false, true);
        packet.insert(packet.end(), {0x0000FFFF, 0xABCD1234, 0, 0});
        send(1, packet);
        check(row(1) == std::array<std::uint32_t, 4>{4096,4096,4096,4096}, "packed shadow ROW");
        drain_role_queue();
        ps2::gs::queue::role() = ps2::gs::queue::Role::Vu;
        check(row(1) == std::array<std::uint32_t, 4>{4096,4096,4096,4096}, "packed consumer ROW");
        ps2::gs::queue::role() = ps2::gs::queue::Role::Emulation;
    }
}
void shadow_tag() {
    clear(1);
    send(1, {0x01000101, 0, 0, 0x6C010000});
    const std::array tag_words{0x00112233u, 0x00445566u};
    ps2::vif::transfer_words(1, reinterpret_cast<const std::uint8_t *>(tag_words.data()), tag_words.size());
    check((ps2::vif::read(1, 0) & 3) == 1 && ps2::vif::read(1, 0x60) == 1,
          "EE shadow must wait for the remaining UNPACK words");
    drain_role_queue();
    ps2::gs::queue::role() = ps2::gs::queue::Role::Vu;
    check((ps2::vif::read(1, 0) & 3) == 1 && ps2::vif::read(1, 0x60) == 1,
          "VU consumer must see the same partial tag payload");
    ps2::gs::queue::role() = ps2::gs::queue::Role::Emulation;

    const auto before = snapshot();
    const Words suffix{0x00778899, 0x00AABBCC, 0x07005678, 0};
    send(1, suffix);
    drain_role_queue();
    const auto observed = memory(1);
    const auto after = snapshot();
    check(std::array{observed[0], observed[1], observed[2], observed[3]} ==
          std::array{tag_words[0], tag_words[1], suffix[0], suffix[1]}, "UNPACK must consume two tag words");
    ps2::gs::queue::role() = ps2::gs::queue::Role::Vu;
    check(ps2::vif::read(1, 0x30) == 0x5678 && ps2::vif::read(1, 0x60) == 0,
          "VU consumer must reach the command after UNPACK");
    ps2::gs::queue::role() = ps2::gs::queue::Role::Emulation;

    clear(1);
    drain_role_queue();
    restore(before);
    check(snapshot() == before, "partial tag payload must survive a snapshot");
    send(1, suffix);
    drain_role_queue();
    check(snapshot() == after && memory(1) == observed, "restored tag payload must reproduce VIF and VU output");
}
void irq_state(bool shadow) {
    for (int unit = shadow ? 1 : 0; unit < 2; ++unit)
    for (bool masked : {false, true}) for (unsigned kind = 0; kind < 3; ++kind) {
        auto drain = [&] { if (shadow) drain_role_queue(); };
        clear(unit);
        ps2::hw::write32(0x1000F000u, 1u << (4 + unit));
        if (masked) ps2::vif::write(unit, 0x20, 1);
        Words packet{0x20000000, 0xAAAAAAAA};
        if (kind == 0) packet.push_back(0x80000000);
        else if (kind == 1) packet.push_back(0x8700BEEF);
        else packet.insert(packet.end(), {0xA0000000, 0xFFFFFFFF});
        packet.insert(packet.end(), {0x20000000, 0xBBBBBBBB, 0, 0, 0x20000000, 0xCCCCCCCC});
        packet.resize(12);
        send(unit, packet);
        drain();
        // Unmasked values are the six published hardware observations.
        // ERR.MII and restoration are separate documented/own contracts.
        const std::uint32_t mask = masked || kind == 1 ? 0xCCCCCCCCu
                                  : kind == 0 ? 0xAAAAAAAAu : 0xFFFFFFFFu;
        const std::uint32_t stat = masked ? (kind == 1 ? 0x40u : 0u)
                                  : kind == 1 ? 0x840u : 0xC02u;
        check(ps2::vif::read(unit, 0x70) == mask, "IRQ command MASK outcome");
        check(ps2::vif::read(unit, 0) == stat, "IRQ command STAT outcome");
        check(ps2::vif::stalled(unit) == (!masked && kind != 1), "MARK interrupt must not stall");
        check(bool(ps2::hw::read32(0x1000F000u) & (1u << (4 + unit))) == !masked,
              "ERR.MII gates the owner INTC request");
        if (shadow) {
            ps2::gs::queue::role() = ps2::gs::queue::Role::Vu;
            check(ps2::vif::read(1, 0) == stat && ps2::vif::read(1, 0x70) == mask,
                  "IRQ consumer and EE shadow agree");
            ps2::gs::queue::role() = ps2::gs::queue::Role::Emulation;
        }
        const auto before = snapshot();
        ps2::vif::write(unit, 0x10, 8);
        drain();
        check(ps2::vif::read(unit, 0x70) == 0xCCCCCCCCu, "STC drains the blocked remainder");
        check(ps2::vif::read(unit, 0) == (kind == 1 ? 0x40u : 0u), "STC clears IRQ but preserves MRK");
        check(bool(ps2::hw::read32(0x1000F000u) & (1u << (4 + unit))) == !masked,
              "STC does not acknowledge the INTC latch");
        const auto after = snapshot();
        clear(unit);
        drain();
        restore(before);
        check(snapshot() == before, "IRQ pending VIF state roundtrip");
        ps2::vif::write(unit, 0x10, 8);
        drain();
        check(snapshot() == after, "restored IRQ drains to the same complete VIF state");
        send(unit, {0x07001234, 0, 0, 0});
        drain();
        check(ps2::vif::read(unit, 0x30) == 0x1234 && (ps2::vif::read(unit, 0) & 0x40u),
              "MARK sets its register and detect flag without I");
        const auto retained = ps2::vif::read(unit, 0) & ~0x40u;
        ps2::vif::write(unit, 0x30, 0x5678);
        drain();
        check(ps2::vif::read(unit, 0x30) == 0x5678 && ps2::vif::read(unit, 0) == retained,
              "EE MARK write clears only MRK");
    }
}

void software_stop_state(bool shadow) {
    constexpr std::uint32_t vss = 0x100u;
    const Words prefix{0, 0, 0x30000000, 0x11111111};
    const Words suffix{0x22222222, 0x33333333, 0x44444444, 0x07005678};
    const std::array<std::uint32_t, 4> expected_row{0x11111111, 0x22222222, 0x33333333, 0x44444444};
    for (int unit = shadow ? 1 : 0; unit < 2; ++unit) {
        auto drain = [&] { if (shadow) drain_role_queue(); };
        auto vss_set = [&] { return (ps2::vif::read(unit, 0) & vss) != 0; };
        auto mark = [&] { return ps2::vif::read(unit, 0x30); };
        clear(unit);
        send(unit, prefix);
        ps2::vif::write(unit, 0x10, 4);
        drain();
        check(!vss_set() && !ps2::vif::stalled(unit), "partial STROW keeps a software stop pending");
        if (shadow) {
            ps2::gs::queue::role() = ps2::gs::queue::Role::Vu;
            check(!vss_set() && !ps2::vif::stalled(1), "VU consumer keeps the same stop pending");
            ps2::gs::queue::role() = ps2::gs::queue::Role::Emulation;
        }
        const auto pending = snapshot();

        send(unit, suffix);
        drain();
        check(vss_set() && ps2::vif::stalled(unit), "STROW completion takes the software stop");
        check(row(unit) == expected_row && mark() == 0, "software stop finishes STROW and holds the next MARK");
        if (shadow) {
            ps2::gs::queue::role() = ps2::gs::queue::Role::Vu;
            check(vss_set() && ps2::vif::stalled(1) && row(1) == expected_row && mark() == 0,
                  "VU consumer stops on the same command boundary");
            ps2::gs::queue::role() = ps2::gs::queue::Role::Emulation;
        }
        const auto stopped = snapshot();

        ps2::vif::write(unit, 0x10, 8);
        drain();
        check(!vss_set() && !ps2::vif::stalled(unit) && mark() == 0x5678, "STC releases the buffered MARK");
        const auto resumed = snapshot();

        clear(unit);
        drain();
        restore(pending);
        check(snapshot() == pending, "pending software stop roundtrips");
        send(unit, suffix);
        drain();
        check(snapshot() == stopped, "restored stop takes effect on the same command boundary");
        clear(unit);
        drain();
        restore(stopped);
        check(snapshot() == stopped, "effective software stop roundtrips");
        ps2::vif::write(unit, 0x10, 8);
        drain();
        check(snapshot() == resumed, "restored effective stop releases the same buffered words");

        send(unit, prefix);
        ps2::vif::write(unit, 0x10, 4);
        ps2::vif::write(unit, 0x10, 1);
        send(unit, {0x0700BEEF, 0, 0, 0});
        drain();
        check(!vss_set() && !ps2::vif::stalled(unit) && row(unit) == expected_row && mark() == 0xBEEF,
              "reset drops the pending stop and incomplete STROW while preserving ROW");
    }
}

void command_error_state(bool shadow) {
    constexpr std::uint32_t er1 = 0x2000u;
    const Words packet{0x01000101, 0x73010000, 0x07005678, 0};
    for (int unit = shadow ? 1 : 0; unit < 2; ++unit) {
        auto drain = [&] { if (shadow) drain_role_queue(); };
        auto er1_set = [&] { return (ps2::vif::read(unit, 0) & er1) != 0; };
        auto mark = [&] { return ps2::vif::read(unit, 0x30); };

        clear(unit);
        ps2::vif::write(unit, 0x20, 2);
        send(unit, packet);
        drain();
        check(er1_set() && ps2::vif::stalled(unit) && mark() == 0, "ER1 holds the following MARK");
        if (shadow) {
            ps2::gs::queue::role() = ps2::gs::queue::Role::Vu;
            check(er1_set() && ps2::vif::stalled(1) && mark() == 0, "VU consumer stalls on the same opcode");
            ps2::gs::queue::role() = ps2::gs::queue::Role::Emulation;
        }
        const auto stopped = snapshot();
        ps2::vif::write(unit, 0x10, 8);
        drain();
        check(!er1_set() && !ps2::vif::stalled(unit) && mark() == 0x5678, "STC clears ER1 and releases MARK");
        const auto resumed = snapshot();

        clear(unit);
        drain();
        restore(stopped);
        check(snapshot() == stopped, "ER1 and the buffered command roundtrip");
        ps2::vif::write(unit, 0x10, 8);
        drain();
        check(snapshot() == resumed, "restored ER1 resumes to the same VIF state");

        clear(unit);
        ps2::vif::write(unit, 0x20, 6);
        send(unit, packet);
        drain();
        check(!er1_set() && !ps2::vif::stalled(unit) && mark() == 0x5678 &&
              memory(unit) == std::array<std::uint32_t, 16>{}, "ME1 ignores the reserved format without writes");

        const auto irq = 1u << (4 + unit);
        for (unsigned mii : {0u, 1u}) {
            clear(unit);
            ps2::hw::write32(0x1000F000u, irq);
            ps2::vif::write(unit, 0x20, 2u | mii);
            send(unit, {0x88000000, 0x07005678, 0, 0});
            drain();
            const auto expected = er1 | (mii ? 0u : 0xC00u);
            check((ps2::vif::read(unit, 0) & 0x2C00u) == expected && mark() == 0,
                  "reserved command retains existing I-bit and error-stall handling");
            check(bool(ps2::hw::read32(0x1000F000u) & irq) == (mii == 0),
                  "MII still controls delivery of the I-bit interrupt");
        }
        ps2::hw::write32(0x1000F000u, irq);
    }
}
}
int main() {
    try {
        ps2::vif::reset();
        ps2::vif::reset_vu_side();
        packed_modes();
        pending_state();
        irq_state(false);
        software_stop_state(false);
        command_error_state(false);
        shadow_row();
        shadow_tag();
        irq_state(true);
        software_stop_state(true);
        command_error_state(true);
        pointer_state();
        std::fprintf(stderr, "[vif-state] checks=%u failures=%u; contract and role controls, no real threads\n", checks, failures);
        return failures ? 1 : 0;
    } catch (const std::exception &error) {
        std::fprintf(stderr, "[vif-state] exception: %s\n", error.what());
        return 2;
    }
}
