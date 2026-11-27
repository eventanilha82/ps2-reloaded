// SPDX-License-Identifier: GPL-3.0-or-later
// Own GIF, VRAM and state inputs; no game CPU, executable or assets.
#include "gs_wgpu/AotSession.h"
#ifndef PS2_RELOADED_GS_METAL
#include "ProbeContext.h"
#include "gs_wgpu/GSDeviceWGPU.h"
#endif
#include "GS/GS.h"
#include "GS/GSRegs.h"
#include "GS/GSXXH.h"
#include "GS/Renderers/HW/GSRendererHW.h"
#include "GS/Renderers/HW/GSTextureCache.h"
#include "GS/Renderers/HW/GSTextureReplacements.h"
#include "GS/Renderers/SW/GSVertexSW.h"
#include "GS/Renderers/Metal/GSMetalCPPAccessible.h"
#include "macos_autorelease.hpp"
#include "cpuinfo.h"
#include "imgui.h"
#include <functional>
#include <bit>
#include <cstring>
#include <set>
#include <string_view>
#include <atomic>
#include <chrono>
#include <stdexcept>
#include <thread>
#ifdef PS2_RELOADED_GS_METAL
#include "gs_wgpu/TargetState.h"
#include "gs_wgpu/PrimitiveState.h"
#include "gs_wgpu/MetalDevice.h"
void snapshot_test_clear_stencil(GSTexture& texture, std::uint8_t value);
#include <CoreFoundation/CFRunLoop.h>
#endif

