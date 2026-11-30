// SPDX-License-Identifier: GPL-3.0-or-later
#include "iop/spu2.hpp"
#include "iop/hw.hpp"
#include "iop/iop.hpp"
#include "iop/kernel.hpp"
#include "Core1Inputs.hpp"
#include <span>
#include <string_view>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <vector>
#include <stdexcept>
template<class T> void store(const std::filesystem::path& path, const T& values) {
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(values.data()), values.size() * sizeof(values[0]));
    if (!out) throw std::runtime_error("own observation write failed");
}
int main(int argc, char** argv) {
    if (argc != 3) return 2;
    namespace fixture = ps2_reloaded::spu2::fixture;
    const std::string_view suite(argv[2]);
    auto cases = std::span<const MixInput>(::inputs);
    unsigned frames = ::samples;
    if (suite == "extended") {
        cases = fixture::kCases;
        frames = fixture::kFrames;
    } else if (suite == "core1") {
        cases = fixture::kCore1Cases;
        frames = fixture::kFrames;
    } else if (suite != "base") {
        return 2;
    }
    const std::filesystem::path directory(argv[1]);
    for (const auto& input : cases) {
        ps2::iop::reset();
        auto* memory = ps2::iop::spu2::ram();
        memory[0x3000] = 0x0700;
        for (unsigned i = 1; i < 8; ++i) memory[0x3000 + i] = 0x1111;
        if (suite == "core1") fixture::seed_core1_voice(memory);
        std::vector<std::uint32_t> writes;
        const auto put = [&](std::uint32_t off, std::uint16_t value) {
            writes.push_back(off); writes.push_back(value);
            ps2::iop::hw::write(0x1f900000u + off, value, 2);
        };
        if (suite == "extended") fixture::configure(input, put);
        else if (suite == "core1") fixture::configure_core1(input, put);
        else ::configure(input, put);
        std::vector<std::int16_t> core0, dry, wet, final;
        std::vector<std::uint32_t> envelope;
        ps2::iop::spu2::set_sink([&](const std::int16_t* pcm, std::size_t frames) {
            final.insert(final.end(), pcm, pcm + frames * 2);
        });
        for (unsigned frame = 0; frame < frames; ++frame) {
            if (input.toggle && (frame == 128 || frame == 256))
                put(0x198, frame == 128 ? 0 : input.mmix);
            ps2::iop::run(768 * ps2::iop::kClockDivider);
            const auto env = ps2::iop::hw::read(0x1f90000a, 2);
            if (frame % 32 == 31) envelope.push_back(env);
            const unsigned pos = frame & 511u;
            core0.push_back(memory[0x800 + pos]); core0.push_back(memory[0xa00 + pos]);
            dry.push_back(memory[0x1000 + pos]); dry.push_back(memory[0x1200 + pos]);
            wet.push_back(memory[0x1400 + pos]); wet.push_back(memory[0x1600 + pos]);
        }
        ps2::iop::spu2::set_sink({});
        if (final.size() != 2 * frames || ps2::iop::cycles() != frames * 768u ||
            ps2::iop::kernel::current() || ps2::iop::g_cpu.pc)
            throw std::runtime_error("own routing observer did not complete its intended scope");
        const auto prefix = (directory / input.name).string();
        store(prefix + "-core0.pcm", core0); store(prefix + "-final.pcm", final);
        store(prefix + "-dry.pcm", dry); store(prefix + "-wet.pcm", wet);
        store(prefix + "-env.u32", envelope);
        store(prefix + "-inputs.u32", writes);
        const std::vector<std::uint16_t> ram(memory, memory + (1u << 20));
        store(prefix + "-ram.raw", ram);
        std::printf("CASE %s samples=%u actual_IOP_scheduler=yes guest_CPU=off\n", input.name, frames);
    }
    std::puts("EXPLICIT_STOP: own live-runtime SPU2 routing observation complete");
}
