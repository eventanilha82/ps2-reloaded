// SPDX-License-Identifier: GPL-3.0-or-later
// Own stimuli only; expected PCM/RAM comes from the independent original core.
#pragma once
#include "spu2_routing_inputs.hpp"
#include <string_view>
namespace ps2_reloaded::spu2::fixture {
inline constexpr unsigned kFrames = 4096;
inline constexpr std::array<MixInput,12> kCases{{
 {"ext-both",0xc00,1,1,0x3fff,0x3fff,false},
 {"ext-left",0xc00,1,1,0x3fff,0x3fff,false},
 {"ext-right",0xc00,1,1,0x3fff,0x3fff,false},
 {"ext-volume-zero",0xc00,1,1,0x3fff,0x3fff,false},
 {"core1-only",0,1,1,0x3fff,0x3fff,false},
 {"both-cores",0xc00,1,1,0x3fff,0x3fff,false},
 {"reverb-off",0x300,1,1,0x3fff,0x3fff,false},
 {"reverb-wet-only",0x300,1,1,0x3fff,0x3fff,false},
 {"reverb-zero-volume",0x300,1,1,0x3fff,0x3fff,false},
 {"reverb-dry-and-wet",0xf00,1,1,0x3fff,0x3fff,false},
 {"reverb-right-only",0x300,1,1,0x3fff,0x3fff,false},
 {"reverb-fractional-pitch",0x300,1,1,0x3fff,0x3fff,false},
}};
template<class Write> void configure_short_delay_reverb(unsigned core, Write write) {
 const unsigned register_offset = core * 0x400;
 const unsigned coefficient_offset = core * 0x28;
 const auto put32 = [&](unsigned off, unsigned value) {
  write(register_offset + off, value >> 16);
  write(register_offset + off + 2, value & 0xffff);
 };
 put32(0x2e0, 0x20000);
 write(register_offset + 0x33c, 2);
 // Own short-delay preset supplied to the original DSP through MMIO.
 const std::array<unsigned,22> offsets{8,12,16,20,0,4,32,36,0,4,24,28,48,52,64,68,8,12,80,84,112,116};
 for (unsigned i = 0; i < offsets.size(); ++i) put32(0x2e4 + 4 * i, offsets[i]);
 const std::array<unsigned,10> coefficients{0x6000,0x4000,0,0,0,0x2000,0x4000,0x2000,0x7fff,0x7fff};
 for (unsigned i = 0; i < coefficients.size(); ++i) write(coefficient_offset + 0x774 + 2 * i, coefficients[i]);
}
template<class Write> void configure(const MixInput& input,Write write) {
 ::configure(input,write);
 const std::string_view name(input.name);
 write(0x788,0x3fff);write(0x78a,0x3fff);write(0x598,0xc);
 if(name=="ext-left")write(0x598,8);
 if(name=="ext-right")write(0x598,4);
 if(name=="ext-volume-zero"){write(0x790,0);write(0x792,0);}
 if(name=="core1-only"||name=="both-cores") {
  write(0x400,0x3fff);write(0x402,0x3fff);write(0x404,0x1000);
  write(0x406,0xf);write(0x408,0x1fc0);
  write(0x5c0,0);write(0x5c2,0x3000);write(0x5c4,0);write(0x5c6,0x3000);
  write(0x588,1);write(0x58a,0);write(0x590,1);write(0x592,0);
  write(0x58c,0);write(0x58e,0);write(0x594,0);write(0x596,0);
  write(0x598,name=="core1-only"?0xc00:0xc0c);write(0x5a0,1);
 }
 if(!name.starts_with("reverb-"))return;
 write(0x18c,1);write(0x194,1);
 write(0x19a,name=="reverb-off"?0x8000:0x8080);
 write(0x764,name=="reverb-zero-volume"||name=="reverb-right-only"?0:0x7fff);
 write(0x766,name=="reverb-zero-volume"?0:0x7fff);
 configure_short_delay_reverb(0, write);
 if(name=="reverb-fractional-pitch")write(0x004,0x0900);
}

}
