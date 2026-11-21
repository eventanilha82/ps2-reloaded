// SPDX-License-Identifier: GPL-3.0-or-later
// Own shared GIF/physical-plane checks on the selected original native device.
// No commercial input, emulated CPU, window, audio or FPS measurement.
#include "AotSession.h"
#include "NativeDevice.h"
#include "GS/GSXXH.h"
#ifdef PS2_RELOADED_GS_D3D12
#include "GS/Renderers/DX12/GSDevice12.h"
#include "GS/Renderers/DX11/D3D.h"
#include "common/StringUtil.h"
#else
#include "GS/Renderers/Vulkan/GSDeviceVK.h"
#endif
#include "GS/Renderers/Common/GSTexture.h"
#include "GS/Renderers/Common/GSRenderer.h"
#include "GS/Renderers/HW/GSTextureCache.h"
#include "imgui.h"
#include "common/Console.h"
#include <bit>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <stdexcept>
#include <string_view>
#ifndef _WIN32
#include <sys/resource.h>
#endif

extern unsigned host_errors;
void release_gs_host_memory();
namespace {
#ifdef PS2_RELOADED_GS_D3D12
constexpr bool has_stencil() { return true; }
constexpr const char* state_magic = "PS2D1201";
#else
bool has_stencil() { return gswgpu::vulkan::snapshot_flags() == 0; }
constexpr const char* state_magic = "PS2VUL01";
#endif
unsigned checks = 0;
void require(bool value, const char* name) {
    ++checks;
    std::printf("CASE %s ok=%u\n", name, value ? 1u : 0u);
    if (!value) throw std::runtime_error(name);
}
template<class Function> void rejected(const char* name, Function function) {
    bool caught = false;
    try { function(); } catch (const std::exception&) { caught = true; }
    require(caught, name);
}
struct UI {
    UI() {
        ImGui::CreateContext(); auto& io = ImGui::GetIO(); io.IniFilename = nullptr;
        io.DisplaySize = ImVec2(640, 480); io.DeltaTime = 1.f / 60;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
        io.Fonts->AddFontDefault(); ImGui::NewFrame();
    }
    ~UI() { ImGui::EndFrame(); ImGui::DestroyContext(); }
};
struct alignas(16) Qword { u64 lo, hi; };
using Packet = std::vector<Qword>;
using Register = std::pair<u8, u64>;
Packet ad(std::initializer_list<Register> values) {
    Packet result{{u64(values.size()) | (1ULL << 15) | (1ULL << 60), GIF_REG_A_D}};
    for (const auto& [reg, value] : values) result.push_back({value, reg});
    return result;
}
void send(gswgpu::AotSession& session, const Packet& packet) {
    session.transfer(3, {reinterpret_cast<const u8*>(packet.data()), packet.size() * sizeof(Qword)});
}
void draw(gswgpu::AotSession& session, u32 color, bool depth = false) {
    const u64 z = depth ? 0x7f123400ULL << 32 : 0;
    send(session, ad({{GIF_A_D_REG_PRMODECONT, 1}, {GIF_A_D_REG_FRAME_1, 1ULL << 16},
        {GIF_A_D_REG_ZBUF_1, depth ? 64ULL : 1ULL << 32}, {GIF_A_D_REG_XYOFFSET_1, 0},
        {GIF_A_D_REG_SCISSOR_1, (63ULL << 16) | (63ULL << 48)},
        {GIF_A_D_REG_TEST_1, 0x30000}, {GIF_A_D_REG_COLCLAMP, 1}, {GIF_A_D_REG_PRIM, 3},
        {GIF_A_D_REG_RGBAQ, u64(color) | (0x3f800000ULL << 32)},
        {GIF_A_D_REG_XYZ2, z}, {GIF_A_D_REG_XYZ2, z | (128ULL * 16)}, {GIF_A_D_REG_XYZ2, z | ((128ULL * 16) << 16)}}));
}
std::vector<u32> pixels(gswgpu::AotSession& session) {
    send(session, ad({{GIF_A_D_REG_BITBLTBUF, 1ULL << 16}, {GIF_A_D_REG_TRXPOS, 0},
        {GIF_A_D_REG_TRXREG, 64ULL | (64ULL << 32)}, {GIF_A_D_REG_TRXDIR, 1}}));
    std::vector<u32> result(64 * 64);
    session.readFifo({reinterpret_cast<u8*>(result.data()), result.size() * sizeof(u32)});
    return result;
}
void solid(gswgpu::AotSession& session, u32 color, const char* name) {
    const auto data = pixels(session);
    require(std::all_of(data.begin(), data.end(), [=](u32 value) { return value == color; }), name);
}
void physical_planes() {
    constexpr unsigned width = 13, height = 7;
    auto texture = std::unique_ptr<GSTexture>(g_gs_device->CreateDepthStencil(width, height, false));
    require(bool(texture), "depth_stencil_allocation");
    const bool stencil = has_stencil();
    std::vector<u8> planes(width * height * 5);
    for (unsigned i = 0; i < width * height; ++i) {
        const float depth = float(i + 1) / 128.f;
        std::memcpy(planes.data() + i * 4, &depth, 4);
        planes[width * height * 4 + i] = stencil ? u8(i * 17 + 3) : 0;
    }
    gswgpu::native_device::write_depth(*texture, planes);
    require(gswgpu::native_device::read_depth(*texture) == planes, stencil ? "float32_stencil8_nonuniform_bits" : "float32_absent_stencil_slots");
    g_gs_device->ClearDepth(texture.get(), 0.375f);
    auto cleared = gswgpu::native_device::read_depth(*texture);
    bool same = cleared.size() == planes.size();
    for (unsigned i = 0; i < width * height && same; ++i) {
        float value; std::memcpy(&value, cleared.data() + i * 4, 4);
        same = std::bit_cast<u32>(value) == std::bit_cast<u32>(0.375f) && cleared[width * height * 4 + i] == planes[width * height * 4 + i];
    }
    require(same, "pending_depth_clear_preserves_stencil");
    rejected("truncated_plane_upload", [&] { gswgpu::native_device::write_depth(*texture, std::span(planes).first(planes.size() - 1)); });
    gswgpu::native_device::write_depth(*texture, planes);
    require(gswgpu::native_device::read_depth(*texture) == planes, "plane_recovery_after_rejection");
    if (!stencil) {
        auto bad = planes; bad.back() = 1;
        rejected("absent_stencil_nonzero_rejected", [&] { gswgpu::native_device::write_depth(*texture, bad); });
        require(gswgpu::native_device::read_depth(*texture) == planes, "absent_stencil_rejection_preserves_pixels");
    }
    texture.reset();
}
using DepthPlanes = std::vector<std::vector<u8>>;
DepthPlanes cached_depth(unsigned seed, bool writing) {
    DepthPlanes result;
    for (const auto* target : g_texture_cache->GetSnapshotTargets()) {
        if (!target->m_type) continue;
        auto& texture = *target->m_texture;
        if (!writing) { result.push_back(gswgpu::native_device::read_depth(texture)); continue; }
        const std::size_t pixels = std::size_t(texture.GetWidth()) * texture.GetHeight();
        std::vector<u8> data(pixels * 5);
        for (std::size_t i = 0; i < pixels; ++i) {
            const float depth = float((i + seed) % 113 + 1) / 128.f;
            std::memcpy(data.data() + i * 4, &depth, 4);
            data[pixels * 4 + i] = has_stencil() ? u8(i * 7 + seed) : 0;
        }
        gswgpu::native_device::write_depth(texture, data); result.push_back(std::move(data));
    }
    return result;
}

void checksum(std::vector<u8>& state) {
    const u64 value = XXH3_64bits(state.data(), state.size() - 8);
    for (unsigned i = 0; i < 8; ++i) state[state.size() - 8 + i] = u8(value >> (i * 8));
}
#include "frame_history.inc"
void session_checks(unsigned scale, bool disable_fetch = false) {
    struct Restore { bool old; ~Restore() { GSConfig.DisableFramebufferFetch = old; } } restore{GSConfig.DisableFramebufferFetch};
    GSConfig.DisableFramebufferFetch = disable_fetch;
    gswgpu::AotSession session(nullptr, gswgpu::native_api, scale);
    session.reset(true);
#ifdef PS2_RELOADED_GS_D3D12
    DXGI_ADAPTER_DESC1 adapter{};
    auto& native = *GSDevice12::GetInstance();
    const HRESULT description_status = native.GetAdapter()->GetDesc1(&adapter);
    const auto device_luid = native.GetDevice()->GetAdapterLuid();
    std::fprintf(stderr, "D3D12_ADAPTER requested=%s desc_hr=%08x name=%s flags=%u vendor=%u device=%u adapter_luid=%08x:%08x device_luid=%08x:%08x\n",
        GSConfig.Adapter.c_str(), u32(description_status), StringUtil::WideStringToUTF8String(adapter.Description).c_str(),
        adapter.Flags, adapter.VendorId, adapter.DeviceId, u32(adapter.AdapterLuid.HighPart), u32(adapter.AdapterLuid.LowPart),
        u32(device_luid.HighPart), u32(device_luid.LowPart));
    const auto factory = D3D::CreateFactory(false);
    wil::com_ptr_nothrow<IDXGIAdapter1> warp;
    const HRESULT warp_status = factory ? factory->EnumWarpAdapter(IID_PPV_ARGS(warp.put())) : E_FAIL;
    DXGI_ADAPTER_DESC1 warp_description{};
    const HRESULT warp_description_status = warp ? warp->GetDesc1(&warp_description) : E_FAIL;
    std::fprintf(stderr, "D3D12_WARP enum_hr=%08x desc_hr=%08x name=%s flags=%u luid=%08x:%08x\n",
        u32(warp_status), u32(warp_description_status), StringUtil::WideStringToUTF8String(warp_description.Description).c_str(),
        warp_description.Flags, u32(warp_description.AdapterLuid.HighPart), u32(warp_description.AdapterLuid.LowPart));
    for (UINT index = 0; factory && index < 64; ++index) {
        wil::com_ptr_nothrow<IDXGIAdapter1> enumerated;
        const HRESULT status = factory->EnumAdapters1(index, enumerated.put());
        if (status == DXGI_ERROR_NOT_FOUND) break;
        DXGI_ADAPTER_DESC1 info{};
        const HRESULT info_status = SUCCEEDED(status) ? enumerated->GetDesc1(&info) : status;
        std::fprintf(stderr, "D3D12_ENUM index=%u enum_hr=%08x desc_hr=%08x name=%s flags=%u luid=%08x:%08x\n",
            index, u32(status), u32(info_status), StringUtil::WideStringToUTF8String(info.Description).c_str(),
            info.Flags, u32(info.AdapterLuid.HighPart), u32(info.AdapterLuid.LowPart));
        if (FAILED(status)) break;
    }
    require(SUCCEEDED(description_status) &&
        (adapter.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0, "explicit_software_WARP_adapter");
    std::printf("D3D12_DEVICE vendor=%u device=%u software=1 scale=%u stencil=1 disable_fetch=%u\n",
        adapter.VendorId, adapter.DeviceId, scale, disable_fetch);
#else
    const auto& properties = GSDeviceVK::GetInstance()->GetDeviceProperties();
    std::printf("VULKAN_DEVICE name=%s vendor=%u device=%u type=%u driver=%u api=%u scale=%u stencil=%u disable_fetch=%u\n",
        properties.deviceName, properties.vendorID, properties.deviceID, unsigned(properties.deviceType),
        properties.driverVersion, properties.apiVersion, scale, has_stencil(), disable_fetch);
#endif
    physical_planes();
    constexpr u32 a = 0x80553311, b = 0x80cc8844;
    draw(session, a, true); solid(session, a, "original_GS_draw_FIFO_literal");
    const auto expected_depth = cached_depth(3, true);
    require(!expected_depth.empty(), "original_GS_cache_has_depth_target");
    require(cached_depth(0, false) == expected_depth, "cached_depth_stencil_matches_own_nonuniform_planes");
    const auto saved = session.save();
    require(saved.size() > 268 && std::string_view(reinterpret_cast<const char*>(saved.data()), 8) == state_magic && saved[8] == 5,
        "native_state_backend_and_full_target_format");
    draw(session, b, true); solid(session, b, "changed_input_changes_pixels");
    require(cached_depth(41, true) != expected_depth, "changed_cached_depth_planes_detected");
    session.load(saved); solid(session, a, "full_target_snapshot_restores_draw");
    require(cached_depth(0, false) == expected_depth, "envelope_restores_cached_depth_stencil_bits_and_order");
    auto corrupted = saved; corrupted.back() ^= 1;
    rejected("checksum_rejected", [&] { session.load(corrupted); });
    auto foreign = saved; std::memcpy(foreign.data(), "PS2MTL01", 8); checksum(foreign);
    rejected("Metal_backend_rejected_with_valid_checksum", [&] { session.load(foreign); });
    auto wrong_layout = saved; wrong_layout[76] ^= 1; checksum(wrong_layout);
    rejected("native_layout_rejected_with_valid_checksum", [&] { session.load(wrong_layout); });
    auto partial = saved; partial[8] = 2; checksum(partial);
    rejected("incomplete_native_envelope_rejected", [&] { session.load(partial); });
    solid(session, a, "rejected_states_preserve_live_pixels");
    require(cached_depth(0, false) == expected_depth, "rejected_envelopes_preserve_cached_depth_stencil");
    frame_history_fixture::checks(session);
    session.wait();
}
}
int main(int argc, char** argv) {
    try {
#ifdef _WIN32
        SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
        GSConfig.Adapter = "Microsoft Basic Render Driver";
#else
        const rlimit no_core{0, 0}; setrlimit(RLIMIT_CORE, &no_core);
#endif
        if (argc != 2) throw std::invalid_argument("usage: ps2_reloaded_gs_vulkan_checks ORIGINAL_RESOURCE_DIRECTORY");
        Log::SetConsoleOutputLevel(LOGLEVEL_INFO);
        EmuFolders::Resources = argv[1];
        EmuFolders::Cache = "cache";
        std::filesystem::create_directories(EmuFolders::Cache);
        std::filesystem::create_directories("tmp");
        UI ui;
        rejected("wrong_native_API", [&] { gswgpu::AotSession wrong(nullptr, RenderAPI::Metal, 1); });
        rejected("zero_scale", [&] { gswgpu::AotSession wrong(nullptr, gswgpu::native_api, 0); });
        session_checks(1); session_checks(2); session_checks(1, true);
        require(host_errors == 0, "no_GS_host_errors");
        release_gs_host_memory();
#ifdef PS2_RELOADED_GS_D3D12
        std::printf("RESULT checks=%u failures=0 backend=GSDevice12 original_GS=1 guest_CPU=none\n", checks);
#else
        std::printf("RESULT checks=%u failures=0 backend=GSDeviceVK original_GS=1 guest_CPU=none\n", checks);
#endif
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FAIL %s\n", error.what());
        release_gs_host_memory(); return 1;
    }
}
