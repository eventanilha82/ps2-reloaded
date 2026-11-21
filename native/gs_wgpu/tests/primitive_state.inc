// SPDX-License-Identifier: GPL-3.0-or-later
// Own GIF geometry/textures. The core keeps primitive assembly and raster logic.
struct PrimitiveCase { unsigned prim, prefix, variant, context; };
Packet primitive_packet(PrimitiveCase c, unsigned vertices = 12, bool skip_prefix = false) {
    const auto reg = [&](u8 first) { return u8(first + c.context); };
    auto p = ad({{GIF_A_D_REG_PRMODECONT, 1}, {reg(GIF_A_D_REG_FRAME_1), 1ULL << 16},
        {reg(GIF_A_D_REG_ZBUF_1), 1ULL << 32}, {reg(GIF_A_D_REG_XYOFFSET_1), 48ULL | (80ULL << 32)},
        {reg(GIF_A_D_REG_SCISSOR_1), (63ULL << 16) | (63ULL << 48)},
        {reg(GIF_A_D_REG_TEST_1), 0x30000}, {GIF_A_D_REG_COLCLAMP, 1},
        {reg(GIF_A_D_REG_TEX0_1), 4096ULL | (1ULL << 14) | (6ULL << 26) | (6ULL << 30) | (1ULL << 34)},
        {reg(GIF_A_D_REG_TEX1_1), 0}, {reg(GIF_A_D_REG_CLAMP_1), 0},
        {GIF_A_D_REG_PRIM, c.prim | (u64(c.context) << 9) | (c.variant ? 0x18u : 0u) | (c.variant == 2 ? 0x100u : 0u)}});
    constexpr unsigned xy[][2]{{3,3},{59,3},{3,59},{59,59},{15,30},{45,30},{30,55},{7,47},{50,9},{24,40},{54,51},{17,13}};
    for (unsigned i = 0; i < vertices; ++i) {
        const auto x = xy[i % 12][0], y = xy[i % 12][1]; const float q = 0.5f + float(i % 5) * 0.125f;
        p.push_back({u64(std::bit_cast<u32>(float(x) / 64 * q)) | (u64(std::bit_cast<u32>(float(y) / 64 * q)) << 32), GIF_A_D_REG_ST});
        p.push_back({0x80000000u | ((i * 37u + 83u) & 255u) | (((i * 53u + 179u) & 255u) << 8) | (((i * 71u + 113u) & 255u) << 16) | (u64(std::bit_cast<u32>(q)) << 32), GIF_A_D_REG_RGBAQ});
        p.push_back({u64(x * 16) | (u64(y * 16) << 16), GIF_A_D_REG_UV});
        p.push_back({u64((i * 17) & 255) << 56, GIF_A_D_REG_FOG});
        p.push_back({u64((x + 3) * 16 + 8) | (u64((y + 5) * 16 + 8) << 16) | (u64(0x12340000u + i) << 32),
            u64(skip_prefix && i < c.prefix ? GIF_A_D_REG_XYZ3 : GIF_A_D_REG_XYZ2)});
    }
    // NLOOP is 15 bits. Long skipped strips use separate complete A_D tags.
    if (p.size() - 1 > 32767) throw std::logic_error("Own primitive packet needs batching");
    p[0].lo = (p[0].lo & ~0x7fffULL) | (p.size() - 1); return p;
}
template<class Backend> void primitive_seed(Backend& b, unsigned path, unsigned variant) {
    std::vector<u32> pixels(64 * 64);
    for (unsigned i = 0; i < pixels.size(); ++i) pixels[i] = 0x80000000u | (i * 71u & 0xffffffu);
    upload(b, path, pixels);
    if (variant) {
        for (unsigned i = 0; i < pixels.size(); ++i) pixels[i] = 0x80000000u | ((i * 29u + 47u) & 0xffffffu);
        b.send(path, ad({{GIF_A_D_REG_BITBLTBUF, (4096ULL << 32) | (1ULL << 48)}, {GIF_A_D_REG_TRXPOS, 0},
            {GIF_A_D_REG_TRXREG, 64ULL | (64ULL << 32)}, {GIF_A_D_REG_TRXDIR, 0}}));
        Packet p(1 + pixels.size() / 4); p[0] = {u64(pixels.size() / 4) | (1ULL << 15) | (2ULL << 58), 0};
        std::memcpy(p.data() + 1, pixels.data(), pixels.size() * 4); b.send(path, p);
    }
}
template<class Backend> std::vector<u32> primitive_run(Backend& b, unsigned path, PrimitiveCase c, unsigned mode) {
    b.reset(); primitive_seed(b, path, c.variant); const auto p = primitive_packet(c);
    const std::size_t cut = 12 + c.prefix * 5; b.send(path, std::span(p).first(cut));
    if (mode) {
        const auto saved = b.save();
        if (mode == 2) { b.reset(); b.send(path, draw(0x80449922u)); b.load(saved); }
    }
    b.send(path, std::span(p).subspan(cut)); return read(b, path);
}
void primitive_rejections(Subject& b) {
    b.reset(); primitive_seed(b, 3, 1); const auto packet = primitive_packet({3,2,1,1});
    b.send(3, std::span(packet).first(22)); const auto stable = b.save();
    const auto history = 260 + history_word(stable, 256);
    const auto begin = history + 4 + history_word(stable, history) * 16;
    const auto payload = begin + 4, count = history_word(stable, payload);
    require(history_word(stable, 8) == 5 && count == 2, "primitive_real_partial_envelope_format5");
    for (auto [at,value] : {std::pair{begin, 107u}, {begin, u32(gswgpu::primitive_state::max_bytes + 1)},
            {payload, gswgpu::primitive_state::max_vertices + 1}, {payload + 4, count + 1},
            {payload + 8, gswgpu::primitive_state::max_vertices + 1}, {payload + 16, 2u}}) {
        auto bad = stable; history_word(bad, at, value); rehash(bad);
        rejected("primitive_invalid_counts_or_flags_before_mutation", [&] { b.load(bad); });
        equal("primitive_invalid_envelope_preserves_session", b.save(), stable);
    }
    // The checksum footer is not payload. A valid empty-vertex header needs
    // 108 bytes; leave only 100 real bytes, followed by a fresh checksum.
    auto truncated = stable; truncated.resize(payload + 100 + 8);
    history_word(truncated, begin, 108); history_word(truncated, payload, 0);
    history_word(truncated, payload + 4, 0); history_word(truncated, payload + 8, 0); rehash(truncated);
    rejected("primitive_footer_cannot_complete_truncated_payload", [&] { b.load(truncated); });
    equal("primitive_truncated_payload_preserves_session", b.save(), stable);
    auto bad = stable; bad[payload + 20] ^= 1; rehash(bad); bool bound = false;
    try { b.load(bad); } catch(const std::invalid_argument& error) { bound = std::string_view(error.what()) == "GS primitive differs from frontend PRIM"; }
    require(bound, "primitive_register_binding_before_mutation"); equal("primitive_binding_preserves_session", b.save(), stable);
    b.reset(); b.load(stable); b.send(3, std::span(packet).subspan(22)); const auto restored = read(b, 3);
    auto legacy3 = stable; legacy3.erase(legacy3.begin() + begin, legacy3.begin() + begin + 4 + history_word(stable, begin) + 16);
    history_word(legacy3, 8, 3); rehash(legacy3); b.reset(); b.load(legacy3); b.send(3, std::span(packet).subspan(22));
    require(read(b, 3) != restored, "primitive_omitting_only_vertex_supplement_changes_render");
    b.reset(); b.load(stable); equal("primitive_complete_envelope_roundtrip", b.save(), stable);
    // The original fan keeps its logical next counter after a flush compacts
    // live vertices to two. next > count is valid; xy_tail is a u32 ring counter.
    b.reset(); primitive_seed(b,3,0); const auto fan = primitive_packet({5,7,0,1});
    b.send(3,std::span(fan).first(47)); (void)b.save(); const auto live = gswgpu::primitive_state::capture();
    require(live.vertices.size() == 2 && live.next == 7 && live.xy_tail == 2,
        "primitive_original_fan_next_beyond_tail_preserved");
    const auto encoded = gswgpu::primitive_state::encode(live);
    equal("primitive_fan_cursor_codec_roundtrip", gswgpu::primitive_state::encode(gswgpu::primitive_state::decode(encoded)), encoded);
    b.reset(); primitive_seed(b,3,0); const auto lines = primitive_packet({1,9,0,0});
    b.send(3,std::span(lines).first(57)); (void)b.save();
    require(gswgpu::primitive_state::capture().xy_tail == 9, "primitive_original_XY_counter_exceeds_ring_slot_count");
}
template<class Backend> std::vector<u32> primitive_long_strip(Backend& b, bool restore) {
    b.reset(); primitive_seed(b, 3, 0);
    auto setup = primitive_packet({4,1,0,1}, 0); b.send(3, setup);
    constexpr unsigned chunks = 100, per_chunk = 1000;
    for (unsigned chunk = 0; chunk < chunks; ++chunk) {
        Packet p{{u64(per_chunk) | (1ULL << 15) | (1ULL << 60), GIF_REG_A_D}};
        for (unsigned i = 0; i < per_chunk; ++i) {
            const auto n = chunk * per_chunk + i;
            const unsigned x = n % 3 == 0 ? 4 : n % 3 == 1 ? 59 : 4;
            const unsigned y = n % 3 == 2 ? 59 : 4;
            p.push_back({u64((x+3)*16+8) | (u64((y+5)*16+8) << 16) | (u64(n) << 32), GIF_A_D_REG_XYZ3});
        }
        b.send(3, p);
    }
    if (restore) { const auto state = b.save(); b.reset(); b.load(state); }
    // Nonzero color and Q are supplied after the skipped history.
    b.send(3, ad({{GIF_A_D_REG_RGBAQ, 0x80c07030ULL | (0x3f800000ULL << 32)},
        {GIF_A_D_REG_ST, 0x3f0000003f000000ULL},
        {GIF_A_D_REG_XYZ2, (62ULL * 16 + 8) | ((62ULL * 16 + 8) << 16)}}));
    return read(b,3);
}
void primitive_state_checks(bool strict_flush) {
    UI ui; std::vector<PrimitiveCase> cases;
    for (unsigned prim : {1u,2u,3u,4u,5u,6u}) for (unsigned variant : {0u,1u,2u}) for (unsigned context : {0u,1u}) {
        const std::vector<unsigned> cuts = prim == 3 ? std::vector<unsigned>{1,2,5} :
            prim == 4 || prim == 5 ? std::vector<unsigned>{1,2,3,7} : std::vector<unsigned>{1,3};
        for (auto cut : cuts) cases.push_back({prim,cut,variant,context});
    }
    for (unsigned scale : {1u,2u,4u}) for (unsigned path : {1u,2u,3u}) {
        struct Reference { std::vector<u32> continuous, save_only; };
        std::vector<Reference> reference;
        { Metal original(scale); for (auto c : cases) reference.push_back({primitive_run(original,path,c,0), primitive_run(original,path,c,1)}); }
        {
            Subject b(nullptr,scale);
            for (std::size_t i = 0; i < cases.size(); ++i) {
                const auto c = cases[i];
                std::printf("PRIMITIVE_CASE scale=%u path=%u prim=%u prefix=%u variant=%u context=%u\n",scale,path,c.prim,c.prefix,c.variant,c.context);
                const auto& baseline = reference[i];
                const auto continuous = primitive_run(b,path,c,0);
                const auto saved = primitive_run(b,path,c,1), resumed = primitive_run(b,path,c,2);
                std::size_t visible = 0, flush_delta = 0;
                for (std::size_t j = 0; j < continuous.size(); ++j) {
                    visible += continuous[j] != (0x80000000u | (u32(j) * 71u & 0xffffffu));
                    flush_delta += baseline.continuous[j] != baseline.save_only[j];
                }
                require(visible != 0, "primitive_fixture_really_draws_visible_pixels");
                equal("primitive_continuous_vs_original_GS", continuous, baseline.continuous);
                equal("primitive_save_only_vs_original_GS_save_only", saved, baseline.save_only);
                equal("primitive_restored_vs_original_GS_save_only", resumed, baseline.save_only);
                // A transport match is separate from the original frontend's
                // flush invariance. Keep every difference visible and give the
                // strict reference gate its own nonzero exit status.
                if (flush_delta) std::printf("REFERENCE_FLUSH_DIFFERENCE prim=%u prefix=%u scale=%u path=%u variant=%u context=%u different_pixels=%zu\n",
                    c.prim,c.prefix,scale,path,c.variant,c.context,flush_delta);
                if (strict_flush) equal("primitive_original_save_only_vs_continuous_strict_gate", baseline.save_only, baseline.continuous);
            }
            primitive_rejections(b);
        }
    }
    std::vector<u32> long_reference;
    { Metal original(1); long_reference = primitive_long_strip(original, false); }
    { Subject b(nullptr,1); const auto resumed = primitive_long_strip(b,true);
        equal("primitive_large_skipped_strip_preserves_growth_and_cursors", resumed, long_reference);
        std::size_t visible = 0; for (std::size_t i = 0; i < resumed.size(); ++i) visible += resumed[i] != (0x80000000u | (u32(i) * 71u & 0xffffffu));
        require(visible != 0, "primitive_large_skipped_strip_really_draws_after_compaction");
    }
}
