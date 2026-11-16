// SPDX-License-Identifier: GPL-3.0-or-later
#include "RuntimeBridge.h"
#include "../AotSession.h"
#include "CommandDigest.h"
#include "HostGPU.h"
#include "Services.h"
#include "gpu_scale.hpp"
#include "ps2/state.hpp"
#include "imgui.h"
#include <atomic>
#include <limits>
#include <memory>
#include <stdexcept>

namespace ps2::gs::native_backend {
namespace {
struct Runtime {
    ImGuiContext* ui = nullptr;
    std::unique_ptr<gswgpu::host::Device> gpu;
    std::unique_ptr<gswgpu::Context> context;
    std::unique_ptr<gswgpu::host::Surface> surface;
    std::unique_ptr<gswgpu::AotSession> session;
    std::unique_ptr<CommandDigest> trace;
    std::uint64_t last_frame = UINT64_MAX;

    ~Runtime() {
        // Same owner/lifetime contract as AotSession. The window adapter drains
        // and closes on the renderer before SDL/AppKit teardown.
        if (session) { session->close(); session.reset(); }
        if (context) context->presentation = nullptr;
        surface.reset();
        if (ui) { ImGui::EndFrame(); ImGui::DestroyContext(ui); }
        release_gs_host_memory(); context.reset(); gpu.reset();
    }
    GSDeviceWGPU& device() { return *static_cast<GSDeviceWGPU*>(g_gs_device.get()); }
};
std::unique_ptr<Runtime> runtime;
std::atomic<std::uint64_t> primitive_total{0};
Runtime& get() {
    if (!runtime) init();
    runtime->session->statistics(); // Check ownership before changing host metadata.
    return *runtime;
}
void count(Runtime& r) { primitive_total.store(r.session->statistics().primitives, std::memory_order_relaxed); }
void check(const Runtime& r) {
    if (host_errors || (r.surface && r.surface->errors)) throw std::runtime_error("GS host reported an error");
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
    created->gpu = std::make_unique<gswgpu::host::Device>();
    created->context = std::make_unique<gswgpu::Context>(created->gpu->instance, created->gpu->adapter, created->gpu->device);
    created->session = std::make_unique<gswgpu::AotSession>(*created->context, RenderAPI::Metal, scale);
    if (std::getenv("PS2_GS_TRACE_COMMANDS")) created->trace = std::make_unique<CommandDigest>();
    runtime = std::move(created); primitive_total = 0;
    std::fprintf(stderr, "[GS/wgpu] experimental AOT host ready; original GS, guest CPU=WebRecomp AOT; GPU timing unavailable\n");
    std::fprintf(stderr, "[gpu] internal scale: requested=%u effective=%u backend=GS/wgpu\n", scale, scale);
}
void wait() { if (runtime) { auto& r = get(); r.session->wait(); count(r); check(r); } }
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
    if (r.trace) r.trace->frame(regs);
    r.session->frame({regs.values, regs.frame, regs.field}); r.last_frame = regs.frame; count(r); check(r);
}
bool display(std::vector<std::uint32_t>& pixels, std::uint32_t& width, std::uint32_t& height) {
    auto& r = get(); return r.session->download(pixels, width, height);
}
void state(ps2::state::Stream& stream) {
    auto& r = get(); stream.tag("GSWGPU1");
    auto payload = stream.saving() ? r.session->save() : std::vector<std::uint8_t>{};
    std::uint32_t size = payload.size(); auto last_frame = r.last_frame;
    stream.pod(size); stream.pod(last_frame);
    if (size < 268 || size > (16u << 20) + 268) throw std::runtime_error("GS AOT state section length is invalid");
    if (stream.loading()) payload.resize(size);
    stream.bytes(payload.data(), payload.size());
    if (stream.loading()) { r.session->load(payload); r.last_frame = last_frame; }
    count(r);
}
std::uint64_t primitives() { return primitive_total.load(std::memory_order_relaxed); }
void stats() {
    if (!runtime) return;
    auto& r = get(); count(r); const auto s = r.session->statistics();
    if (r.trace) r.trace->report();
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
    check(r);
}
void shutdown() {
    if (!runtime) return;
    wait(); stats(); runtime.reset();
    std::fputs("[host-lifecycle] GS and surface destroyed on owner\n", stderr);
}
bool attach_window(void* layer, std::uint32_t width, std::uint32_t height) {
    auto& r = get();
    if (r.surface) throw std::logic_error("GS window already attached");
    auto surface = std::make_unique<gswgpu::host::Surface>(*r.gpu, layer, width, height);
    set_gs_window(layer, width, height, 1.f); r.context->presentation = surface.get(); r.surface = std::move(surface);
    if (!r.device().UpdateWindow()) throw std::runtime_error("GS window update failed");
    r.device().ResizeWindow(width, height, 1.f); return true;
}
void resize_window(std::uint32_t width, std::uint32_t height) {
    auto& r = get(); if (r.surface) r.surface->resize(width, height); r.device().ResizeWindow(width, height, 1.f);
}
void stop_presentation() { auto& r = get(); if (r.surface) r.surface->stop(); }
double gpu_busy_ms() { return 0; } // Unsupported timing is reported explicitly by the SDL host.
}
