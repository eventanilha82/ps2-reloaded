// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Inputs.hpp"

namespace ps2_reloaded::spu2::fixture {
inline constexpr std::array<MixInput, 4> kCore1Cases{{
    {"core1-ext-wet",        0xc00, 1, 1, 0x3fff, 0x3fff, false},
    {"core1-ext-wet-fx-off", 0xc00, 1, 1, 0x3fff, 0x3fff, false},
    {"core1-both-dry-wet",   0xc00, 1, 1, 0x3fff, 0x3fff, false},
    {"core1-local-dry-wet",  0xc00, 1, 1, 0x3fff, 0x3fff, false},
}};

template<class Word> void seed_core1_voice(Word* memory) {
    // A separate looping ADPCM block distinguishes the local and external voices.
    memory[0x3100] = 0x0700;
    for (unsigned i = 1; i < 8; ++i) memory[0x3100 + i] = 0x2222;
}

template<class Write> void configure_core1(const MixInput& input, Write write) {
    ::configure(input, write);
    const std::string_view name(input.name);
    const bool local = name.ends_with("dry-wet");
    const bool external = name != "core1-local-dry-wet";
    const bool effect = name != "core1-ext-wet-fx-off";

    write(0x788, 0x3fff); write(0x78a, 0x3fff); // Master volume
    write(0x78c, 0x6800); write(0x78e, 0x5800); // Effect volume
    write(0x790, 0x7000); write(0x792, 0x5400); // External volume
    write(0x598, (local ? 0xf00 : 0) | (external ? (local ? 0xf : 3) : 0)); // MMIX
    if (local) {
        write(0x400, 0x2fff); write(0x402, 0x1fff); write(0x404, 0x0b00);
        write(0x406, 0x000f); write(0x408, 0x1fc0);
        write(0x5c0, 0); write(0x5c2, 0x3100); write(0x5c4, 0); write(0x5c6, 0x3100);
        write(0x588, 1); write(0x58a, 0); write(0x590, 1); write(0x592, 0);
        write(0x58c, 1); write(0x58e, 0); write(0x594, 1); write(0x596, 0);
        write(0x5a0, 1); // Key on
    }
    write(0x59a, effect ? 0x8080 : 0x8000);
    configure_short_delay_reverb(1, write);
}
}
