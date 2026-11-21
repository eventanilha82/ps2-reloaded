// SPDX-License-Identifier: GPL-3.0-or-later
// Host operations on the selected original GS device; no rendering policy.
#pragma once
#include "GS/GS.h"
#if defined(PS2_RELOADED_GS_METAL)
#include "MetalDevice.h"
namespace gswgpu {
namespace native_device = metal;
inline constexpr RenderAPI native_api = RenderAPI::Metal;
inline constexpr GSRendererType native_renderer = GSRendererType::Metal;
}
#elif defined(PS2_RELOADED_GS_VULKAN)
#include "VulkanDevice.h"
namespace gswgpu {
namespace native_device = vulkan;
inline constexpr RenderAPI native_api = RenderAPI::Vulkan;
inline constexpr GSRendererType native_renderer = GSRendererType::VK;
}
#elif defined(PS2_RELOADED_GS_D3D12)
#include "D3D12Device.h"
namespace gswgpu {
namespace native_device = direct3d12;
inline constexpr RenderAPI native_api = RenderAPI::D3D12;
inline constexpr GSRendererType native_renderer = GSRendererType::DX12;
}
#endif
