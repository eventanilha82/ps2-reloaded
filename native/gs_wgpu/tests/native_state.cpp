// SPDX-License-Identifier: GPL-3.0-or-later
// Own high-entropy GPU targets through the original native GS and state codec.
#include "AotSession.h"
#include "NativeDevice.h"
#include "TargetState.h"
#include "GS/GSRegs.h"
#include "GS/GSXXH.h"
#include "GS/Renderers/HW/GSTextureCache.h"
#include "GS/Renderers/Common/GSTexture.h"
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
#include <sys/resource.h>

extern unsigned host_errors;
void release_gs_host_memory();
namespace {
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
        const rlimit no_core{0, 0}; setrlimit(RLIMIT_CORE, &no_core);
        if (argc != 5) throw std::invalid_argument("usage: native_state RESOURCE_DIRECTORY write|read 1|4 OWN_STATE");
        const bool writing = std::string_view(argv[2]) == "write";
        require(writing || std::string_view(argv[2]) == "read", "mode");
        const unsigned scale = std::string_view(argv[3]) == "1" ? 1 : 4;
        require(std::string_view(argv[3]) == "1" || std::string_view(argv[3]) == "4", "scale");
        Log::SetConsoleOutputLevel(LOGLEVEL_INFO); EmuFolders::Resources = argv[1]; EmuFolders::Cache = "cache";
        std::filesystem::create_directories("cache"); std::filesystem::create_directories("tmp");
        UI ui;
        {
            gswgpu::AotSession session(nullptr, gswgpu::native_api, scale); session.reset(true);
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
