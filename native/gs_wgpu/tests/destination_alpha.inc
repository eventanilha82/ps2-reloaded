// SPDX-License-Identifier: GPL-3.0-or-later
// Own GS packets. Full native 64x64 FIFO expectations; no guest/game input.
namespace destination_alpha_fixture {
struct Case {
    const char* name;
    unsigned alpha;
    bool textured, blend, background_only;
    u32 expected;
    unsigned draws = 1, tfx = 1, date = 0;
};
// Destination RGB=(32,64,96), source RGB=(96,128,160).
// ALPHA=0x44 selects (Cs-Cd)*As/128+Cd. Half-alpha gives (64,96,128),
// then (80,112,144) after a second draw. Alpha itself is the source alpha.
constexpr Case cases[]{
    {"background", 128, false, false, true, 0x80604020},
    {"plain_opaque_control", 64, false, false, false, 0x40a08060},
    {"plain_alpha0", 0, false, true, false, 0x00604020},
    {"plain_alpha64", 64, false, true, false, 0x40806040},
    {"plain_alpha128", 128, false, true, false, 0x80a08060},
    {"texture_opaque_control", 64, true, false, false, 0x40a08060},
    {"texture_alpha0", 0, true, true, false, 0x00604020},
    {"texture_alpha64", 64, true, true, false, 0x40806040},
    {"texture_alpha128", 128, true, true, false, 0x80a08060},
    {"plain_alpha64_twice", 64, false, true, false, 0x40907050, 2},
    {"texture_alpha64_twice", 64, true, true, false, 0x40907050, 2},
    {"texture_modulate_alpha0", 0, true, true, false, 0x00604020, 1, 0},
    {"texture_modulate_alpha64", 64, true, true, false, 0x40806040, 1, 0},
    {"texture_modulate_alpha128", 128, true, true, false, 0x80a08060, 1, 0},
    {"texture_modulate_alpha64_twice", 64, true, true, false, 0x40907050, 2, 0},
    {"plain_DATE_pass", 64, false, true, false, 0x40806040, 1, 1, 1},
    {"plain_DATE_fail", 64, false, true, false, 0x80604020, 1, 1, 2},
    {"texture_DATE_pass", 64, true, true, false, 0x40806040, 1, 1, 1},
    {"texture_DATE_fail", 64, true, true, false, 0x80604020, 1, 1, 2},
    {"texture_modulate_DATE_pass", 64, true, true, false, 0x40806040, 1, 0, 1},
    {"texture_modulate_DATE_fail", 64, true, true, false, 0x80604020, 1, 0, 2},
    // These issue two draws. They do not exercise config.alpha_second_pass.
    {"plain_DATE_second_fails", 64, false, true, false, 0x40806040, 2, 1, 1},
    {"texture_DATE_second_fails", 64, true, true, false, 0x40806040, 2, 1, 1},
    {"texture_modulate_DATE_second_fails", 64, true, true, false, 0x40806040, 2, 0, 1},
};
void background(gswgpu::AotSession& session, u64 zbuf = 1ULL << 32, u32 depth = 0) {
    const u64 xyz = u64(depth) << 32;
    send(session, {{GIF_A_D_REG_PRMODECONT, 1}, {GIF_A_D_REG_FRAME_1, 1ULL << 16},
        {GIF_A_D_REG_ZBUF_1, zbuf}, {GIF_A_D_REG_XYOFFSET_1, 0},
        {GIF_A_D_REG_SCISSOR_1, (63ULL << 16) | (63ULL << 48)},
        {GIF_A_D_REG_TEST_1, 0x30000}, {GIF_A_D_REG_COLCLAMP, 1},
        {GIF_A_D_REG_PABE, 0}, {GIF_A_D_REG_FBA_1, 0}, {GIF_A_D_REG_DIMX, 0},
        {GIF_A_D_REG_DTHE, 0}, {GIF_A_D_REG_PRIM, 3},
        {GIF_A_D_REG_RGBAQ, 0x80604020ULL | (0x3f800000ULL << 32)},
        {GIF_A_D_REG_XYZ2, xyz}, {GIF_A_D_REG_XYZ2, xyz | (128ULL * 16)},
        {GIF_A_D_REG_XYZ2, xyz | ((128ULL * 16) << 16)}});
}
void sprite(gswgpu::AotSession& session, u32 depth = 0) {
    const u64 xyz = u64(depth) << 32;
    send(session, {{GIF_A_D_REG_UV, 0}, {GIF_A_D_REG_XYZ2, xyz},
        {GIF_A_D_REG_UV, (64ULL * 16) | ((1ULL * 16) << 16)},
        {GIF_A_D_REG_XYZ2, xyz | (64ULL * 16) | ((64ULL * 16) << 16)}});
}
void upload_texture(gswgpu::AotSession& session, u32 left, u32 right, unsigned tfx) {
    send(session, {{GIF_A_D_REG_BITBLTBUF, (1024ULL << 32) | (1ULL << 48)},
        {GIF_A_D_REG_TRXPOS, 0}, {GIF_A_D_REG_TRXREG, 64ULL | (1ULL << 32)},
        {GIF_A_D_REG_TRXDIR, 0}});
    std::vector<Qword> data{{16ULL | (1ULL << 15) | (2ULL << 58), 0}};
    for (unsigned i = 0; i < 16; ++i) {
        const u32 color = i < 8 ? left : right;
        const u64 pair = u64(color) | (u64(color) << 32);
        data.push_back({pair, pair});
    }
    session.transfer(3, {reinterpret_cast<const u8*>(data.data()), data.size() * sizeof(Qword)});
    GIFRegTEX0 tex{}; tex.TBP0 = 1024; tex.TBW = 1; tex.TW = 6;
    tex.TH = 0; tex.TCC = 1; tex.TFX = tfx;
    GIFRegTEX1 filter{}; filter.LCM = 1;
    GIFRegCLAMP clamp{}; clamp.WMS = 1; clamp.WMT = 1;
    send(session, {{GIF_A_D_REG_TEX0_1, tex.U64}, {GIF_A_D_REG_TEX1_1, filter.U64},
        {GIF_A_D_REG_CLAMP_1, clamp.U64}, {GIF_A_D_REG_TEXFLUSH, 0}});
}
void source(gswgpu::AotSession& session, const Case& test) {
    const u32 color = 0x00a08060u | (test.alpha << 24);
    if (test.textured) upload_texture(session, color, color, test.tfx);
    send(session, {{GIF_A_D_REG_ALPHA_1, 0x44},
        {GIF_A_D_REG_PRIM, 6ULL | (test.blend ? 1ULL << 6 : 0) |
            (test.textured ? (1ULL << 4) | (1ULL << 8) : 0)},
        {GIF_A_D_REG_RGBAQ, u64(test.textured ? 0x80808080u : color) | (0x3f800000ULL << 32)}});
    for (unsigned i = 0; i < test.draws; ++i) sprite(session);
}
struct Summary { unsigned total = 0, fetch_enabled = 0, fetch_disabled = 0; };
Summary run() {
    struct Restore {
        bool previous = GSConfig.DisableFramebufferFetch;
        ~Restore() { GSConfig.DisableFramebufferFetch = previous; }
    } restore;
    Summary result;
    // Metal is the default-policy reference. Vulkan also tests the fallback.
#ifdef PS2_RELOADED_GS_VULKAN
    constexpr unsigned modes = 2;
#else
    constexpr unsigned modes = 1;
#endif
    for (unsigned mode = 0; mode < modes; ++mode) {
        for (const auto& test : cases) {
            GSConfig.DisableFramebufferFetch = mode != 0;
            gswgpu::AotSession session(nullptr, gswgpu::native_api, 1);
#ifdef PS2_RELOADED_GS_D3D12
            gswgpu::tests::warp::require_current();
#endif
            session.reset(true); background(session);
            if (test.date)
                send(session, {{GIF_A_D_REG_TEST_1, 0x30000ULL | (1ULL << 14) |
                    (test.date == 1 ? 1ULL << 15 : 0)}});
            if (!test.background_only) source(session, test);
            send(session, {{GIF_A_D_REG_BITBLTBUF, 1ULL << 16}, {GIF_A_D_REG_TRXPOS, 0},
                {GIF_A_D_REG_TRXREG, 64ULL | (64ULL << 32)}, {GIF_A_D_REG_TRXDIR, 1}});
            std::vector<u32> pixels(64 * 64);
            session.readFifo({reinterpret_cast<u8*>(pixels.data()), pixels.size() * sizeof(u32)});
            const auto different = std::count_if(pixels.begin(), pixels.end(),
                [&](u32 value) { return value != test.expected; });
            const bool fetch = g_gs_device->Features().framebuffer_fetch;
            std::printf("DESTINATION_ALPHA name=%s disable_fetch=%u fetch=%u expected=%08x first=%08x mismatched_pixels=%zu\n",
                test.name, mode, fetch ? 1u : 0u, test.expected, pixels.front(), std::size_t(different));
            require(different == 0, test.name);
            if (mode) require(!fetch, "explicitly disabled framebuffer fetch");
            ++result.total;
            if (fetch) ++result.fetch_enabled; else ++result.fetch_disabled;
        }
    }
    require(host_errors == 0, "no destination-alpha host errors");
    return result;
}
}
