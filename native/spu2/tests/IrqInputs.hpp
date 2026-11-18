// SPDX-License-Identifier: GPL-3.0-or-later
// Own pending/mask/master/force/W1C stimuli; no register-result model.
#pragma once
#include <cstdint>
#include <initializer_list>
namespace ps2_reloaded::iop_fixture {
inline constexpr unsigned irq_cases = 792;
template<class F> void own_irq_inputs(F run) {
    unsigned index = 0;
    for (unsigned bank : {0u, 1u})
        for (unsigned flags : {0u, 1u, 2u, 4u, 8u, 16u, 32u, 64u, 0x55u, 0x2au, 0x7fu})
            for (unsigned mask : {0u, flags, 0x7fu})
                for (unsigned master : {0u, 1u})
                    for (unsigned force : {0u, 1u})
                        for (unsigned ack : {0u, flags & (~flags + 1), 0x7fu})
                            run(index++, bank, flags << 24,
                                (mask << 16) | (master << 23) | (force << 15) | (ack << 24));
}
}
