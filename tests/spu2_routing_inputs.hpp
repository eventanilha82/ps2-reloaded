// Own register/ADPCM stimuli, shared as inputs only. No expected waveform.
#pragma once
#include <array>
#include <cstdint>
struct MixInput { const char* name; std::uint16_t mmix, vmix_l, vmix_r, master_l, master_r; bool toggle; };
inline constexpr std::array<MixInput, 8> inputs{{
    {"dry-both", 0xc00, 1, 1, 0x3fff, 0x3fff, false},
    {"mmix-off", 0, 1, 1, 0x3fff, 0x3fff, false},
    {"mmix-left", 0x800, 1, 1, 0x3fff, 0x3fff, false},
    {"mmix-right", 0x400, 1, 1, 0x3fff, 0x3fff, false},
    {"vmix-left-off", 0xc00, 0, 1, 0x3fff, 0x3fff, false},
    {"vmix-off", 0xc00, 0, 0, 0x3fff, 0x3fff, false},
    {"master-off", 0xc00, 1, 1, 0, 0, false},
    {"mmix-toggle", 0xc00, 1, 1, 0x3fff, 0x3fff, true},
}};
inline constexpr unsigned samples = 512;
template<class Write> void configure(const MixInput& input, Write write) {
    write(0x760, input.master_l); write(0x762, input.master_r);
    write(0x788, 0); write(0x78a, 0); // Core 1 master silent for the core-0 boundary.
    write(0x188, input.vmix_l); write(0x18a, 0);
    write(0x190, input.vmix_r); write(0x192, 0);
    write(0x18c, 0); write(0x18e, 0); write(0x194, 0); write(0x196, 0);
    write(0x198, input.mmix); write(0x598, 0);
    write(0x000, 0x3fff); write(0x002, 0x3fff); write(0x004, 0x1000);
    write(0x006, 0x000f); write(0x008, 0x1fc0);
    write(0x1c0, 0); write(0x1c2, 0x3000);
    write(0x1c4, 0); write(0x1c6, 0x3000);
    write(0x19a, 0x8000); write(0x59a, 0x8000);
    write(0x1a0, 1);
}
