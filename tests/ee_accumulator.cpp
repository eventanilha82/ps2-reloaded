// Own semantic ACC-history regression against the actual staged runtime.
// The included CPU/context codecs are instrumented; linked archives keep their build.
#include "system.cpp"
#include "kernel.cpp"
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

namespace {
using namespace ps2;
using namespace ps2::kernel;
using Bytes = std::vector<std::uint8_t>;
constexpr std::uint32_t max_value = 0x7FFFFFFFu, one = 0x3F800000u;
constexpr std::uint32_t negzero = 0x80000000u, seed = 0x0183C079u;
unsigned checks = 0, failures = 0;
void check(bool good, const char *message) {
    ++checks;
    if (!good && ++failures <= 12) std::fprintf(stderr, "FAIL: %s\n", message);
}
Cpu initial(bool overflow) {
    Cpu c{};
    c.fcr31 = seed;
    c.pc = 0x00100000;
    if (overflow) fpu_mula(c, max_value, max_value);
    else fpu_adda(c, max_value, negzero);
    return c;
}
std::uint32_t consume(Cpu c) {
    fpu_msub(c, 31, max_value, one);
    check(c.facc == max_value, "FPR MSUB preserves raw ACC");
    return c.f[31];
}
void distinguish(const Cpu &overflow, const Cpu &ordinary) {
    check(overflow.facc == max_value && ordinary.facc == max_value, "histories have identical raw ACC");
    check(overflow.facc_overflow == 1 && ordinary.facc_overflow == 0, "histories retain distinct overflow");
    check(consume(overflow) == max_value && consume(ordinary) == 0, "MSUB observes the distinct histories");
    check(overflow.fcr31 == 0x01838079u && ordinary.fcr31 == 0x01830079u,
          "histories retain precise O/U causes and unrelated I/D/C/sticky bits");
}
template<class T> std::array<std::uint8_t, sizeof(T)> bytes_of(const T &value) {
    std::array<std::uint8_t, sizeof(T)> bytes{};
    std::memcpy(bytes.data(), &value, bytes.size());
    return bytes;
}
template<class F> bool rejects(F &&action) {
    try { action(); } catch (const std::runtime_error &) { return true; }
    return false;
}
void primitive_contracts() {
    const Cpu a = initial(true), b = initial(false);
    distinguish(a, b);
    using FprOp = void (*)(Cpu &, unsigned, std::uint32_t, std::uint32_t);
    for (FprOp op : {fpu_add, fpu_sub, fpu_mul, fpu_madd, fpu_msub}) {
        for (bool overflow : {false, true}) {
            Cpu c = initial(overflow);
            const auto acc = c.facc, history = c.facc_overflow;
            op(c, 3, one, one);
            check(c.facc == acc && c.facc_overflow == history, "FPR arithmetic never writes ACC history");
            const bool inherited = overflow && (op == fpu_madd || op == fpu_msub);
            check(c.fcr31 == (inherited ? 0x01838079u : 0x01830079u),
                  "FPR status reflects its operation independently of the preserved ACC latch");
        }
    }
    using AccOp = void (*)(Cpu &, std::uint32_t, std::uint32_t);
    for (AccOp op : {fpu_adda, fpu_suba, fpu_mula}) {
        Cpu c = a;
        op(c, one, one);
        check(c.facc_overflow == 0, "finite ADDA/SUBA/MULA overwrite old overflow");
        check(c.fcr31 == 0x01830079u, "finite ACC writes clear O/U and preserve I/D/C/sticky");
    }
    Cpu c = b;
    fpu_adda(c, max_value, max_value);
    check(c.facc == max_value && c.facc_overflow == 1, "ADDA records new overflow");
    c = b; fpu_suba(c, max_value, 0xFFFFFFFFu);
    check(c.facc == max_value && c.facc_overflow == 1, "SUBA records new overflow");
    c = a; fpu_madda(c, one, one);
    check(c.facc == max_value && c.facc_overflow == 1, "MADDA retains inherited overflow");
    c = a; fpu_msuba(c, one, one);
    check(c.facc == max_value && c.facc_overflow == 1, "MSUBA retains inherited overflow");
    c = b; fpu_madda(c, max_value, max_value);
    check(c.facc == max_value && c.facc_overflow == 1, "MADDA records product overflow");
    c = b; fpu_msuba(c, max_value, max_value);
    check(c.facc == 0xFFFFFFFFu && c.facc_overflow == 1, "MSUBA records signed product overflow");
    ThreadContext ta{}, tb{};
    save_context(a, ta); save_context(b, tb);
    Cpu restored_a{}, restored_b{};
    load_context(restored_a, ta); load_context(restored_b, tb);
    distinguish(restored_a, restored_b);
    // FCR writes cannot reconstruct or erase the independent ACC latch.
    restored_a.fcr31 = restored_b.fcr31 = 0x01000001u;
    check(consume(restored_a) == max_value && consume(restored_b) == 0, "ACC history is independent of current FCR");
}
// Own literal model/manual status sequences, separate from the seven
// published console FCR31 values in the real EE fixture.
void arithmetic_status_contracts() {
    Cpu c{}; c.fcr31 = 0x01000001u;
    fpu_mul(c, 3, max_value, max_value);
    check(c.f[3] == max_value && c.fcr31 == 0x01008011u, "overflow raises O and sticky SO");
    fpu_add(c, 3, one, one);
    check(c.f[3] == 0x40000000u && c.fcr31 == 0x01000011u, "ordinary result clears O while SO remains");
    fpu_mul(c, 3, 0x00800000u, 0x3F000000u);
    check(c.f[3] == 0 && c.fcr31 == 0x01004019u, "underflow raises U/SU while retaining prior SO");
    fpu_sub(c, 3, one, one);
    check(c.f[3] == 0 && c.fcr31 == 0x01000019u, "exact zero clears U and retains sticky history");
    fpu_mul(c, 3, 0x80800000u, 0x3F000000u);
    check(c.f[3] == 0x80000000u && c.fcr31 == 0x01004019u, "negative underflow retains sign and U/SU");
    fpu_mul(c, 3, 1u, one);
    check(c.f[3] == 0 && c.fcr31 == 0x01000019u, "flushed denormal input is distinct from result underflow");
    fpu_mul(c, 3, 0, one);
    check(c.f[3] == 0 && c.fcr31 == 0x01000019u, "exact zero input does not create underflow");
    for (std::uint32_t value : {0u, 0x80000000u, 1u, 0x7FFFFFFFu, 0xFFFFFFFFu}) {
        c = initial(true); c.fcr31 = seed;
        fpu_write_selection(c, 3, value);
        check(c.f[3] == value && c.fcr31 == 0x01830079u,
              "logical selection clears O/U without synthesizing flags from result encoding");
        check(c.facc == max_value && c.facc_overflow == 1,
              "logical status changes cannot erase ACC overflow history");
    }
}
void cpu_codec_contracts() {
    for (unsigned version = 24; version <= 53; ++version) {
        for (bool overflow : {false, true}) {
            Cpu source = initial(overflow);
            state::Writer writer; writer.set_version(version);
            cpu_state(writer, source);
            check(writer.out.size() == 1440, "CPU extension preserves the original object size");
            Cpu next{};
            state::Reader reader(writer.out.data(), writer.out.size()); reader.set_version(version);
            cpu_state(reader, next);
            check(bytes_of(source) == bytes_of(next), "new CPU codec restores every byte including history");
            check(consume(next) == (overflow ? max_value : 0), "CPU codec preserves history-dependent arithmetic");
            for (std::uint32_t invalid : {2u, 0xFFFFFFFFu}) {
                Bytes corrupt = writer.out;
                std::memcpy(corrupt.data() + offsetof(Cpu, facc_overflow), &invalid, sizeof invalid);
                const auto before = bytes_of(next);
                state::Reader bad(corrupt.data(), corrupt.size()); bad.set_version(version);
                check(rejects([&] { cpu_state(bad, next); }) && bytes_of(next) == before,
                      "invalid CPU history rejects before applying any CPU byte");
            }
            for (std::size_t n : {std::size_t{0}, std::size_t{696}, writer.out.size() - 1}) {
                const auto before = bytes_of(next);
                state::Reader truncated(writer.out.data(), n); truncated.set_version(version);
                check(rejects([&] { cpu_state(truncated, next); }) && bytes_of(next) == before,
                      "truncated CPU record preserves destination");
            }
        }
    }
    for (unsigned version : {2, 7, 13, 14, 17, 23}) {
        Cpu source = initial(false);
        state::Writer writer; writer.set_version(version); cpu_state(writer, source);
        // These bytes were unspecified padding in every pre-24 CPU record.
        std::memset(writer.out.data() + offsetof(Cpu, facc_overflow), 0xA5, sizeof(std::uint32_t));
        Cpu next = initial(true);
        state::Reader reader(writer.out.data(), writer.out.size()); reader.set_version(version);
        cpu_state(reader, next);
        check(next.facc == max_value && next.facc_overflow == 0 && consume(next) == 0,
              "legacy CPU padding cannot become a live overflow latch");
        Cpu unrepresentable = initial(true);
        state::Writer old; old.set_version(version);
        check(rejects([&] { cpu_state(old, unrepresentable); }) && old.out.empty(),
              "legacy CPU producer refuses to silently discard history");
    }
}
void thread_codec_contracts() {
    for (unsigned version = 24; version <= 53; ++version) {
        Thread a{}, b{};
        Cpu ca = initial(true), cb = initial(false);
        save_context(ca, a.context); save_context(cb, b.context);
        state::Writer writer; writer.set_version(version);
        thread_state(writer, a);
        check(writer.out.size() == 760, "new named thread record is exactly760 bytes");
        const std::uint32_t marker = 0x87654321u;
        Bytes marked = writer.out;
        const auto *raw = reinterpret_cast<const std::uint8_t *>(&marker);
        marked.insert(marked.end(), raw, raw + sizeof marker);
        state::Reader reader(marked.data(), marked.size()); reader.set_version(version);
        thread_state(reader, b);
        std::uint32_t tail{}; reader.pod(tail);
        check(tail == marker, "thread reader stops before the next record");
        Cpu loaded{}; load_context(loaded, b.context);
        check(loaded.facc_overflow == 1 && consume(loaded) == max_value, "thread codec preserves overflow-dependent arithmetic");
        for (std::uint32_t invalid : {2u, 0xFFFFFFFFu}) {
            Bytes corrupt = writer.out;
            std::memcpy(corrupt.data() + 756, &invalid, sizeof invalid);
            const auto before = bytes_of(b);
            state::Reader bad(corrupt.data(), corrupt.size()); bad.set_version(version);
            check(rejects([&] { thread_state(bad, b); }) && bytes_of(b) == before,
                  "invalid thread history rejects before commit");
        }
        const auto before = bytes_of(b);
        state::Reader short_record(writer.out.data(), writer.out.size() - 1); short_record.set_version(version);
        check(rejects([&] { thread_state(short_record, b); }) && bytes_of(b) == before,
              "truncated new thread record preserves destination");
    }
    for (unsigned version : {2, 7, 13, 14, 17, 23}) {
        Thread source{}; Cpu ordinary = initial(false); save_context(ordinary, source.context);
        state::Writer writer; writer.set_version(version); thread_state(writer, source);
        check(writer.out.size() == (version < 14 ? 768u : 756u), "both legacy thread schemas retain their exact lengths");
        Thread next{}; Cpu overflow = initial(true); save_context(overflow, next.context);
        state::Reader reader(writer.out.data(), writer.out.size()); reader.set_version(version);
        thread_state(reader, next);
        Cpu loaded{}; load_context(loaded, next.context);
        check(loaded.facc_overflow == 0 && loaded.facc == max_value && consume(loaded) == 0,
              "legacy thread loads initialize absent history independently of previous destination");
        state::Writer old; old.set_version(version);
        Thread unrepresentable{}; save_context(overflow, unrepresentable.context);
        check(rejects([&] { thread_state(old, unrepresentable); }), "legacy thread producer refuses to drop live history");
    }
}
int record_mode(const std::string &mode, const char *path) {
    constexpr std::uint32_t magic = 0x31434341u;
    if (mode == "--write" || mode == "--write-legacy") {
        const bool legacy = mode == "--write-legacy";
        std::uint32_t tag = magic, version = legacy ? 14u : state::kCurrentFormat;
        state::Writer writer; writer.set_version(version);
        writer.pod(tag); writer.pod(version);
        Cpu active = initial(!legacy), ordinary = initial(false);
        cpu_state(writer, active);
        g_threads.clear();
        Thread a{}, b{}; a.id = 1; b.id = 2;
        save_context(active, a.context); save_context(ordinary, b.context);
        g_threads.emplace(1, a); g_threads.emplace(2, b);
        ps2::kernel::state(writer);
        writer.tag("accend");
        std::ofstream out(path, std::ios::binary);
        out.write(reinterpret_cast<const char *>(writer.out.data()), static_cast<std::streamsize>(writer.out.size()));
        if (!out) throw std::runtime_error("cannot write own ACC contract record");
        std::printf("{\"mode\":\"write\",\"legacy\":%s,\"bytes\":%zu}\n", legacy ? "true" : "false", writer.out.size());
        return 0;
    }
    if (mode != "--read") throw std::runtime_error("unknown own ACC control mode");
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot read own ACC contract record");
    const Bytes bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    state::Reader reader(bytes.data(), bytes.size());
    std::uint32_t tag{}, version{};
    reader.pod(tag); reader.pod(version);
    if (tag != magic || !state::accepts_format(version)) throw std::runtime_error("invalid own ACC record");
    reader.set_version(version);
    Cpu active{};
    cpu_state(reader, active);
    ps2::kernel::state(reader);
    reader.tag("accend");
    check(g_threads.size() == 2 && g_threads.contains(1) && g_threads.contains(2),
          "separate process restores actual kernel thread map");
    Cpu a{}, b{};
    load_context(a, g_threads.at(1).context); load_context(b, g_threads.at(2).context);
    const bool legacy = version < state::kAccumulatorHistoryFormat;
    const std::uint32_t active_result = consume(active);
    const std::uint32_t thread_a_result = consume(a), thread_b_result = consume(b);
    if (legacy) {
        check(active.facc_overflow == 0 && a.facc_overflow == 0 && b.facc_overflow == 0,
              "separate process initializes all absent legacy histories");
        check(active_result == 0 && thread_a_result == 0 && thread_b_result == 0,
              "legacy records retain the prior nonoverflow baseline");
    } else {
        distinguish(a, b);
        check(active.facc_overflow == 1 && active_result == max_value,
              "separate process restores active CPU overflow-dependent arithmetic");
    }
    std::printf("{\"mode\":\"read\",\"legacy\":%s,\"checks\":%u,\"failures\":%u,\"active_msub\":%u,\"thread_A_msub\":%u,\"thread_B_msub\":%u}\n",
                legacy ? "true" : "false", checks, failures, active_result, thread_a_result, thread_b_result);
    return failures ? 1 : 0;
}
}
int main(int argc, char **argv) {
    static_assert(sizeof(Cpu) == 1440 && offsetof(Cpu, vu0) == 704);
    static_assert(offsetof(Cpu, fcr31) == 692);
    static_assert(sizeof(ThreadContext) == 704 && offsetof(ThreadContext, facc_overflow) == 688);
    static_assert(sizeof(Thread) == 784 && offsetof(Thread, context) == 80);
    static_assert(WindowTarget::X11 == 0 && WindowTarget::Wayland == 1 &&
                  WindowTarget::Canvas == 2 && WindowTarget::Metal == 3 && WindowTarget::Win32 == 4);
    if (argc == 3) return record_mode(argv[1], argv[2]);
    primitive_contracts(); arithmetic_status_contracts(); cpu_codec_contracts(); thread_codec_contracts();
    std::printf("{\"checks\":%u,\"failures\":%u,\"legacy_CPU_bytes\":1440,\"legacy_Thread_bytes\":768,\"new_thread_payload_bytes\":760}\n",
                checks, failures);
    return failures ? 1 : 0;
}
