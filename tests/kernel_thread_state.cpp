// Own wire-format contract against the actual private runtime implementation.
#include "kernel.cpp"
#include <bit>
#include <cstddef>
#include <limits>

namespace {
using namespace ps2::kernel;
using Bytes = std::vector<std::uint8_t>;
unsigned checks = 0, failures = 0;
void check(bool good, const char *message) {
    ++checks;
    if (!good && ++failures <= 8) std::fprintf(stderr, "FAIL: %s\n", message);
}
std::array<std::uint32_t, 189> words() {
    std::array<std::uint32_t, 189> v{};
    for (unsigned i = 0; i < v.size(); ++i) v[i] = 0xA1325700u ^ (0x01020305u * i);
    v[13] = 2; // WaitSema in the documented wire schema, byte offset 52.
    v[15] = 0x89ABCDEFu;
    v[16] = 0x01234567u;
    // Preserve raw EE floating-point patterns, including denormals and NaNs.
    v[155] = 0x00000001u;
    v[156] = 0x7FC01234u;
    v[157] = 0xFFFFFFFFu;
    return v;
}
Bytes expected() {
    Bytes out;
    for (const auto word : words()) for (unsigned shift = 0; shift < 32; shift += 8)
        out.push_back(static_cast<std::uint8_t>(word >> shift));
    return out;
}
void fill(Thread &t, unsigned char padding) {
    std::memset(&t, padding, sizeof t);
    const auto w = words();
    t.id = std::bit_cast<int>(w[0]);
    t.status = std::bit_cast<int>(w[1]);
    t.priority = std::bit_cast<int>(w[2]);
    t.init_priority = std::bit_cast<int>(w[3]);
    t.entry = w[4]; t.stack = w[5]; t.stack_size = w[6]; t.gp = w[7];
    t.heap = w[8]; t.option = w[9]; t.attr = w[10];
    t.wakeups = std::bit_cast<int>(w[11]); t.suspends = std::bit_cast<int>(w[12]);
    t.wait = kWaitSema; t.wait_id = std::bit_cast<int>(w[14]);
    t.order = 0x0123456789ABCDEFull;
    unsigned i = 17;
    for (auto &reg : t.context.r) for (auto &word : reg.w) word = w[i++];
    for (auto &word : t.context.hi.w) word = w[i++];
    for (auto &word : t.context.lo.w) word = w[i++];
    t.context.sa = w[i++]; t.context.pc = w[i++];
    for (auto &word : t.context.f) word = w[i++];
    t.context.facc = w[i++]; t.context.fcr31 = w[i++];
    t.context.facc_overflow = 0;
    check(i == w.size(), "own schema covers every named field");
}
Bytes encode(Thread &t, unsigned version) {
    ps2::state::Writer writer;
    writer.set_version(version);
    thread_state(writer, t);
    return writer.out;
}
struct Guarded {
    std::array<std::uint64_t, 2> before{0x89ABCDEF01234567ull, 0xA55AA55A5AA55AA5ull};
    Thread thread;
    std::array<std::uint64_t, 2> after = before;
};
void truncations(const Bytes &payload, unsigned version) {
    Guarded target;
    fill(target.thread, 0xC3);
    const auto before = encode(target.thread, 14);
    std::array<std::uint8_t, sizeof(Thread)> raw{};
    std::memcpy(raw.data(), &target.thread, raw.size());
    for (std::size_t n = 0; n < payload.size(); ++n) {
        ps2::state::Reader reader(payload.data(), n);
        reader.set_version(version);
        bool refused = false;
        try { thread_state(reader, target.thread); }
        catch (const std::runtime_error &e) { refused = std::string(e.what()) == "state file is truncated"; }
        check(refused && std::memcmp(raw.data(), &target.thread, raw.size()) == 0,
              "every truncated payload rejects before changing the destination thread");
    }
    check(encode(target.thread, 14) == before && target.before == target.after,
          "truncation preserves fields and surrounding canaries");
}
}

