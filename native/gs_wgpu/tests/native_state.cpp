// SPDX-License-Identifier: GPL-3.0-or-later
// Own high-entropy GPU targets through the original native GS and state codec.
#include "AotSession.h"
#include "NativeDevice.h"
#include "TargetState.h"
#include "GS/GSRegs.h"
#include "GS/GSXXH.h"
#include "GS/Renderers/HW/GSTextureCache.h"
#include "GS/Renderers/Common/GSTexture.h"
#include "GS/Renderers/Common/GSDevice.h"
#include "common/Console.h"
#include "imgui.h"
#include "macos_autorelease.hpp"
#include <algorithm>
#include <bit>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string_view>
#ifdef _WIN32
#include "common/RedtapeWindows.h"
#include "windows_warp.h"
#else
#include <sys/resource.h>
#endif

extern unsigned host_errors;
void release_gs_host_memory();
namespace {
#ifdef PS2_RELOADED_GS_D3D12
constexpr const char* backend = "direct3d12";
#elif defined(PS2_RELOADED_GS_VULKAN)
constexpr const char* backend = "vulkan";
#else
constexpr const char* backend = "metal";
#endif
unsigned checks = 0;
void require(bool value, const char* name) {
    ++checks;
    if (!value) throw std::runtime_error(name);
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
void send(gswgpu::AotSession& session, std::initializer_list<std::pair<u8, u64>> values) {
    std::vector<Qword> packet{{u64(values.size()) | (1ULL << 15) | (1ULL << 60), GIF_REG_A_D}};
    for (const auto& [reg, value] : values) packet.push_back({value, reg});
    session.transfer(3, {reinterpret_cast<const u8*>(packet.data()), packet.size() * sizeof(Qword)});
}
void draw(gswgpu::AotSession& session, u32 color) {
    constexpr u64 z = 0x7f123400ULL << 32;
    send(session, {{GIF_A_D_REG_PRMODECONT, 1}, {GIF_A_D_REG_FRAME_1, 8ULL << 16},
        {GIF_A_D_REG_ZBUF_1, 256}, {GIF_A_D_REG_XYOFFSET_1, 0},
        {GIF_A_D_REG_SCISSOR_1, (511ULL << 16) | (447ULL << 48)},
        {GIF_A_D_REG_TEST_1, 0x30000}, {GIF_A_D_REG_COLCLAMP, 1}, {GIF_A_D_REG_PRIM, 3},
        {GIF_A_D_REG_RGBAQ, u64(color) | (0x3f800000ULL << 32)},
        {GIF_A_D_REG_XYZ2, z}, {GIF_A_D_REG_XYZ2, z | (1024ULL * 16)},
        {GIF_A_D_REG_XYZ2, z | ((896ULL * 16) << 16)}});
    send(session, {{GIF_A_D_REG_BITBLTBUF, 8ULL << 16}, {GIF_A_D_REG_TRXPOS, 0},
        {GIF_A_D_REG_TRXREG, 4ULL | (1ULL << 32)}, {GIF_A_D_REG_TRXDIR, 1}});
    std::array<u32, 4> pixels{};
    session.readFifo({reinterpret_cast<u8*>(pixels.data()), sizeof(pixels)});
    require(std::all_of(pixels.begin(), pixels.end(), [=](u32 value) { return value == color; }), "literal draw/FIFO");
}
void alignment_checks(gswgpu::AotSession& session) {
    for (unsigned path = 1; path <= 3; ++path) {
        for (unsigned offset = 0; offset < 16; ++offset) {
            for (unsigned split = 0; split < 2; ++split) {
                session.reset(true);
                send(session, {{GIF_A_D_REG_PRMODECONT, 1}, {GIF_A_D_REG_FRAME_1, 1ULL << 16},
                    {GIF_A_D_REG_ZBUF_1, 1ULL << 32}, {GIF_A_D_REG_XYOFFSET_1, 0},
                    {GIF_A_D_REG_SCISSOR_1, (63ULL << 16) | (63ULL << 48)},
                    {GIF_A_D_REG_TEST_1, 0x30000}, {GIF_A_D_REG_COLCLAMP, 1},
                    {GIF_A_D_REG_PRIM, 6}, {GIF_A_D_REG_RGBAQ, 0x3f80000080000000ULL}});
                const u32 color = 0x80000000u | (path << 16) | (offset << 8) | (split ? 0x7du : 0x2bu);
                const Qword rgba{u64(color & 255) | (u64((color >> 8) & 255) << 32),
                    u64((color >> 16) & 255) | (u64(color >> 24) << 32)};
                const std::array<Qword, 5> packet{{
                    {2ULL | (1ULL << 15) | (2ULL << 60), GIF_REG_RGBA | (GIF_REG_XYZ2 << 4)},
                    rgba, {0, 0}, rgba, {1024ULL | (1024ULL << 32), 0}}};
                alignas(16) std::array<u8, sizeof(packet) + 31> storage;
                storage.fill(0xa5); std::memcpy(storage.data() + offset, packet.data(), sizeof(packet));
                const auto original = storage;
                const auto before = session.statistics().qwords;
                const std::span<const u8> bytes(storage.data() + offset, sizeof(packet));
                if (split) {
                    session.transfer(path, bytes.first(16));
                    session.transfer(path, bytes.subspan(16));
                } else {
                    session.transfer(path, bytes);
                }
                require(storage == original, "all input bytes and guards preserved");
                require(session.statistics().qwords - before == packet.size(), "aligned and staged qword counts");
                send(session, {{GIF_A_D_REG_BITBLTBUF, 1ULL << 16}, {GIF_A_D_REG_TRXPOS, 0},
                    {GIF_A_D_REG_TRXREG, 64ULL | (64ULL << 32)}, {GIF_A_D_REG_TRXDIR, 1}});
                std::vector<u32> pixels(64 * 64);
                session.readFifo({reinterpret_cast<u8*>(pixels.data()), pixels.size() * sizeof(u32)});
                require(std::all_of(pixels.begin(), pixels.end(), [=](u32 value) { return value == color; }),
                    "whole literal packed RGBA/XYZ2 sprite across all input alignments");
            }
        }
    }
    require(host_errors == 0, "no host errors");
}
#include "destination_alpha.inc"
#include "alpha_test_fail.inc"
void entropy(u32 rng) {
    const auto next = [&] { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; };
    bool color = false, depth = false;
    for (const auto* target : g_texture_cache->GetSnapshotTargets()) {
        auto& texture = *target->m_texture;
        const std::size_t count = std::size_t(texture.GetWidth()) * texture.GetHeight();
        if (!target->m_type) {
            std::vector<u32> data(count);
            for (auto& pixel : data) pixel = 0x80000000u | (next() & 0x00ffffffu);
            require(texture.Update(GSVector4i(0, 0, texture.GetWidth(), texture.GetHeight()), data.data(), texture.GetWidth() * 4), "color upload");
            texture.SetState(GSTexture::State::Dirty); color = true;
        } else {
            std::vector<u8> data(count * 5);
            for (std::size_t i = 0; i < count; ++i) {
                const u32 bits = 0x3f000000u | (next() & 0x007fffffu); // Finite [0.5, 1).
                std::memcpy(data.data() + i * 4, &bits, 4);
#ifdef PS2_RELOADED_GS_VULKAN
                data[count * 4 + i] = gswgpu::vulkan::snapshot_flags() ? 0 : u8(next());
#else
                data[count * 4 + i] = u8(next());
#endif
            }
            gswgpu::native_device::write_depth(texture, data); depth = true;
        }
    }
    require(color && depth, "real color/depth targets");
}
struct Targets { u64 hash; std::size_t physical, encoded; };
Targets targets() {
    const auto state = gswgpu::target_state::capture(); std::vector<u8> encoded;
    gswgpu::target_state::append(encoded, state); std::size_t size = 0;
    for (const auto& target : state.targets) size += target.pixels.size();
    return {XXH3_64bits(encoded.data(), encoded.size()), size, encoded.size()};
}
void checksum(std::vector<u8>& state) {
    const u64 hash = XXH3_64bits(state.data(), state.size() - 8);
    for (unsigned i = 0; i < 8; ++i) state[state.size() - 8 + i] = u8(hash >> (i * 8));
}
void refusals(gswgpu::AotSession& session, const std::vector<u8>& state) {
    const auto prior = targets().hash;
    const auto reject = [&](std::vector<u8> bad, bool rehash) {
        if (rehash) checksum(bad);
        bool caught = false;
        try { session.load(bad); } catch (const std::invalid_argument&) { caught = true; }
        require(caught, "invalid envelope refused");
        require(targets().hash == prior, "refusal preserves all target pixels/metadata");
    };
    auto bad = state; bad.back() ^= 1; reject(std::move(bad), false);
    bad = state; bad.resize(267); reject(std::move(bad), false);
    bad = state; bad[0] ^= 1; reject(std::move(bad), true);
    bad = state; bad[16] ^= 1; reject(std::move(bad), true);
    bad = state; bad[56] = bad[56] == 1 ? 2 : 1; reject(std::move(bad), true);
    bad = state; bad[76] ^= 1; reject(std::move(bad), true);
    bad = state; bad.insert(bad.end() - 8, 0); reject(std::move(bad), true);
}
void write(const std::filesystem::path& path, const std::vector<u8>& data) {
    std::ofstream output(path, std::ios::binary); output.exceptions(std::ios::badbit | std::ios::failbit);
    output.write(reinterpret_cast<const char*>(data.data()), data.size()); output.close();
}
std::vector<u8> read(const std::filesystem::path& path) {
    const auto size = std::filesystem::file_size(path);
    require(size >= 268 && size <= gswgpu::AotSession::maxSnapshotBytes, "input size bound");
    std::vector<u8> data(size); std::ifstream input(path, std::ios::binary);
    input.exceptions(std::ios::badbit | std::ios::failbit);
    input.read(reinterpret_cast<char*>(data.data()), data.size()); return data;
}
}
int main(int argc, char** argv) {
    try {
#ifdef __APPLE__
        ps2::host::AutoreleasePool pool;
#endif
#ifdef _WIN32
        SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
        GSConfig.Adapter = gswgpu::tests::warp::select_name();
#else
        const rlimit no_core{0, 0}; setrlimit(RLIMIT_CORE, &no_core);
#endif
        const bool alignment = argc == 3 && std::string_view(argv[2]) == "alignment";
        const bool destination_alpha = argc == 3 && std::string_view(argv[2]) == "destination-alpha";
        const bool alpha_test_fail = argc == 3 && std::string_view(argv[2]) == "alpha-test-fail";
        const bool isolated = alignment || destination_alpha || alpha_test_fail;
        if (!isolated && argc != 5)
            throw std::invalid_argument("usage: native_state RESOURCE_DIRECTORY alignment|destination-alpha|alpha-test-fail | write|read 1|4 OWN_STATE");
        const bool writing = std::string_view(argv[2]) == "write";
        require(isolated || writing || std::string_view(argv[2]) == "read", "mode");
        const unsigned scale = isolated || std::string_view(argv[3]) == "1" ? 1 : 4;
        require(isolated || std::string_view(argv[3]) == "1" || std::string_view(argv[3]) == "4", "scale");
        Log::SetConsoleOutputLevel(LOGLEVEL_INFO); EmuFolders::Resources = argv[1]; EmuFolders::Cache = "cache";
        std::filesystem::create_directories("cache"); std::filesystem::create_directories("tmp");
        UI ui;
        if (alpha_test_fail) {
            alpha_test_fail_fixture::run();
            release_gs_host_memory();
            std::printf("NATIVE_ALPHA_TEST_FAIL_CHECK {\"passed\":true,\"backend\":\"%s\",\"cases\":%zu,\"words_per_plane\":%u}\n",
                backend, std::size(alpha_test_fail_fixture::cases) * std::size(alpha_test_fail_fixture::scales) *
                    std::size(alpha_test_fail_fixture::depth_tests), alpha_test_fail_fixture::width * alpha_test_fail_fixture::height);
            std::puts("EXPLICIT_STOP: native GS alpha-test fail fixture completed; no guest CPU started"); return 0;
        }
        if (destination_alpha) {
            const auto result = destination_alpha_fixture::run();
            release_gs_host_memory();
            std::printf("NATIVE_DESTINATION_ALPHA_CHECK {\"passed\":true,\"backend\":\"%s\",\"cases\":%u,\"pixels_per_case\":4096,\"fetch_enabled_cases\":%u,\"fetch_disabled_cases\":%u}\n",
                backend, result.total, result.fetch_enabled, result.fetch_disabled);
            std::puts("EXPLICIT_STOP: native GS destination alpha fixture completed; no guest CPU started"); return 0;
        }
        if (alignment) {
            {
                gswgpu::AotSession session(nullptr, gswgpu::native_api, 1);
#ifdef PS2_RELOADED_GS_D3D12
                gswgpu::tests::warp::require_current();
#endif
                alignment_checks(session);
            }
            release_gs_host_memory();
            std::printf("NATIVE_TRANSFER_CHECK {\"passed\":true,\"cases\":96,\"paths\":3,\"offsets\":16,\"split\":true,\"checks\":%u}\n", checks);
            std::puts("EXPLICIT_STOP: native GS transfer fixture completed; no guest CPU started"); return 0;
        }
        {
            gswgpu::AotSession session(nullptr, gswgpu::native_api, scale); session.reset(true);
#ifdef PS2_RELOADED_GS_D3D12
            gswgpu::tests::warp::require_current();
#endif
            std::vector<u8> saved;
            if (writing) {
                draw(session, 0x80553311); entropy(0x6a09e667);
                saved = session.save(); write(argv[4], saved);
                require(scale == 1 ? saved.size() < (18u << 20) : saved.size() > (18u << 20), "observed encoded capacity");
            } else {
                saved = read(argv[4]); session.load(saved);
            }
            const auto before = targets();
            refusals(session, saved);
            entropy(0xbb67ae85); require(targets().hash != before.hash, "mutation changes GPU data");
            session.load(saved); require(targets().hash == before.hash, "restore recovers all target metadata/planes");
            require(session.save() == saved, "whole resaved envelope equals original");
            draw(session, 0x80cc8844);
            const auto after = session.save(); write(std::string(argv[4]) + "." + argv[2] + ".after", after);
            require(host_errors == 0, "no host errors");
            std::printf("NATIVE_STATE_CHECK {\"passed\":true,\"mode\":\"%s\",\"scale\":%u,\"checks\":%u,\"saved_bytes\":%zu,\"physical_target_bytes\":%zu,\"encoded_target_bytes\":%zu,\"target_hash\":\"%016llx\",\"after_hash\":\"%016llx\",\"fresh_process\":%s,\"AV_FPS_or_game_acceptance\":false}\n",
                argv[2], scale, checks, saved.size(), before.physical, before.encoded,
                static_cast<unsigned long long>(before.hash), static_cast<unsigned long long>(XXH3_64bits(after.data(), after.size())), writing ? "false" : "true");
        }
        release_gs_host_memory();
        std::puts("EXPLICIT_STOP: native GS state fixture completed; no guest CPU started"); return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "EXPLICIT_STOP: native GS state fixture failed: %s\n", error.what()); release_gs_host_memory(); return 2;
    }
}
