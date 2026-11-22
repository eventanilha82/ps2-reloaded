// SPDX-License-Identifier: GPL-3.0-or-later
#include "RuntimeBridge.h"
#include "../AotSession.h"
#include "../NativeDevice.h"
#include "ps2/system.hpp"
#include "CommandDigest.h"
#ifndef PS2_RELOADED_GS_NATIVE
#include "HostGPU.h"
#include "../GSDeviceWGPU.h"
#endif
#include "Services.h"
#include "GS/Renderers/Common/GSDevice.h"
#include "gpu_scale.hpp"
#include "presentation_state.hpp"
#include "ps2/state.hpp"
#include "imgui.h"
#ifdef PS2_RELOADED_GS_D3D12
#include "GS/Renderers/DX12/GSDevice12.h"
#include "GS/Renderers/DX11/D3D.h"
#endif
#include <algorithm>
#include <cstring>
#include <atomic>
#include <limits>
#include <memory>
#include <stdexcept>

namespace ps2::gs::native_backend {
namespace {
struct Runtime {
    ImGuiContext* ui = nullptr;
#ifndef PS2_RELOADED_GS_NATIVE
    std::unique_ptr<gswgpu::host::Device> gpu;
    std::unique_ptr<gswgpu::Context> context;
    std::unique_ptr<gswgpu::host::Surface> surface;
#else
    bool attached = false, surface_active = false, stopping = false;
#endif
    std::unique_ptr<gswgpu::AotSession> session;
    std::unique_ptr<CommandDigest> trace;
    std::uint64_t last_frame = UINT64_MAX;

