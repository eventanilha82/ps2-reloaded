// SPDX-License-Identifier: GPL-3.0-or-later
namespace alpha_test_fail_fixture {
constexpr unsigned width = 64, height = 64;
constexpr unsigned depth_page = 64;
constexpr u32 background_depth = 0x00123456, sprite_depth = 0x00654321;
constexpr u32 failing_color = 0x7f765432, passing_color = 0x80bca086;

struct Case {
    const char* name;
    unsigned afail;
    u32 left_color, left_depth;
};
constexpr Case cases[]{
    {"KEEP", AFAIL_KEEP, 0x80604020, background_depth},
    {"FB_ONLY", AFAIL_FB_ONLY, failing_color, background_depth},
    {"ZB_ONLY", AFAIL_ZB_ONLY, 0x80604020, sprite_depth},
    {"RGB_ONLY", AFAIL_RGB_ONLY, 0x80765432, background_depth},
};
constexpr unsigned scales[]{1, 2, 4};
constexpr unsigned depth_tests[]{ZTST_ALWAYS, ZTST_GREATER};

unsigned read_plane(gswgpu::AotSession& session, unsigned base, unsigned format,
    u32 expected_left, u32 expected_right, const char* plane) {
    GIFRegBITBLTBUF buffer{}; buffer.SBP = base; buffer.SBW = 1; buffer.SPSM = format;
    send(session, {{GIF_A_D_REG_BITBLTBUF, buffer.U64}, {GIF_A_D_REG_TRXPOS, 0},
        {GIF_A_D_REG_TRXREG, width | (u64(height) << 32)}, {GIF_A_D_REG_TRXDIR, 1}});
    std::array<u32, width * height> words{};
    session.readFifo({reinterpret_cast<u8*>(words.data()), sizeof(words)});
    unsigned mismatches = 0;
    for (unsigned i = 0; i < words.size(); ++i) {
        const u32 expected = i % width < width / 2 ? expected_left : expected_right;
        if (words[i] == expected) continue;
        if (mismatches == 0)
            std::printf("ALPHA_TEST_FAIL mismatch plane=%s x=%u y=%u expected=%08x actual=%08x\n",
                plane, i % width, i / width, expected, words[i]);
        ++mismatches;
    }
    return mismatches;
}

unsigned run_case(gswgpu::AotSession& session, const Case& test, unsigned scale, unsigned depth_test) {
    session.reset(true);
    destination_alpha_fixture::background(session, depth_page, background_depth);
    destination_alpha_fixture::upload_texture(session, failing_color, passing_color, TFX_DECAL);

    // One sprite straddles AREF. All fragments pass the depth test;
    // AFAIL controls which planes the left half is allowed to write.
    GIFRegTEST alpha{}; alpha.ATE = 1; alpha.ATST = ATST_GEQUAL; alpha.AREF = 128;
    alpha.AFAIL = test.afail; alpha.ZTE = 1; alpha.ZTST = depth_test;
    send(session, {{GIF_A_D_REG_TEST_1, alpha.U64},
        {GIF_A_D_REG_PRIM, 6 | (1ULL << 4) | (1ULL << 8)},
        {GIF_A_D_REG_RGBAQ, 0x3f80000080808080ULL}});
    destination_alpha_fixture::sprite(session, sprite_depth);

    const unsigned color = read_plane(session, 0, PSMCT32, test.left_color, passing_color, "color");
    const unsigned depth = read_plane(session, depth_page * 32, PSMZ32, test.left_depth, sprite_depth, "depth");
    std::printf("ALPHA_TEST_FAIL scale=%u ztst=%s mode=%s color_mismatches=%u depth_mismatches=%u\n",
        scale, depth_test == ZTST_ALWAYS ? "ALWAYS" : "GREATER", test.name, color, depth);
    return color + depth;
}

void run() {
    unsigned mismatches = 0;
    for (const unsigned scale : scales) {
        gswgpu::AotSession session(nullptr, gswgpu::native_api, scale);
#ifdef PS2_RELOADED_GS_D3D12
        gswgpu::tests::warp::require_current();
#endif
        for (const unsigned depth_test : depth_tests) {
            for (const auto& test : cases)
                mismatches += run_case(session, test, scale, depth_test);
        }
    }
    require(mismatches == 0, "exact alpha-test-fail color and depth planes");
    require(host_errors == 0, "no alpha-test-fail host errors");
}
}
