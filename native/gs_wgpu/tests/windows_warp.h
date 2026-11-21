// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// Test-only WARP identity. Original GS adapter names can be deduplicated;
// match EnumWarpAdapter's LUID through the original name enumeration/lookup.
#include "GS/Renderers/DX12/GSDevice12.h"
#include "GS/Renderers/DX11/D3D.h"
#include <cstdio>
#include <stdexcept>
#include <string>
namespace gswgpu::tests::warp {
inline void checked(HRESULT result, const char* operation) {
    if (FAILED(result)) throw std::runtime_error(std::string(operation) + ": " + std::to_string(u32(result)));
}
inline bool same(const LUID& a, const LUID& b) { return a.LowPart == b.LowPart && a.HighPart == b.HighPart; }
struct System {
    wil::com_ptr_nothrow<IDXGIFactory5> factory = D3D::CreateFactory(false);
    DXGI_ADAPTER_DESC1 description{};
    System() {
        if (!factory) throw std::runtime_error("WARP test DXGI factory creation failed");
        wil::com_ptr_nothrow<IDXGIAdapter1> adapter;
        checked(factory->EnumWarpAdapter(IID_PPV_ARGS(adapter.put())), "EnumWarpAdapter");
        checked(adapter->GetDesc1(&description), "WARP GetDesc1");
        if (!(description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE))
            throw std::runtime_error("EnumWarpAdapter did not report software rendering");
    }
};
inline std::string select_name() {
    const System system;
    for (const auto& info : D3D::GetAdapterInfo(system.factory.get())) {
        const auto adapter = D3D::GetAdapterByName(system.factory.get(), info.name);
        if (!adapter) continue;
        DXGI_ADAPTER_DESC1 description{};
        checked(adapter->GetDesc1(&description), "Named adapter GetDesc1");
        if ((description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) && same(description.AdapterLuid, system.description.AdapterLuid)) {
            std::fprintf(stderr, "D3D12_WARP_SELECTED name=%s flags=%u luid=%08x:%08x\n", info.name.c_str(),
                description.Flags, u32(description.AdapterLuid.HighPart), u32(description.AdapterLuid.LowPart));
            return info.name;
        }
    }
    throw std::runtime_error("Original GS names contain no adapter matching the explicit WARP LUID");
}
inline bool current(DXGI_ADAPTER_DESC1* output = nullptr) {
    const System system;
    auto& device = *GSDevice12::GetInstance();
    DXGI_ADAPTER_DESC1 description{};
    checked(device.GetAdapter()->GetDesc1(&description), "GS adapter GetDesc1");
    const auto device_luid = device.GetDevice()->GetAdapterLuid();
    const bool matched = (description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) &&
        same(description.AdapterLuid, system.description.AdapterLuid) && same(device_luid, system.description.AdapterLuid);
    std::fprintf(stderr, "D3D12_WARP_IDENTITY flags=%u adapter_luid=%08x:%08x device_luid=%08x:%08x warp_luid=%08x:%08x matched=%u\n",
        description.Flags, u32(description.AdapterLuid.HighPart), u32(description.AdapterLuid.LowPart),
        u32(device_luid.HighPart), u32(device_luid.LowPart), u32(system.description.AdapterLuid.HighPart),
        u32(system.description.AdapterLuid.LowPart), matched ? 1u : 0u);
    if (output) *output = description;
    return matched;
}
inline void require_current() {
    if (!current()) throw std::runtime_error("GS device does not match the explicit software WARP LUID");
}
}