    ~Runtime() {
        // Same owner/lifetime contract as AotSession. The window adapter drains
        // and closes on the renderer before SDL/AppKit teardown.
        if (session) { session->close(); session.reset(); }
#ifndef PS2_RELOADED_GS_NATIVE
        if (context) context->presentation = nullptr;
        surface.reset();
#endif
        if (ui) { ImGui::EndFrame(); ImGui::DestroyContext(ui); }
        release_gs_host_memory();
#ifndef PS2_RELOADED_GS_NATIVE
        context.reset(); gpu.reset();
#endif
    }
#ifndef PS2_RELOADED_GS_NATIVE
    GSDeviceWGPU& device() { return *static_cast<GSDeviceWGPU*>(g_gs_device.get()); }
#else
    void update_surface() {
#ifdef PS2_RELOADED_GS_METAL
        const bool available = attached && !stopping;
#else
        const bool available = attached && !stopping && ps2::host::presentation_available();
#endif
        if (available == surface_active) return;
        if (available) {
            if (!g_gs_device->UpdateWindow()) throw std::runtime_error("Native GS window update failed");
        } else {
            // Explicit stop detaches while the main thread still pumps AppKit.
            // Temporary Metal suspension is handled by its BeginPresent gate.
            g_gs_device->DestroySurface();
        }
        surface_active = available;
    }
#endif
};
std::unique_ptr<Runtime> runtime;
std::atomic<std::uint64_t> primitive_total{0};
std::atomic<bool> gpu_timing{false};
void sample_gpu_time() {
    // Present may already have drained the original counter through OnGPUPresent.
    // Collect only its remainder, including work submitted without a surface.
    // This does not flush or wait for GPU work.
    if (gpu_timing.load(std::memory_order_relaxed))
        host_gpu_time.fetch_add(g_gs_device->GetAndResetAccumulatedGPUTime(), std::memory_order_relaxed);
}
Runtime& get() {
    if (!runtime) init();
    runtime->session->statistics(); // Check ownership before changing host metadata.
    return *runtime;
}
void count(Runtime& r) { primitive_total.store(r.session->statistics().primitives, std::memory_order_relaxed); }
void check(const Runtime& r) {
#ifdef PS2_RELOADED_GS_NATIVE
    if (host_errors) throw std::runtime_error("GS host reported an error");
#else
    if (host_errors || (r.surface && r.surface->errors)) throw std::runtime_error("GS host reported an error");
#endif
}
}
void init() {
    if (runtime) { runtime->session->statistics(); return; }
    std::uint32_t scale;
    if (!ps2::host::scale::parse(std::getenv("PS2_SCALE"), scale)) throw std::invalid_argument("GS internal scale must be 1..8");
    if (ImGui::GetCurrentContext()) throw std::logic_error("GS runtime requires exclusive host ImGui ownership");
    auto created = std::make_unique<Runtime>();
    created->ui = ImGui::CreateContext(); auto& io = ImGui::GetIO(); io.IniFilename = nullptr;
    io.DisplaySize = ImVec2(640, 480); io.DeltaTime = 1.f / 60;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures; io.Fonts->AddFontDefault(); ImGui::NewFrame();
#ifdef PS2_RELOADED_GS_NATIVE
    const char* resources = std::getenv("PS2_GS_RESOURCES");
    if (resources && !*resources) throw std::invalid_argument("GS resource directory is empty");
    EmuFolders::Resources = resources ? resources : PS2_RELOADED_GS_NATIVE_RESOURCES;
#ifdef PS2_RELOADED_GS_D3D12
    std::optional<LUID> requested_warp;
    if (const char* adapter = std::getenv("PS2_GS_ADAPTER")) {
        auto factory = D3D::CreateFactory(false);
        if (!factory || !*adapter) throw std::invalid_argument("Invalid D3D12 adapter selection");
        const auto names = D3D::GetAdapterInfo(factory.get());
        if (std::strcmp(adapter, "warp") == 0) {
            wil::com_ptr_nothrow<IDXGIAdapter1> warp; DXGI_ADAPTER_DESC1 expected{};
            if (FAILED(factory->EnumWarpAdapter(IID_PPV_ARGS(warp.put()))) || FAILED(warp->GetDesc1(&expected)))
                throw std::runtime_error("D3D12 WARP adapter is unavailable");
            requested_warp = expected.AdapterLuid;
            GSConfig.Adapter.clear();
            for (const auto& info : names) {
                auto named = D3D::GetAdapterByName(factory.get(), info.name); DXGI_ADAPTER_DESC1 actual{};
                if (named && SUCCEEDED(named->GetDesc1(&actual)) && (actual.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
                    && actual.AdapterLuid.LowPart == expected.AdapterLuid.LowPart && actual.AdapterLuid.HighPart == expected.AdapterLuid.HighPart) {
                    GSConfig.Adapter = info.name; break;
                }
            }
            if (GSConfig.Adapter.empty()) throw std::runtime_error("Original GS names contain no WARP adapter");
        } else {
            if (std::none_of(names.begin(), names.end(), [adapter](const auto& info) { return info.name == adapter; }))
                throw std::invalid_argument("D3D12 adapter name is unavailable");
            GSConfig.Adapter = adapter;
        }
    }
#endif
    created->session = std::make_unique<gswgpu::AotSession>(nullptr, gswgpu::native_api, scale);
#ifdef PS2_RELOADED_GS_D3D12
    auto& device = *GSDevice12::GetInstance(); DXGI_ADAPTER_DESC1 adapter{};
    if (FAILED(device.GetAdapter()->GetDesc1(&adapter))) throw std::runtime_error("D3D12 adapter identity unavailable");
    const auto luid = device.GetDevice()->GetAdapterLuid();
    if (luid.LowPart != adapter.AdapterLuid.LowPart || luid.HighPart != adapter.AdapterLuid.HighPart)
        throw std::runtime_error("D3D12 device/adapter identity mismatch");
    if (requested_warp && (!(adapter.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
        || luid.LowPart != requested_warp->LowPart || luid.HighPart != requested_warp->HighPart))
        throw std::runtime_error("D3D12 device does not match the requested WARP LUID");
    std::fprintf(stderr, "[GS/direct3d12-adapter] flags=%u adapter_luid=%08x:%08x device_luid=%08x:%08x\n",
        adapter.Flags, u32(adapter.AdapterLuid.HighPart), u32(adapter.AdapterLuid.LowPart), u32(luid.HighPart), u32(luid.LowPart));
#endif
#else
    created->gpu = std::make_unique<gswgpu::host::Device>();
    created->context = std::make_unique<gswgpu::Context>(created->gpu->instance, created->gpu->adapter, created->gpu->device);
    created->session = std::make_unique<gswgpu::AotSession>(created->context.get(), RenderAPI::Metal, scale);
#endif
    if (std::getenv("PS2_GS_TRACE_COMMANDS")) created->trace = std::make_unique<CommandDigest>();
    host_gpu_time.store(0, std::memory_order_relaxed);
    gpu_timing.store(g_gs_device->SetGPUTimingEnabled(true), std::memory_order_relaxed);
    runtime = std::move(created); primitive_total = 0;
    std::fprintf(stderr, "[GS/%s] experimental AOT host ready; original GS, guest CPU=WebRecomp AOT; GPU command timing %s\n",
        backend_name(), gpu_timing_available() ? "available" : "unavailable");
    std::fprintf(stderr, "[gpu] internal scale: requested=%u effective=%u backend=GS/%s\n", scale, scale, backend_name());
}
void wait() { if (runtime) { auto& r = get(); r.session->wait(); sample_gpu_time(); count(r); check(r); } }
void release_owner() { get().session->releaseOwner(); }
void claim_owner() {
    if (!runtime) throw std::logic_error("GS runtime not initialized before owner handoff");
    runtime->session->claimOwner();
}
void reset(bool hard) {
    auto& r = get(); if (r.trace) r.trace->reset(hard);
    r.session->reset(hard); r.last_frame = UINT64_MAX; count(r);
}
void gif_reset() { auto& r = get(); if (r.trace) r.trace->gif_reset(); r.session->resetGif(); }
void transfer(int path, const std::uint8_t* data, std::uint32_t qwords) {
    auto& r = get(); if (r.trace) r.trace->transfer(path, data, qwords);
    r.session->transfer(path, {data, std::size_t(qwords) * 16}); count(r);
}
void read_fifo(std::uint8_t* data, std::uint32_t qwords) {
    auto& r = get(); if (r.trace) r.trace->fifo_request(qwords);
    r.session->readFifo({data, std::size_t(qwords) * 16});
    if (r.trace) r.trace->fifo_result(data, qwords); count(r);
}
void frame(const Registers& regs) {
    auto& r = get(); if (regs.frame == r.last_frame) return;
#ifdef PS2_RELOADED_GS_NATIVE
    r.update_surface();
#endif
    if (r.trace) r.trace->frame(regs);
    r.session->frame({regs.values, regs.frame, regs.field}); r.last_frame = regs.frame; sample_gpu_time(); count(r); check(r);
}
bool display(std::vector<std::uint32_t>& pixels, std::uint32_t& width, std::uint32_t& height) {
    auto& r = get(); return r.session->download(pixels, width, height);
}
void state(ps2::state::Stream& stream) {
    auto& r = get();
#if defined(PS2_RELOADED_GS_METAL)
    stream.tag("GSMETAL1");
#elif defined(PS2_RELOADED_GS_VULKAN)
    stream.tag("GSVULK1");
#elif defined(PS2_RELOADED_GS_D3D12)
    stream.tag("GSD3D121");
#else
    stream.tag("GSWGPU1");
#endif
    auto payload = stream.saving() ? r.session->save() : std::vector<std::uint8_t>{};
    std::uint32_t size = payload.size(); auto last_frame = r.last_frame;
    stream.pod(size); stream.pod(last_frame);
    if (size < 268 || size > gswgpu::AotSession::maxSnapshotBytes) throw std::runtime_error("GS AOT state section length is invalid");
    if (stream.loading()) payload.resize(size);
    stream.bytes(payload.data(), payload.size());
    if (stream.loading()) { r.session->load(payload); r.last_frame = last_frame; }
    count(r);
}
std::uint64_t primitives() { return primitive_total.load(std::memory_order_relaxed); }
void stats() {
    if (!runtime) return;
    auto& r = get(); sample_gpu_time(); count(r); const auto s = r.session->statistics();
    if (r.trace) r.trace->report();
#ifdef PS2_RELOADED_GS_NATIVE
    std::fprintf(stderr, "[GS/%s] frames=%llu qwords=%llu primitives=%llu host_errors=%u\n",
        backend_name(), (unsigned long long)s.frames, (unsigned long long)s.qwords,
        (unsigned long long)s.primitives, host_errors);
#else
    std::fprintf(stderr, "[GS/wgpu] frames=%llu qwords=%llu primitives=%llu draws=%llu copies=%llu pipelines=%llu host_errors=%u\n",
        (unsigned long long)s.frames, (unsigned long long)s.qwords, (unsigned long long)s.primitives,
        (unsigned long long)r.device().draw_calls, (unsigned long long)r.device().feedback_copies,
        (unsigned long long)r.device().pipeline_creations, host_errors);
    std::fprintf(stderr, "[GS/wgpu] textures=%llu samplers=%llu hardware_passes=%llu upload_submissions=%llu\n",
        (unsigned long long)r.device().texture_creations, (unsigned long long)r.device().sampler_creations,
        (unsigned long long)r.device().hardware_passes, (unsigned long long)r.device().UploadStatistics().submissions);
    if (r.surface) std::fprintf(stderr, "[GS/wgpu] presented=%llu acquired=%llu suspended=%llu skipped=%llu surface_errors=%llu\n",
        (unsigned long long)r.device().presented_frames, (unsigned long long)r.surface->acquired,
        (unsigned long long)r.surface->suspended, (unsigned long long)r.surface->skipped, (unsigned long long)r.surface->errors);
#endif
    std::fprintf(stderr, "[GS/gpu-timing] available=%u completed_command_ms=%.6f asynchronous=1\n",
        gpu_timing_available() ? 1u : 0u, gpu_busy_ms());
    check(r);
}
void shutdown() {
    if (!runtime) return;
    wait(); stats(); runtime.reset(); gpu_timing.store(false, std::memory_order_relaxed);
    std::fputs("[host-lifecycle] GS and surface destroyed on owner\n", stderr);
}
void report_exit(int result) {
    if (runtime) throw std::logic_error("GS completion reported before owner shutdown");
    std::fprintf(stderr, "[aot] vu1_interpreted_calls=%llu\n", (unsigned long long)ps2::vu1_interpreted_calls());
    std::fprintf(stderr, "EXPLICIT_STOP: AOT GS/%s returned result=%d\n", backend_name(), result);
}
bool attach_window(int kind, void* display, std::uint64_t window, void* layer, std::uint32_t width, std::uint32_t height) {
#if defined(PS2_RELOADED_GS_VULKAN)
    // Vulkan's instance/device/queue selection requires the real window at
    // first creation. A live surfaceless device cannot become a WSI device.
    if (runtime) throw std::logic_error("Vulkan window must precede GS initialization");
    if (!width || !height) throw std::logic_error("Invalid native GS window extent");
    ps2::WindowTarget target;
    target.kind = static_cast<ps2::WindowTarget::Kind>(kind);
    target.display = display; target.window = window; target.surface = layer;
    target.width = width; target.height = height;
    if (!set_gs_window(target)) throw std::invalid_argument("Unsupported native GS window target");
    auto& r = get(); // Original GSDeviceVK::Create now sees the initial WindowInfo.
    r.attached = true;
    r.surface_active = true;
    return true;
#else
    auto& r = get();
#ifdef PS2_RELOADED_GS_NATIVE
    if (r.attached || !width || !height) throw std::logic_error("Invalid native GS window attachment");
    ps2::WindowTarget target;
    target.kind = static_cast<ps2::WindowTarget::Kind>(kind);
    target.display = display; target.window = window; target.surface = layer;
    target.width = width; target.height = height;
    if (!set_gs_window(target)) throw std::invalid_argument("Unsupported native GS window target");
    r.attached = true; r.update_surface(); return true;
#else
    if (kind != int(ps2::WindowTarget::Metal)) return false;
    if (r.surface) throw std::logic_error("GS window already attached");
    auto surface = std::make_unique<gswgpu::host::Surface>(*r.gpu, layer, width, height);
    set_gs_window(layer, width, height, 1.f); r.context->presentation = surface.get(); r.surface = std::move(surface);
    if (!r.device().UpdateWindow()) throw std::runtime_error("GS window update failed");
    r.device().ResizeWindow(width, height, 1.f); return true;
#endif
#endif
}
void resize_window(std::uint32_t width, std::uint32_t height) {
#ifdef PS2_RELOADED_GS_NATIVE
    auto& r = get(); resize_gs_window(width, height);
    r.update_surface(); g_gs_device->ResizeWindow(width, height, 1.f);
#else
    auto& r = get(); if (r.surface) r.surface->resize(width, height); r.device().ResizeWindow(width, height, 1.f);
#endif
}
void stop_presentation() {
#ifdef PS2_RELOADED_GS_NATIVE
    auto& r = get(); r.stopping = true; r.update_surface();
#else
    auto& r = get(); if (r.surface) r.surface->stop();
#endif
}
const char* backend_name() {
#if defined(PS2_RELOADED_GS_METAL)
    return "metal";
#elif defined(PS2_RELOADED_GS_VULKAN)
    return "vulkan";
#elif defined(PS2_RELOADED_GS_D3D12)
    return "direct3d12";
#else
    return "wgpu";
#endif
}
bool gpu_timing_available() { return gpu_timing.load(std::memory_order_relaxed); }
double gpu_busy_ms() { return host_gpu_time.load(std::memory_order_relaxed); }
}