int main() {
    static_assert(std::endian::native == std::endian::little);
    Thread left{}, right{};
    fill(left, 0xA5); fill(right, 0x5A);
    check(std::memcmp(&left, &right, sizeof left) != 0, "control varies actual ABI padding");
    const auto wire = expected();
    check(wire.size() == 756, "field schema is 756 bytes");
    for (unsigned version = 14; version <= 33; ++version) {
        auto wanted = wire;
        if (version >= 24) wanted.insert(wanted.end(), 4, 0);
        check(encode(left, version) == wanted && encode(right, version) == wanted,
              "all explicit-field families encode named bits without ABI padding");
        Guarded target;
        fill(target.thread, 0xCC);
        auto marked = wanted;
        marked.insert(marked.end(), {0x67, 0x45, 0x23, 0x01});
        ps2::state::Reader reader(marked.data(), marked.size());
        reader.set_version(version);
        thread_state(reader, target.thread);
        std::uint32_t marker = 0;
        reader.pod(marker);
        check(marker == 0x01234567 && encode(target.thread, version) == wanted && target.before == target.after,
              "reader consumes exactly one thread and restores every field");
        truncations(wanted, version);
        for (unsigned bad : {3u, 0xFFFFFFFFu}) {
            auto invalid = wanted;
            std::memcpy(invalid.data() + 52, &bad, sizeof bad);
            const auto before = encode(target.thread, version);
            ps2::state::Reader broken(invalid.data(), invalid.size());
            broken.set_version(version);
            bool refused = false;
            try { thread_state(broken, target.thread); }
            catch (const std::runtime_error &e) { refused = std::string(e.what()) == "invalid EE thread wait type"; }
            check(refused && encode(target.thread, version) == before, "invalid wait type rejects before commit");
        }
    }
    for (unsigned wait : {0, 1, 2}) {
        left.wait = static_cast<WaitType>(wait);
        auto wanted = wire;
        std::memcpy(wanted.data() + 52, &wait, sizeof wait);
        check(encode(left, 14) == wanted, "all valid wait states retain their wire value");
    }
    fill(left, 0xA5);
    for (unsigned version : {2, 3, 4, 5, 6, 7, 10, 11, 12, 13}) {
        const auto legacy = encode(left, version);
        check(legacy.size() == 768 && std::memcmp(legacy.data(), &left, 768) == 0,
              "legacy record remains the original ABI POD");
        Thread restored{};
        ps2::state::Reader reader(legacy.data(), legacy.size());
        reader.set_version(version);
        thread_state(reader, restored);
        check(encode(restored, 14) == wire, "legacy read migrates every named bit to the new format");
        check(restored.context.facc_overflow == 0, "legacy reader initializes absent ACC history");
        truncations(legacy, version);
    }
    // Exercise the real map callback, not only its per-thread helper.
    g_threads.clear();
    g_threads[3] = left; g_threads[17] = right;
    ps2::state::Writer writer;
    writer.set_version(24);
    ps2::kernel::state(writer);
    const auto new_size = writer.out.size();
    auto current_wire = wire;
    current_wire.insert(current_wire.end(), 4, 0);
    check(std::equal(current_wire.begin(), current_wire.end(), writer.out.begin() + 16), "first map record uses field schema");
    check(std::equal(current_wire.begin(), current_wire.end(), writer.out.begin() + 16 + 764), "second map record uses field schema");
    ps2::state::Writer old;
    old.set_version(7);
    ps2::kernel::state(old);
    check(old.out.size() == new_size + 2 * (768 - current_wire.size()), "map removes only per-thread ABI gaps");
    g_threads.clear();
    ps2::state::Reader reader(writer.out.data(), writer.out.size());
    reader.set_version(24);
    ps2::kernel::state(reader);
    check(g_threads.size() == 2 && g_threads.contains(3) && g_threads.contains(17) &&
          encode(g_threads.at(3), 24) == current_wire && encode(g_threads.at(17), 24) == current_wire,
          "whole kernel reader restores thread map keys and values");
    std::fprintf(stderr, "[kernel-thread-state] checks=%u failures=%u; payload=760 legacy=768 current=%zu\n", checks, failures, sizeof(Thread));
    std::printf("{\"checks\":%u,\"failures\":%u,\"payload_bytes\":760,\"legacy_field_bytes\":756,\"legacy_bytes\":768,\"current_object_bytes\":%zu}\n", checks, failures, sizeof(Thread));
    return failures ? 1 : 0;
}
