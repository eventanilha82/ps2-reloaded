// SPDX-License-Identifier: GPL-3.0-or-later
// Bind original SPU2 bus accesses to the existing runtime's memory/registers.
#pragma once
#include "Component.hpp"
// Parse the original declarations, retaining its unused inline accessor under
// another name; original DSP/DMA bodies then call our live RAM binding.
#define iopPhysMem unused_original_iopPhysMem
#include "IopMem.h"
#undef iopPhysMem
static __fi u8* iopPhysMem(u32 address) {
    return ps2_reloaded::spu2::bus_memory(address);
}
#include "IopHw.h"
#undef HW_DMA4_MADR
#undef HW_DMA7_MADR
#undef HW_DMA4_TADR
#undef HW_DMA7_TADR
#define HW_DMA4_MADR ps2_reloaded::spu2::bus_dma_register(0, false)
#define HW_DMA7_MADR ps2_reloaded::spu2::bus_dma_register(1, false)
#define HW_DMA4_TADR ps2_reloaded::spu2::bus_dma_register(0, true)
#define HW_DMA7_TADR ps2_reloaded::spu2::bus_dma_register(1, true)
