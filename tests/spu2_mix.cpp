// Original synthetic voices exercise the real SPU2 batch mixer, not a copy
// of its arithmetic. No sound banks, executable, BIOS, or game data.
#include "iop/spu2.cpp"

#include <array>

int main() {
    using namespace ps2::iop::spu2;
    struct Case { unsigned voices; std::int16_t sample; std::int16_t expected; };
    const Case cases[]{
        {0, 0, 0}, {1, 32767, 32762}, {1, -32768, -32765},
        {24, 32767, 32767}, {24, -32768, -32768}, {24, 1000, 23950},
    };
    unsigned checked = 0;
    for (const auto &test : cases) {
        g_cores[0] = Core{};
        g_cores[1] = Core{};
        for (unsigned i = 0; i < test.voices; ++i) {
            auto &voice = g_cores[0].voices[i];
            voice.phase = kSustain;
            voice.adsr2 = 127u << 6;
            voice.env.level = 32767;
            voice.voll = voice.volr = 0x3FFF;
            std::fill(std::begin(voice.buffer), std::end(voice.buffer), test.sample);
        }
        std::array<std::int16_t, kBatch * 2> captured{};
        bool called = false;
        set_sink([&](const std::int16_t *samples, std::size_t frames) {
            if (frames != kBatch) std::abort();
            std::copy_n(samples, captured.size(), captured.begin());
            called = true;
        });
        tick();
        if (!called || std::any_of(captured.begin(), captured.end(), [&](auto sample) { return sample != test.expected; })) {
            std::fprintf(stderr, "[spu2-mix] FAIL: voices=%u sample=%d expected=%d actual=%d\n",
                         test.voices, test.sample, test.expected, captured[0]);
            return 1;
        }
        ++checked;
    }
    set_sink({});
    std::printf("[spu2-mix] %u cases passed: real mixer, quiet sums, saturation, polarity\n", checked);
}
