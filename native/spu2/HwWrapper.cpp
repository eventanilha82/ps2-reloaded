// SPDX-License-Identifier: GPL-3.0-or-later
// Reuse the actual staged IOP hardware body and expose its existing registers.
#include "iop/hw.cpp"
namespace ps2::iop::hw {
std::uint32_t& native_spu2_dma_register(unsigned core, bool end) {
    if (core > 1) throw std::runtime_error("invalid native SPU2 DMA register");
    auto& d = g_dma[core ? 7 : 4];
    return end ? d.tadr : d.madr;
}
}
