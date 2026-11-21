// SPDX-License-Identifier: MIT
// Windows CI capability probe. No GS, guest CPU, game, window or audio.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>
#include <cstdio>
#include <iterator>
#include <stdexcept>
#include <string>

using Microsoft::WRL::ComPtr;
namespace {
void require(HRESULT result, const char* operation) {
    if (FAILED(result)) {
        std::fprintf(stderr, "%s failed: HRESULT=0x%08lx\n", operation,
            static_cast<unsigned long>(result));
        throw std::runtime_error(operation);
    }
}
std::string utf8(const wchar_t* text) {
    const int count = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (count <= 0) throw std::runtime_error("UTF-8 size");
    std::string result(static_cast<size_t>(count), '\0');
    if (WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), count, nullptr, nullptr) != count)
        throw std::runtime_error("UTF-8 conversion");
    result.pop_back(); return result;
}
std::string quoted(const std::string& text) {
    std::string result = "\"";
    for (unsigned char value : text) {
        if (value == '\\' || value == '"') { result += '\\'; result += static_cast<char>(value); }
        else if (value < 32) {
            char escape[7]; std::snprintf(escape, sizeof(escape), "\\u%04x", unsigned(value));
            result += escape;
        } else result += static_cast<char>(value);
    }
    return result + '"';
}
std::string loaded_module_path(const wchar_t* name) {
    wchar_t path[32768];
    const auto handle = GetModuleHandleW(name);
    if (!handle) throw std::runtime_error("D3D module not loaded");
    const DWORD count = GetModuleFileNameW(handle, path, DWORD(std::size(path)));
    if (!count || count >= std::size(path)) throw std::runtime_error("D3D module path");
    return quoted(utf8(path));
}
struct Event {
    HANDLE value = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    Event() { if (!value) throw std::runtime_error("CreateEvent"); }
    ~Event() { CloseHandle(value); }
    Event(const Event&) = delete;
    Event& operator=(const Event&) = delete;
};
}
int main() {
    static_assert(sizeof(void*) == 8, "Probe must be Windows x86_64");
#ifndef _M_X64
#error Probe must target x86_64
#endif
    try {
        SYSTEM_INFO system{};
        GetNativeSystemInfo(&system);
        if (system.wProcessorArchitecture != PROCESSOR_ARCHITECTURE_AMD64)
            throw std::runtime_error("Probe requires a Windows AMD64 OS");
        ComPtr<IDXGIFactory4> factory;
        require(CreateDXGIFactory1(IID_PPV_ARGS(factory.GetAddressOf())), "CreateDXGIFactory1");
        ComPtr<IDXGIAdapter1> adapter;
        require(factory->EnumWarpAdapter(IID_PPV_ARGS(adapter.GetAddressOf())), "EnumWarpAdapter");
        DXGI_ADAPTER_DESC1 description{};
        require(adapter->GetDesc1(&description), "GetDesc1");
        if (!(description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE))
            throw std::runtime_error("Explicit WARP adapter is not reported as software");
        ComPtr<ID3D12Device> device;
        require(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0,
            IID_PPV_ARGS(device.GetAddressOf())), "D3D12CreateDevice");
        D3D12_FEATURE_DATA_D3D12_OPTIONS options{};
        require(device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS, &options, sizeof(options)),
            "CheckFeatureSupport");
        D3D12_COMMAND_QUEUE_DESC queue_description{};
        queue_description.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
        ComPtr<ID3D12CommandQueue> queue;
        require(device->CreateCommandQueue(&queue_description, IID_PPV_ARGS(queue.GetAddressOf())),
            "CreateCommandQueue");
        ComPtr<ID3D12Fence> fence;
        require(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(fence.GetAddressOf())), "CreateFence");
        Event completed;
        require(queue->Signal(fence.Get(), 1), "Signal");
        require(fence->SetEventOnCompletion(1, completed.value), "SetEventOnCompletion");
        const DWORD wait = WaitForSingleObject(completed.value, 5000);
        if (wait != WAIT_OBJECT_0 || fence->GetCompletedValue() != 1)
            throw std::runtime_error("Direct queue did not complete fence 1 within 5 seconds");
        const auto name = quoted(utf8(description.Description));
        std::printf("{\"format\":1,\"passed\":true,\"host_arch\":\"x86_64\","
            "\"scope\":\"Installed D3D12 API and explicit software WARP queue/fence only\","
            "\"adapter\":%s,\"vendor_id\":%u,\"device_id\":%u,\"software\":true,"
            "\"ROVs_supported\":%s,\"resource_binding_tier\":%u,\"completed_fence\":1,"
            "\"d3d12_module\":%s,\"dxgi_module\":%s,\"GS_started\":false,"
            "\"guest_CPU_started\":false,\"physical_GPU_AV_FPS_or_game_acceptance\":false,"
            "\"goal_complete\":false}\n", name.c_str(), description.VendorId, description.DeviceId,
            options.ROVsSupported ? "true" : "false", unsigned(options.ResourceBindingTier),
            loaded_module_path(L"d3d12.dll").c_str(), loaded_module_path(L"dxgi.dll").c_str());
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "WINDOWS_DEVICE_PROBE_FAILED: %s\n", error.what()); return 1;
    }
}
