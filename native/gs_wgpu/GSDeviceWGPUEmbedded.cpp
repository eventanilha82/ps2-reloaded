// SPDX-License-Identifier: GPL-3.0-or-later
#include "GSDeviceWGPU.h"
#include "gs_wgpu_resources.h"

GSDeviceWGPU::GSDeviceWGPU(gswgpu::Context& context, RenderAPI api)
    : GSDeviceWGPU(context, api, gswgpu::resources::tfx, gswgpu::resources::convert,
                   gswgpu::resources::merge, gswgpu::resources::interlace) {}
