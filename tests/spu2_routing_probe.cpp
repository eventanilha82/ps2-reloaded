// Own stimuli through the actual staged mixer. No guest CPU starts.
#include "iop/spu2.cpp"
#include "spu2_routing_inputs.hpp"

#include <bit>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <vector>

using namespace ps2::iop::spu2;
static_assert(std::endian::native == std::endian::little);
static_assert(sizeof(std::int16_t) == 2 && sizeof(std::uint32_t) == 4);

template<class T>
void store(const std::filesystem::path& path, const T& data) {
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(data.data()),
              static_cast<std::streamsize>(data.size() * sizeof(data[0])));
    if (!out) {
        std::fputs("EXPLICIT_STOP: own native capture write failed\n", stderr);
        std::exit(6);
    }
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::filesystem::path directory(argv[1]);
    for (const auto& input : inputs) {
        reset();
        ram()[0x3000] = 0x0700;
        for (unsigned i = 1; i < 8; ++i) ram()[0x3000 + i] = 0x1111;
        const auto put = [](std::uint32_t off, std::uint16_t value) {
            write(0x1f900000u + off, value, 2);
        };
        configure(input, put);
        std::vector<std::int16_t> core0, final, dry, wet;
        std::vector<std::uint32_t> envelope;
        set_sink([&](const std::int16_t* pcm, std::size_t frames) {
            final.insert(final.end(), pcm, pcm + frames * 2);
        });
        for (unsigned frame = 0; frame < samples; frame += kBatch) {
            if (input.toggle && (frame == 128 || frame == 256)) {
                put(0x198, frame == 128 ? 0 : input.mmix);
            }
            // Observe this batch in sample order. Ring-phase timing is outside
            // this comparison; the complete raw RAM is retained separately.
            const unsigned begin = (g_next_tick / (kBatch * kCyclesPerSample) %
                                    (kRingWords / kBatch)) * kBatch;
            tick();
            for (unsigned n = 0; n < kBatch; ++n) {
                const auto pos = (begin + n) & 511u;
                core0.push_back(static_cast<std::int16_t>(ram()[0x800 + pos]));
                core0.push_back(static_cast<std::int16_t>(ram()[0xa00 + pos]));
                dry.push_back(static_cast<std::int16_t>(ram()[0x1000 + pos]));
                dry.push_back(static_cast<std::int16_t>(ram()[0x1200 + pos]));
                wet.push_back(static_cast<std::int16_t>(ram()[0x1400 + pos]));
                wet.push_back(static_cast<std::int16_t>(ram()[0x1600 + pos]));
            }
            envelope.push_back(read(0x1f90000a, 2));
        }
        set_sink({});
        if (core0.size() != 2 * samples || final.size() != 2 * samples) return 5;
        const auto prefix = (directory / input.name).string();
        store(prefix + "-core0.pcm", core0);
        store(prefix + "-final.pcm", final);
        store(prefix + "-dry.pcm", dry);
        store(prefix + "-wet.pcm", wet);
        store(prefix + "-env.u32", envelope);
        const std::vector<std::uint16_t> memory(ram(), ram() + kRamWords);
        store(prefix + "-ram.raw", memory);
        std::printf("CASE %s samples=%u backend=memory-sink guest_CPU=off\n",
                    input.name, samples);
    }
    std::puts("EXPLICIT_STOP: own native SPU2 observation complete");
}