extern unsigned host_errors, present_callbacks;
void release_gs_host_memory();
namespace {
unsigned checks = 0, failures = 0, cases = 0;
void require(bool ok, const char* name) {
    ++checks; ++cases; if (!ok) { ++failures; std::printf("FAIL %s\n", name); }
    std::printf("CASE %s ok=%u\n", name, ok ? 1u : 0u);
}
template<class T> void equal(const char* name, const std::vector<T>& actual, const std::vector<T>& expected) {
    if (actual.size() != expected.size()) throw std::runtime_error("Session fixture result size mismatch");
    std::size_t bad = 0; for (std::size_t i = 0; i < actual.size(); ++i) bad += actual[i] != expected[i];
    checks += actual.size(); failures += unsigned(bad); ++cases;
    std::printf("CASE %s values=%zu mismatches=%zu\n", name, actual.size(), bad);
}
template<class F> void rejected(const char* name, F call) {
    bool caught = false; try { call(); } catch (const std::exception&) { caught = true; }
    require(caught, name);
}
struct UI {
    UI() {
        ImGui::CreateContext(); auto& io = ImGui::GetIO(); io.IniFilename = nullptr;
        io.DisplaySize = ImVec2(640, 480); io.DeltaTime = 1.f / 60;
        io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures; io.Fonts->AddFontDefault(); ImGui::NewFrame();
    }
    ~UI() { ImGui::EndFrame(); ImGui::DestroyContext(); }
};
struct alignas(16) Qword { u64 lo, hi; };
static_assert(sizeof(Qword) == 16);
using Packet = std::vector<Qword>;
using Reg = std::pair<u8, u64>;
Packet ad(std::initializer_list<Reg> values) {
    Packet packet{{u64(values.size()) | (1ULL << 15) | (1ULL << 60), GIF_REG_A_D}};
    for (auto [reg, value] : values) packet.push_back({value, reg});
    return packet;
}
Packet draw(u32 color, unsigned right = 63, bool set_scissor = true) {
    auto packet = ad({{GIF_A_D_REG_PRMODECONT, 1}, {GIF_A_D_REG_FRAME_1, 1ULL << 16},
        {GIF_A_D_REG_ZBUF_1, 1ULL << 32}, {GIF_A_D_REG_XYOFFSET_1, 0},
        {GIF_A_D_REG_SCISSOR_1, (u64(right) << 16) | (63ULL << 48)},
        {GIF_A_D_REG_TEST_1, 0x30000}, {GIF_A_D_REG_COLCLAMP, 1}, {GIF_A_D_REG_PRIM, 3},
        {GIF_A_D_REG_RGBAQ, u64(color) | (0x3f800000ULL << 32)},
        {GIF_A_D_REG_XYZ2, 0}, {GIF_A_D_REG_XYZ2, 128ULL * 16}, {GIF_A_D_REG_XYZ2, (128ULL * 16) << 16}});
    if (!set_scissor) {
        std::erase_if(packet, [](const Qword& word) { return word.hi == GIF_A_D_REG_SCISSOR_1; });
        packet[0].lo = (packet[0].lo & ~0x7fffULL) | (packet.size() - 1);
    }
    return packet;
}
std::span<const u8> bytes(std::span<const Qword> data) {
    return {reinterpret_cast<const u8*>(data.data()), data.size_bytes()};
}
struct Subject {
    gswgpu::AotSession session;
    explicit Subject(gswgpu::Context* context, unsigned scale)
        : session(context, RenderAPI::Metal, scale) { session.reset(true); }
    void send(unsigned path, std::span<const Qword> data) { session.transfer(path, bytes(data)); }
    void reset() { session.reset(true); }
    auto save() { return session.save(); }
    void load(const std::vector<u8>& data) { session.load(data); }
    void frame(const gswgpu::AotSession::Frame& frame) { session.frame(frame); }
    std::vector<u32> fifo() {
        std::vector<u32> pixels(64 * 64);
        session.readFifo({reinterpret_cast<u8*>(pixels.data()), pixels.size() * 4}); return pixels;
    }
    std::vector<u32> display(u32& w, u32& h) {
        std::vector<u32> pixels; require(session.download(pixels, w, h), "session_display_available"); return pixels;
    }
};
// Independent reference: direct reused GS APIs, no AotSession transport,
// frame dedup, tagged snapshot codec or ownership implementation.
struct Metal {
    GSPrivRegSet registers{};
    Pcsx2Config::GSOptions old = GSConfig;
    struct State {
        GSPrivRegSet registers;
        std::vector<u8> raw;
        std::vector<GSTextureCache::TargetHeightElem> sizes;
    };
    explicit Metal(unsigned scale) {
        GSConfig.Renderer = GSRendererType::Metal; GSConfig.UpscaleMultiplier = float(scale);
        GSConfig.UserHacks_DisableRenderFixes = true; GSConfig.HWAA1 = true;
        GSConfig.SWExtraThreads = 0; GSConfig.EnableAudioCapture = false; GSConfig.EnableVideoCapture = false;
        g_gs_device.reset(MakeGSDeviceMTL());
        if (!g_gs_device->Create(GSVSyncMode::Disabled, false)) throw std::runtime_error("Metal session oracle creation failed");
        GSVertexSW::InitStatic(); g_gs_renderer = std::make_unique<GSRendererHW>();
        g_gs_renderer->SetRegsMem(reinterpret_cast<u8*>(&registers));
        g_gs_renderer->ResetPCRTC(); g_gs_renderer->UpdateRenderFixes(); reset();
    }
    ~Metal() {
        GSTextureReplacements::Shutdown(); g_gs_renderer->Destroy(); g_gs_renderer.reset();
        g_gs_device->Destroy(); g_gs_device.reset(); GSConfig = old;
    }
    void send(unsigned path, std::span<const Qword> data) {
        // Runtime path 1 streams through the GS path-1 ring entry Transfer<3>.
        switch (path) {
        case 1: g_gs_renderer->Transfer<3>(reinterpret_cast<const u8*>(data.data()), data.size()); break;
        case 2: g_gs_renderer->Transfer<1>(reinterpret_cast<const u8*>(data.data()), data.size()); break;
        case 3: g_gs_renderer->Transfer<2>(reinterpret_cast<const u8*>(data.data()), data.size()); break;
        default: throw std::logic_error("Bad own reference path");
        }
    }
    void reset() { g_gs_renderer->Reset(true); std::memset(g_gs_renderer->m_mem.m_vm8, 0, GSLocalMemory::m_vmsize); }
    State save() {
        g_gs_renderer->Flush(GSState::SAVESTATE); g_gs_renderer->ReadbackTextureCache();
        freezeData state{}; if (g_gs_renderer->Freeze(&state, true)) throw std::runtime_error("Metal Freeze size failed");
        State result{registers, std::vector<u8>(state.size), {}}; state.data = result.raw.data();
        if (g_gs_renderer->Freeze(&state, false)) throw std::runtime_error("Metal Freeze failed");
        // Match C44's retained native cache state without using its codec.
        result.sizes = g_texture_cache->GetTargetSizeHistory(); return result;
    }
    void load(const State& state) {
        registers = state.registers; auto raw = state.raw; freezeData data{int(raw.size()), raw.data()};
        g_gs_device->ClearCurrent(); if (g_gs_renderer->Defrost(&data)) throw std::runtime_error("Metal Defrost failed");
        g_texture_cache->SetTargetSizeHistory(state.sizes);
    }
    void frame(const gswgpu::AotSession::Frame& frame) {
        registers.PMODE.U64 = frame.registers[0]; registers.SMODE1.U64 = frame.registers[1];
        registers.SMODE2.U64 = frame.registers[2]; registers.SRFSH.U64 = frame.registers[3];
        registers.SYNCH1.U64 = frame.registers[4]; registers.SYNCH2.U64 = frame.registers[5]; registers.SYNCV.U64 = frame.registers[6];
        registers.DISP[0].DISPFB.U64 = frame.registers[7]; registers.DISP[0].DISPLAY.U64 = frame.registers[8];
        registers.DISP[1].DISPFB.U64 = frame.registers[9]; registers.DISP[1].DISPLAY.U64 = frame.registers[10];
        registers.EXTBUF.U64 = frame.registers[11]; registers.EXTDATA.U64 = frame.registers[12];
        registers.EXTWRITE.U64 = frame.registers[13]; registers.BGCOLOR.U64 = frame.registers[14];
        registers.CSR.U64 = frame.registers[15]; registers.IMR.U64 = frame.registers[16];
        registers.BUSDIR.U64 = frame.registers[17]; registers.SIGLBLID.U64 = frame.registers[18]; GSvsync(frame.field, true);
    }
    std::vector<u32> fifo() {
        std::vector<u32> pixels(64 * 64); auto* data = reinterpret_cast<u8*>(pixels.data());
        g_gs_renderer->InitReadFIFO(data, pixels.size() / 4); g_gs_renderer->ReadFIFO(data, pixels.size() / 4); return pixels;
    }
    std::vector<u32> display(u32& w, u32& h) {
        std::vector<u32> pixels; require(g_gs_renderer->SaveSnapshotToMemory(0, 0, false, true, &w, &h, &pixels), "Metal_display_available"); return pixels;
    }
};
template<class Backend> void upload(Backend& backend, unsigned path, const std::vector<u32>& pixels) {
    backend.send(path, ad({{GIF_A_D_REG_BITBLTBUF, 1ULL << 48}, {GIF_A_D_REG_TRXPOS, 0},
        {GIF_A_D_REG_TRXREG, 64ULL | (64ULL << 32)}, {GIF_A_D_REG_TRXDIR, 0}}));
    Packet packet(1 + pixels.size() / 4); packet[0] = {u64(pixels.size() / 4) | (1ULL << 15) | (2ULL << 58), 0};
    std::memcpy(packet.data() + 1, pixels.data(), pixels.size() * 4); backend.send(path, packet);
}
template<class Backend> std::vector<u32> read(Backend& backend, unsigned path) {
    backend.send(path, ad({{GIF_A_D_REG_BITBLTBUF, 1ULL << 16}, {GIF_A_D_REG_TRXPOS, 0},
        {GIF_A_D_REG_TRXREG, 64ULL | (64ULL << 32)}, {GIF_A_D_REG_TRXDIR, 1}})); return backend.fifo();
}
#include "rta_clear.inc"
#ifdef PS2_RELOADED_GS_METAL
#include "sprite_copy_coverage.inc"
#endif
struct Result { std::vector<u32> fifo, display; u32 width = 0, height = 0; };
template<class Backend> Result scenario(Backend& backend, unsigned path, bool restore = true) {
    constexpr u32 seed = 0x806020a0, suffix = 0x80a040d0, mutation = 0x8040a020;
    std::vector<u32> pattern(64 * 64); for (unsigned i = 0; i < pattern.size(); ++i) pattern[i] = 0x80000000 | (i * 73 & 0xffffff);
    upload(backend, path, pattern); equal("session_upload_FIFO_own_pattern", read(backend, path), pattern);
    constexpr u32 first_color = 0x80703010, second_color = 0x801070b0;
    constexpr u64 full = (63ULL << 16) | (63ULL << 48);
    const auto first = ad({{GIF_A_D_REG_SCISSOR_1, full}, {GIF_A_D_REG_SCISSOR_1, (15ULL << 16) | (63ULL << 48)}});
    const auto second = ad({{GIF_A_D_REG_SCISSOR_1, full}, {GIF_A_D_REG_SCISSOR_1, 48ULL | full}});
    // Both paths are pending at once. Each completion changes a scissor that
    // the third path consumes before the other path can overwrite it.
    backend.send(1, std::span(first).first(2)); backend.send(2, std::span(second).first(1));
    backend.send(1, std::span(first).subspan(2)); backend.send(3, draw(first_color, 63, false));
    auto interleaved = pattern;
    for (unsigned y = 0; y < 64; ++y) for (unsigned x = 0; x < 16; ++x) interleaved[y * 64 + x] = first_color;
    equal("session_interleaved_path1_scissor_consumed", read(backend, 3), interleaved);
    backend.send(2, std::span(second).subspan(1)); backend.send(3, draw(second_color, 63, false));
    for (unsigned y = 0; y < 64; ++y) for (unsigned x = 48; x < 64; ++x) interleaved[y * 64 + x] = second_color;
    equal("session_interleaved_path2_scissor_consumed", read(backend, 3), interleaved);
    backend.send(path, draw(seed));
    GSPrivRegSet initial{}; initial.PMODE.EN1 = 1; initial.SMODE1.LC = 32; initial.SMODE1.SPML = 2;
    initial.DISP[0].DISPFB.FBW = 1; initial.DISP[0].DISPLAY.DW = 63; initial.DISP[0].DISPLAY.DH = 63;
    gswgpu::AotSession::Frame frame; frame.number = 1;
    frame.registers[0] = initial.PMODE.U64; frame.registers[1] = initial.SMODE1.U64;
    frame.registers[7] = initial.DISP[0].DISPFB.U64; frame.registers[8] = initial.DISP[0].DISPLAY.U64;
    backend.frame(frame);
    const auto last = draw(suffix, 31); backend.send(path, std::span(last).first(6));
    const auto saved = backend.save();
    if (restore) {
        backend.reset(); backend.send(path, draw(mutation));
        equal("session_mutation_is_visible", read(backend, path), std::vector<u32>(64 * 64, mutation));
        backend.load(saved);
    }
    backend.send(path, std::span(last).subspan(6)); frame.number = 2; backend.frame(frame);
    auto expected = std::vector<u32>(64 * 64, seed);
    for (unsigned y = 0; y < 64; ++y) for (unsigned x = 0; x < 32; ++x) expected[y * 64 + x] = suffix;
    Result result; result.fifo = read(backend, path); equal("session_Freeze_Defrost_partial_GIF_and_VRAM", result.fifo, expected);
    result.display = backend.display(result.width, result.height); return result;
}
void rehash(std::vector<u8>& state) {
    const u64 value = XXH3_64bits(state.data(), state.size() - 8);
    for (unsigned i = 0; i < 8; ++i) state[state.size() - 8 + i] = u8(value >> (8 * i));
}
#include "target_history.inc"
#ifdef PS2_RELOADED_GS_METAL
#include "target_pixels.inc"
#include "primitive_state.inc"
#include "frame_history.inc"
#include "readback_center.inc"
#include "metal_startup.inc"
#include "color_clip_clear.inc"
#include "partial_growth.inc"
#endif
void partial_fifo_state(Subject& subject, unsigned path, unsigned consumed_qwords) {
    std::vector<u32> first(64 * 64), second(64 * 64);
    for (unsigned i = 0; i < first.size(); ++i) { first[i] = 0x80001000 + i; second[i] = 0x80a00000 + i; }
    upload(subject, path, first); const auto complete = subject.save();
    subject.send(path, ad({{GIF_A_D_REG_BITBLTBUF, 1ULL << 16}, {GIF_A_D_REG_TRXPOS, 0},
        {GIF_A_D_REG_TRXREG, 64ULL | (64ULL << 32)}, {GIF_A_D_REG_TRXDIR, 1}}));
    std::array<u32, 4> head{};
    if (consumed_qwords) {
        subject.session.readFifo({reinterpret_cast<u8*>(head.data()), sizeof head});
        require(std::equal(head.begin(), head.end(), first.begin()), "session_partial_FIFO_head");
    } else {
        g_gs_renderer->InitReadFIFO(reinterpret_cast<u8*>(head.data()), 1);
    }
    // Obtain an authentic pending-FIFO v9 payload through the original API.
    freezeData raw{}; g_gs_renderer->Freeze(&raw, true); std::vector<u8> payload(raw.size); raw.data = payload.data();
    if (g_gs_renderer->Freeze(&raw, false)) throw std::runtime_error("Own FIFO characterization Freeze failed");
    auto imported = complete;
    const size_t history_at = 260 + payload.size();
    const auto end_history = history_at + 4 + history_word(imported, history_at) * 16;
#ifdef PS2_RELOADED_GS_METAL
    require(history_word(imported, 256) == payload.size() && history_word(imported, 8) == 5 &&
        imported.size() >= end_history + 4 + 108 + 16 + 160 + 8, "session_FIFO_payload_matches_pinned_container");
    const auto vertex_bytes = history_word(imported, end_history);
    (void)gswgpu::primitive_state::decode(std::span<const u8>(imported).subspan(end_history + 4, vertex_bytes));
    const auto target_at = end_history + 4 + vertex_bytes + 16;
    (void)gswgpu::target_state::decode(std::span<const u8>(imported).subspan(target_at, imported.size() - target_at - 8));
#else
    require(history_word(imported, 256) == payload.size() && history_word(imported, 8) == 2 &&
        imported.size() == end_history + 8, "session_FIFO_payload_matches_pinned_container");
#endif
    std::copy(payload.begin(), payload.end(), imported.begin() + 260); rehash(imported);
    bool save_refused = false, load_refused = false; std::vector<u8> unsafe;
    try { unsafe = subject.save(); } catch (const std::logic_error& error) { save_refused = std::string_view(error.what()).find("pending FIFO") != std::string_view::npos; }
    require(save_refused, "session_refuses_save_with_pending_FIFO_cache");
    try { subject.load(imported); } catch (const std::logic_error& error) { load_refused = std::string_view(error.what()).find("pending FIFO") != std::string_view::npos; }
    require(load_refused, "session_refuses_import_with_pending_FIFO_cache");
    if (!save_refused) {
        // Before the guard, another complete transfer overwrites m_tr.buff.
        // Defrost v9 restores its cursor without restoring these cached bytes.
        upload(subject, path, second); equal("session_FIFO_overwrite_control", read(subject, path), second); subject.load(unsafe);
    }
    const auto consumed = consumed_qwords * head.size(); std::vector<u32> tail(first.size() - consumed);
    subject.session.readFifo({reinterpret_cast<u8*>(tail.data()), tail.size() * 4});
    equal("session_partial_FIFO_tail_preserved", tail, std::vector<u32>(first.begin() + consumed, first.end()));
}
void concurrent_constructors(gswgpu::Context* context) {
    UI ui; const auto old_renderer = GSConfig.Renderer; const auto old_scale = GSConfig.UpscaleMultiplier;
    std::atomic<unsigned> arrived{0}, finished{0}, exited{0}, accepted{0}, refused{0}, unexpected{0};
    std::atomic<bool> start{false}, release{false};
    auto contender = [&] {
        ps2::host::AutoreleasePool pool; ++arrived;
        while (!start.load()) std::this_thread::yield();
        std::unique_ptr<gswgpu::AotSession> session;
        try { session = std::make_unique<gswgpu::AotSession>(context, RenderAPI::Metal, 1); ++accepted; }
        catch (const std::logic_error&) { ++refused; ++finished; ++exited; return; }
        catch (...) { ++unexpected; ++finished; ++exited; return; }
        ++finished; while (!release.load()) std::this_thread::yield(); session->close(); ++exited;
    };
    // The original Metal device dispatches layer creation and destruction to
    // the main queue even in surfaceless sessions. Service it through close.
    const auto yield_to_host = [] {
#ifdef PS2_RELOADED_GS_METAL
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.001, true);
#else
        std::this_thread::yield();
#endif
    };
    std::thread first(contender), second(contender);
    const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(15);
    while (arrived.load() != 2 && std::chrono::steady_clock::now() < until) yield_to_host();
    start = true;
    while (finished.load() != 2 && std::chrono::steady_clock::now() < until) yield_to_host();
    const bool completed = finished.load() == 2; release = true;
    const auto close_until = std::chrono::steady_clock::now() + std::chrono::seconds(15);
    while (exited.load() != 2 && std::chrono::steady_clock::now() < close_until) yield_to_host();
    first.join(); second.join();
    require(completed && exited == 2 && accepted == 1 && refused == 1 && unexpected == 0, "session_concurrent_constructors_single_global_owner");
    require(!g_gs_device && !g_gs_renderer && GSConfig.Renderer == old_renderer && GSConfig.UpscaleMultiplier == old_scale,
        "session_concurrent_constructors_preserve_globals_and_configuration");
    gswgpu::AotSession next(context, RenderAPI::Metal, 1); next.close();
    require(!g_gs_device && !g_gs_renderer, "session_reservation_reusable_after_concurrent_close");
}
void state_rejections(Subject& subject) {
    const auto stable = subject.save(); std::vector<std::vector<u8>> invalid;
    for (auto [offset, value] : {std::pair{0u, 0xffu}, {8u, 0x80u}, {12u, 10u}, {16u, 0xffu},
             {56u, 8u}, {60u, 2u}, {72u, 2u}, {76u, 1u}, {256u, 0u}, {260u, 10u}}) {
        auto bad = stable; bad[offset] ^= u8(value ? value : 1); rehash(bad); invalid.push_back(std::move(bad));
    }
    auto bad = stable; bad.back() ^= 1; invalid.push_back(std::move(bad));
    for (unsigned size : {0u, 7u, 100u, 260u, 267u}) invalid.emplace_back(stable.begin(), stable.begin() + size);
    bad = stable; bad.insert(bad.end() - 8, 0); rehash(bad); invalid.push_back(std::move(bad));
    bad = stable; bad.erase(bad.end() - 9); rehash(bad); invalid.push_back(std::move(bad));
    invalid.emplace_back((16u << 20) + 269, 0);
    for (const auto& data : invalid) {
        rejected("session_rejects_incompatible_or_corrupt_state", [&] { subject.load(data); });
        equal("session_rejected_state_preserves_frontend", subject.save(), stable);
    }
}
#include "upload_history.inc"
#ifdef PS2_RELOADED_GS_METAL
#include "dirty_union.inc"
#include "upload_spans.inc"
#endif
}
int main(int argc, char** argv) {
    if (argc < 2 || argc > 4) return 2;
    bool strict_upscaled_history = false, strict_flush = false, history_only = false;
#ifdef PS2_RELOADED_GS_METAL
    bool startup_only = false, dirty_only = false, spans_only = false, partial_growth_only = false;
#endif
    for (int i = 2; i < argc; ++i) {
        const std::string_view option(argv[i]);
        if (option == "--strict-upscaled-rta-history") strict_upscaled_history = true;
        else if (option == "--strict-flush-invariance") strict_flush = true;
        else if (option == "--upload-history-only") history_only = true;
#ifdef PS2_RELOADED_GS_METAL
        else if (option == "--metal-init-only") startup_only = true;
        else if (option == "--dirty-union-only") dirty_only = true;
        else if (option == "--upload-spans-only") spans_only = true;
        else if (option == "--partial-growth-only") partial_growth_only = true;
#endif
        else return 2;
    }
    std::setvbuf(stdout, nullptr, _IOLBF, 0); ps2::host::AutoreleasePool pool;
    EmuFolders::Resources = argv[1]; cpuinfo_initialize();
    try {
#ifdef PS2_RELOADED_GS_METAL
        if (partial_growth_only) {
            if (argc != 3) return 2;
            partial_growth_checks(); release_gs_host_memory();
            std::printf("RESULT session_cases=%u checks=%u failures=%u host_errors=%u\n", cases, checks, failures, host_errors);
            std::puts("EXPLICIT_STOP: partial-growth fixture completed; no guest/window/audio");
            return failures || host_errors ? 1 : 0;
        }
        if (spans_only) {
            if (argc != 3) return 2;
            upload_span_checks(); release_gs_host_memory();
            std::printf("EXPLICIT_STOP: GS upload-span fixture completed; no guest/window/audio\n");
            std::printf("RESULT session_cases=%u checks=%u failures=%u host_errors=%u\n", cases, checks, failures, host_errors);
            return failures || host_errors ? 1 : 0;
        }
        if (dirty_only) {
            if (argc != 3) return 2;
            dirty_union_checks(); release_gs_host_memory();
            std::printf("EXPLICIT_STOP: GS dirty-union fixture completed; no guest/window/audio\n");
            std::printf("RESULT session_cases=%u checks=%u failures=%u host_errors=%u\n", cases, checks, failures, host_errors);
            return failures || host_errors ? 1 : 0;
        }
        if (startup_only) {
            if (argc != 3) return 2;
            UI ui; metal_startup_copy(); release_gs_host_memory();
            std::printf("EXPLICIT_STOP: Metal first indexed copy fixture completed; no guest/window/audio\n");
            std::printf("RESULT session_cases=%u checks=%u failures=%u host_errors=%u\n", cases, checks, failures, host_errors);
            return failures || host_errors ? 1 : 0;
        }
#endif
        upload_history_layouts();
        if (history_only) {
            std::printf("EXPLICIT_STOP: GS upload-history fixture completed; no renderer/device/guest started\n");
            std::printf("RESULT session_cases=%u checks=%u failures=%u host_errors=%u\n", cases, checks, failures, host_errors);
            return failures || host_errors ? 1 : 0;
        }
#ifdef PS2_RELOADED_GS_METAL
        gswgpu::Context* context = nullptr;
#else
        if (strict_flush) return 2;
        ProbeContext host; gswgpu::Context retained_context(host.instance, host.adapter, host.device);
        auto* context = &retained_context;
#endif
        rejected("session_requires_host_ImGui", [&] { gswgpu::AotSession session(context, RenderAPI::Metal, 1); });
        for (unsigned scale : {1u, 2u, 4u}) for (unsigned path : {1u, 2u, 3u}) {
            Result candidate, reference;
            {
                UI ui; GSConfig.InterlaceMode = GSInterlaceMode::Off; GSConfig.UserHacks_ReadTCOnClose = false;
                Subject subject(context, scale); candidate = scenario(subject, path);
                const auto before = subject.session.statistics(); gswgpu::AotSession::Frame duplicate; duplicate.number = 2;
                const auto presents = present_callbacks;
                require(!subject.session.frame(duplicate) && subject.session.statistics().frames == before.frames && present_callbacks == presents, "session_frame_dedup_no_GS_call");
                std::array<u8, 15> partial{};
                rejected("session_rejects_partial_qword", [&] { subject.session.transfer(1, partial); });
                rejected("session_rejects_invalid_path", [&] { subject.session.transfer(0, {}); });
                rejected("session_rejects_invalid_FIFO_size", [&] { subject.session.readFifo(partial); });
                rejected("session_rejects_second_frontend", [&] { gswgpu::AotSession other(context, RenderAPI::Metal, scale); });
                for (unsigned consumed : {0u, 1u}) partial_fifo_state(subject, path, consumed);
                state_rejections(subject);
                bool wrong = false; std::thread worker([&] { try { subject.session.wait(); } catch (const std::logic_error&) { wrong = true; } }); worker.join();
                require(wrong, "session_rejects_nonowner_before_GPU_work");
                const auto before_handoff = read(subject, path); subject.session.releaseOwner();
                worker = std::thread([&] { ps2::host::AutoreleasePool workerPool; subject.session.claimOwner(); subject.session.wait(); subject.session.releaseOwner(); }); worker.join();
                subject.session.claimOwner(); equal("session_owner_handoff_preserves_FIFO", read(subject, path), before_handoff);
                subject.session.close(); require(!g_gs_device && !g_gs_renderer, "session_close_releases_GS_globals");
            }
            {
                UI ui; Metal oracle(scale);
#ifdef PS2_RELOADED_GS_METAL
                reference = scenario(oracle, path, false); // Continuous original GS, no shared target codec.
#else
                reference = scenario(oracle, path);
#endif
            }
            equal("session_wrapper_vs_direct_Metal_FIFO", candidate.fifo, reference.fifo);
            require(candidate.width == reference.width && candidate.height == reference.height, "session_wrapper_vs_Metal_dimensions");
#ifdef PS2_RELOADED_GS_METAL
            equal("session_restored_wrapper_vs_continuous_Metal_display", candidate.display, reference.display);
            {
                UI ui; Metal raw_oracle(scale); const auto raw_restore = scenario(raw_oracle, path);
                equal("session_raw_Freeze_keeps_native_FIFO", raw_restore.fifo, reference.fifo);
                require(raw_restore.display != reference.display, "session_raw_Freeze_pixel_history_omission_is_visible");
            }
#else
            equal("session_wrapper_vs_direct_Metal_display", candidate.display, reference.display);
#endif
            require(host_errors == 0, "session_no_host_errors");
        }
        for (unsigned scale : {1u, 2u, 4u}) {
            {
                UI ui; GSConfig.InterlaceMode = GSInterlaceMode::Off; GSConfig.UserHacks_ReadTCOnClose = false;
                Subject subject(context, scale); rta_clear_checks(subject, scale, "session", strict_upscaled_history);
            }
            {
                UI ui; Metal oracle(scale); rta_clear_checks(oracle, scale, "Metal", strict_upscaled_history);
            }
        }
        { UI ui; Subject subject(context, 1); target_history_checks(subject); }
#ifdef PS2_RELOADED_GS_METAL
        for (unsigned scale : {1u, 2u, 4u}) {
            UI ui; Subject subject(context, scale);
            frame_history_fixture::checks(subject.session);
            sprite_copy_coverage(subject, scale);
        }
        target_pixels_checks();
        dirty_union_checks();
        upload_span_checks();
        primitive_state_checks(strict_flush);
        readback_center_checks();
        color_clip_clear_checks();
        partial_growth_checks();
#endif
        concurrent_constructors(context); release_gs_host_memory();
        std::printf("RESULT session_cases=%u checks=%u failures=%u host_errors=%u\n", cases, checks, failures, host_errors);
        std::puts("EXPLICIT_STOP: GS AOT session fixture completed; no guest CPU started"); return failures || host_errors ? 1 : 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "EXPLICIT_STOP: GS AOT session fixture exception: %s\n", error.what()); return 2;
    }
}
