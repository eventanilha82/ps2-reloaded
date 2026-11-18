// SPDX-License-Identifier: GPL-3.0-or-later
// Own lifecycle stimuli; PCM expectations remain independent original captures.
#include "iop/spu2.hpp"
#include "iop/hw.hpp"
#include "iop/iop.hpp"
#include "iop/kernel.hpp"
#include "Inputs.hpp"
#include "../../audio_output.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string_view>
#include <vector>
namespace io = ps2::iop;
namespace spu = ps2::iop::spu2;
static void require(bool good, const char* message) {
    if (!good) throw std::runtime_error(message);
}
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::filesystem::path output(argv[1]);
    const auto& input = *std::find_if(ps2_reloaded::spu2::fixture::kCases.begin(),
        ps2_reloaded::spu2::fixture::kCases.end(), [](const auto& value) {
            return std::string_view(value.name) == "reverb-wet-only";
        });
    unsigned cases = 0;
    for (unsigned base : {0u, 4064u}) for (unsigned residue = 0; residue < 32; ++residue) {
        const unsigned frames = base + residue;
        io::reset();
        auto* memory = spu::ram();
        memory[0x3000] = 0x0700;
        for (unsigned n = 1; n < 8; ++n) memory[0x3000 + n] = 0x1111;
        ps2_reloaded::spu2::fixture::configure(input,
            [](unsigned off, unsigned value) {io::hw::write(0x1f900000 + off, value, 2);});
        ps2::host::AudioOutput transport;
        std::vector<std::int16_t> pcm;
        bool eof = false;
        spu::set_sink([&](const auto* data, std::size_t count) {
            require(!eof, "PCM submitted after host EOF");
            pcm.insert(pcm.end(), data, data + count * 2);
            require(transport.push(data, count) == count, "own transport capacity exceeded");
        });
        io::run(std::uint64_t{frames} * 768 * io::kClockDivider);
        (void)spu::read(0x1f90019a, 2); // Synchronize at the exact final sample clock.
        require(pcm.size() == (frames / 32) * 64, "unexpected pre-finish batching");
        const auto clock = io::cycles();
        spu::finish();
        require(pcm.size() == frames * 2, "partial output batch lost at producer completion");
        spu::finish();
        require(pcm.size() == frames * 2, "producer completion duplicated PCM");
        require(io::cycles() == clock && clock == frames * 768u, "finalization advanced IOP time");
        require(!io::kernel::current() && !io::g_cpu.pc, "guest CPU executed");
        transport.finish();
        eof = true;
        std::array<std::int16_t, 1024> sink{};
        for (unsigned n = 0; n < 16 && !transport.drained(); ++n) transport.pull(sink.data(), 512);
        const auto stats = transport.statistics();
        require(transport.drained() && !transport.queued(), "EOF transport did not drain");
        require(stats.written == frames && stats.consumed == frames && !stats.underruns,
                "EOF transport dropped PCM or reported starvation");
        char stem[32];
        std::snprintf(stem, sizeof stem, "eof-%02u", cases++);
        const auto prefix = output / stem;
        std::ofstream raw(prefix.string() + ".pcm", std::ios::binary);
        if (!pcm.empty()) raw.write(reinterpret_cast<const char*>(pcm.data()), pcm.size() * sizeof(pcm[0]));
        require(bool(raw), "own EOF PCM write failed");
        spu::dump_audio((prefix.string() + ".wav").c_str());
        spu::set_sink({});
        std::printf("CASE %s samples=%u residue=%u guest_CPU=off physical_audio=off\n", stem, frames, residue);
    }
    std::printf("EXPLICIT_STOP: own SPU2 producer EOF checks complete cases=%u\n", cases);
}
