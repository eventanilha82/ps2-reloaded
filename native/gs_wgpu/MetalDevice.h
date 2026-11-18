// SPDX-License-Identifier: GPL-3.0-or-later
// Host submission/drain operations; rendering stays in the original GSDeviceMTL.
#pragma once
#include <memory>
class GSDevice;
namespace gswgpu::metal {
std::unique_ptr<GSDevice> create();
void flush();
void wait();
}
