// SPDX-License-Identifier: GPL-3.0-or-later
// Own two-channel PCM and the matching register sequence for both SPU2 cores.
#pragma once
#include <array>
#include <cstdint>

namespace fixture {
inline constexpr unsigned start = 0x80000;
inline constexpr unsigned halfwords = 4096;
inline constexpr unsigned ticks_per_sample = 768;
inline constexpr unsigned cut = 97;
inline constexpr unsigned patch_frame = 104;
inline constexpr unsigned frames = 2304;

template<class Write> void configure(unsigned core, Write write) {
    write(0x198, core == 0 ? 0xC0 : 0);
    write(0x598, core == 0 ? 0x0C : 0xC0);
    for (unsigned unit = 0; unit < 2; ++unit) {
        const unsigned master = 0x760 + unit * 0x28;
        write(master, 0x3FFF);
        write(master + 2, 0x3600);
        write(master + 8, 0x6500);
        write(master + 10, 0x5D00);
        write(master + 12, 0x7000);
        write(master + 14, 0x6100);
        write(0x19A + unit * 0x400, 0x8020);
    }
    write(0x1B0 + core * 0x400, 1u << core);
}

template<class Word> void seed(Word* data) {
    for (unsigned at = 0; at < halfwords; ++at) {
        const int phase = at % 71;
        const int block = at / 256;
        data[at] = static_cast<std::int16_t>(phase * (92 + block) - 3200 + 181 * block);
    }
}

template<class Word> void change(Word* data) {
    for (unsigned at = 3072 + 23; at < 3072 + 31; ++at) data[at] ^= 0x0400;
}

using Observation = std::array<std::uint32_t, 4>; // Frame, MADR, TADR, transfer active.
}
