// SPDX-License-Identifier: GPL-3.0-or-later
// Own GPU targets/dirty records. Exercises real Metal planes and the GS codec.
void target_pixels_checks() {
    UI ui;
    {
        Subject subject(nullptr, 1);
        for (unsigned scale : {1u, 2u, 3u, 4u, 8u}) {
            subject.reset(); std::vector<std::vector<u8>> expected;
            const u64 epoch = 0x1234567800000030ULL;
            GSState::s_n = epoch; GSState::s_transfer_n = epoch + 7; GSState::s_last_transfer_draw_n = epoch - 1;
            for (unsigned kind : {0u, 1u}) {
                GIFRegTEX0 tex{}; tex.TBP0 = kind ? 4096 : 0; tex.TBW = 1; tex.PSM = kind ? PSMZ32 : PSMCT32;
                auto* t = GSTextureCache::Target::Create(tex, 31, 27, float(scale), kind, false);
                require(t != nullptr, "target_pixels_original_create");
                const unsigned w = 31 * scale, h = 27 * scale; const std::size_t n = std::size_t(w) * h;
                std::vector<u8> pixels(n * (kind ? 5 : 4)); u32 seed = 0x43533600u + scale + kind;
                for (std::size_t i = 0; i < n; ++i) {
                    seed = seed * 1664525u + 1013904223u;
                    const u32 value = kind ? 0x3f000000u | (seed & 0x7fffffu) : seed;
                    std::memcpy(pixels.data() + i * 4, &value, 4);
                    if (kind) pixels[n * 4 + i] = u8(seed >> 24);
                }
                if (kind) {
                    // Independent native clears establish which Metal plane is which.
                    g_gs_device->ClearDepth(t->m_texture, 0.25f); snapshot_test_clear_stencil(*t->m_texture, 0x5a);
                    auto cleared = gswgpu::metal::read_depth(*t->m_texture);
                    std::vector<u8> clear_expected(n * 5, 0x5a); const u32 z = 0x3e800000u;
                    for (std::size_t i = 0; i < n; ++i) std::memcpy(clear_expected.data() + i * 4, &z, 4);
                    equal("target_depth_stencil_independent_clear_planes", cleared, clear_expected);
                    gswgpu::metal::write_depth(*t->m_texture, pixels);
                    rejected("target_depth_short_input_refused", [&] { gswgpu::metal::write_depth(*t->m_texture, std::span<const u8>(pixels).first(pixels.size() - 1)); });
                } else require(t->m_texture->Update(t->m_texture->GetRect(), pixels.data(), w * 4), "target_color_upload");
                t->m_age = 17 + kind; t->m_valid = GSVector4i(0, 0, 31, 27); t->m_drawn_since_read = GSVector4i(1, 2, 30, 26);
                t->m_last_draw = epoch - 1 - kind; t->readbacks_since_draw = 2 + kind;
                t->m_alpha_range = true; t->m_alpha_min = 7; t->m_alpha_max = 221; t->OffsetHack_modxy = 0.125f;
                t->m_valid_rgb = true; t->m_valid_alpha_low = kind; t->m_valid_alpha_high = !kind;
                GSVector4i dirty(2, 3, 9, 11); RGBAMask rgba{}; rgba._u32 = 9;
                t->m_dirty.emplace_back(dirty, PSMCT32, 1, rgba, true); expected.push_back(std::move(pixels));
            }
            const auto captured = gswgpu::target_state::capture(); require(captured.targets.size() == 2, "target_pixels_capture_both_kinds");
            for (unsigned kind = 0; kind < 2; ++kind) equal("target_pixels_exact_physical_capture", captured.targets.at(kind).pixels, expected[kind]);
            std::vector<u8> encoded; gswgpu::target_state::append(encoded, captured);
            // Rehashed GS envelopes below cover actual GPU non-mutation. These
            // typed dirty records isolate the core's cross-PSM multiply inputs.
            auto invalid_dirty = captured;
            invalid_dirty.targets[0].dirty[0].rect[0] = 0x7fffffff;
            invalid_dirty.targets[0].dirty[0].psm = PSMCT16;
            rejected("target_pixels_dirty_geometry_refused_before_encoding", [&] {
                std::vector<u8> bytes; gswgpu::target_state::append(bytes, invalid_dirty);
            });
            auto invalid_dirty_bytes = encoded;
            const std::size_t target_at = 152 + 4 + captured.transfers.size() * 36 + 4;
            history_word(invalid_dirty_bytes, target_at + 104, 0x7fffffffu);
            history_word(invalid_dirty_bytes, target_at + 120, PSMCT16);
            rejected("target_pixels_dirty_geometry_refused_before_decode", [&] { (void)gswgpu::target_state::decode(invalid_dirty_bytes); });
            const auto decoded = gswgpu::target_state::decode(encoded); subject.reset(); GSState::s_n = 1; GSState::s_transfer_n = 0;
            gswgpu::target_state::restore(decoded);
            require(GSState::s_n == epoch && GSState::s_transfer_n == epoch + 7 && GSState::s_last_transfer_draw_n == epoch - 1,
                "target_pixels_restore_draw_and_transfer_epochs");
            const auto targets = g_texture_cache->GetSnapshotTargets(); require(targets.size() == 2, "target_pixels_restores_both_kinds");
            for (unsigned kind = 0; kind < 2; ++kind) {
                const auto* t = targets.at(kind);
                require(t->m_type == int(kind) && t->m_age == int(17 + kind) && t->m_scale == scale &&
                    t->m_last_draw == epoch - 1 - kind && t->readbacks_since_draw == int(2 + kind) &&
                    t->m_alpha_range && t->m_alpha_min == 7 && t->m_alpha_max == 221 && t->OffsetHack_modxy == 0.125f &&
                    t->m_valid_rgb && t->m_valid_alpha_low == bool(kind) && t->m_valid_alpha_high == !kind &&
                    t->m_valid.eq(GSVector4i(0, 0, 31, 27)) && t->m_drawn_since_read.eq(GSVector4i(1, 2, 30, 26)) &&
                    t->m_dirty.size() == 1 && t->m_dirty[0].r.eq(GSVector4i(2, 3, 9, 11)) &&
                    t->m_dirty[0].psm == PSMCT32 && t->m_dirty[0].bw == 1 && t->m_dirty[0].rgba._u32 == 9 && t->m_dirty[0].req_linear,
                    "target_pixels_metadata_survives_original_cache_creation");
            }
            const auto restored = gswgpu::target_state::capture();
            for (unsigned kind = 0; kind < 2; ++kind) equal("target_pixels_all_restored_RGBA_depth_stencil", restored.targets.at(kind).pixels, expected[kind]);
            std::vector<u8> roundtrip; gswgpu::target_state::append(roundtrip, restored); equal("target_pixels_canonical_codec_roundtrip", roundtrip, encoded);
        }
        // Real AotSession envelope, de/interleave dirty records and compressed data.
        subject.reset(); subject.send(3, rta_clear_packet(47, 79)); subject.send(3, rta_gradient(3));
        const auto stable = subject.save(); require(history_word(stable, 8) == 5, "target_pixels_Metal_writes_format5");
        const std::size_t history = 260 + history_word(stable, 256);
        const std::size_t primitive_at = history + 4 + history_word(stable, history) * 16;
        const std::size_t body = primitive_at + 4 + history_word(stable, primitive_at) + 16;
        const std::size_t count_offset = body + 152 + 4 + history_word(stable, body + 152) * 36;
        require(history_word(stable, count_offset) > 0, "target_pixels_envelope_contains_GPU_targets");
        const std::size_t first = count_offset + 4; std::vector<std::vector<u8>> malformed;
        for (auto [offset, value] : {std::pair{body + 24, 0xffffffffu}, {body + 28, 17u}, {body + 36, 4u}, {count_offset, 257u}, {first, 2u}, {first + 28, 0u}, {first + 36, 0x7fc00000u},
                {first + 36, 0x41100000u}, {first + 40, 61u}, {first + 56, 0x7f800000u}, {first + 64, 1024u},
                {first + 100, 65537u}, {first + 68, 0x7fffffffu}, {first + 84, 0x80000000u}}) {
            auto bad = stable; history_word(bad, offset, value); rehash(bad); malformed.push_back(std::move(bad));
        }
        // This own target has no pending dirty records after the renderer flush.
        require(history_word(stable, first + 100) == 0, "target_pixels_corruption_case_has_no_dirty_records");
        for (auto [offset, value] : {std::pair{first + 104, 0u}, {first + 108, 16385u},
                {first + 112, 1u}, {first + 116, 0xffffffffu}}) {
            auto bad = stable; history_word(bad, offset, value); rehash(bad); malformed.push_back(std::move(bad));
        }
        auto bad = stable; bad.at(first + 120) ^= 0xff; rehash(bad); malformed.push_back(std::move(bad));
        for (const auto& bytes : malformed) {
            rejected("target_pixels_corruption_before_GPU_mutation", [&] { subject.load(bytes); });
            equal("target_pixels_corruption_preserves_full_session", subject.save(), stable);
        }
        // Locally valid nibble corruption must reach the binding to Freeze,
        // including idle paths for which Defrost's SetTag returns early.
        for (unsigned path = 0; path < 4; ++path) {
            const std::size_t at = body + 24 + path * 32;
            require(history_word(stable, at) == 0, "target_pixels_binding_case_uses_idle_path");
            auto mismatch = stable; mismatch.at(at + 16) ^= 1; rehash(mismatch);
            bool bound = false;
            try { subject.load(mismatch); }
            catch (const std::invalid_argument& error) {
                bound = std::string_view(error.what()) == "GS expanded GIF state differs from frontend payload";
            }
            require(bound, "target_pixels_GIF_binding_rejects_permitted_nibble_before_mutation");
            equal("target_pixels_GIF_binding_preserves_full_session", subject.save(), stable);
        }
        const auto continuation = [&] {
            subject.send(3, draw(0x806030d0u, 15)); subject.session.wait();
            return gswgpu::target_state::capture();
        };
        const auto continued = continuation(); subject.reset(); subject.load(stable);
        const auto resumed = continuation();
        require(continued.targets.size() == resumed.targets.size(), "target_pixels_partial_pass_same_target_count");
        for (std::size_t i = 0; i < continued.targets.size(); ++i)
            equal("target_pixels_partial_pass_preserves_untouched_regions", resumed.targets[i].pixels, continued.targets[i].pixels);
        subject.reset(); subject.load(stable); equal("target_pixels_full_envelope_roundtrip", subject.save(), stable);
        auto old3 = stable; history_word(old3, 8, 3); old3.erase(old3.begin() + primitive_at, old3.begin() + body); rehash(old3);
        subject.load(old3); require(!g_texture_cache->GetSnapshotTargets().empty(), "target_pixels_legacy3_retains_GPU_history");
        auto old2 = stable; history_word(old2, 8, 2); old2.erase(old2.begin() + primitive_at, old2.end() - 8); rehash(old2);
        subject.load(old2); require(g_texture_cache->GetSnapshotTargets().empty(), "target_pixels_legacy2_has_no_invented_GPU_history");
        auto old1 = old2; history_word(old1, 8, 1); old1.erase(old1.begin() + history, old1.end() - 8); rehash(old1);
        subject.load(old1); require(g_texture_cache->GetSnapshotTargets().empty(), "target_pixels_legacy1_remains_readable");
    }
    {
        // A real noisy 4K-wide target makes the compressed envelope exceed the
        // previous 16 MiB transport cap; this is capacity, not FPS evidence.
        Subject subject(nullptr, 8); GIFRegTEX0 tex{}; tex.TBW = 8; tex.PSM = PSMCT32;
        auto* target = GSTextureCache::Target::Create(tex, 512, 256, 8.f, GSTextureCache::RenderTarget, false);
        require(target != nullptr, "target_pixels_large_original_target");
        const unsigned width = 4096, height = 2048; std::vector<u32> pattern(std::size_t(width) * height);
        u32 seed = 0x34545347; for (auto& pixel : pattern) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; pixel = seed; }
        require(target->m_texture->Update(target->m_texture->GetRect(), pattern.data(), width * 4), "target_pixels_large_upload");
        target->m_texture->SetState(GSTexture::State::Dirty);
        target->UpdateValidity(GSVector4i(0, 0, 512, 256)); target->UpdateDrawn(GSVector4i(0, 0, 512, 256));
        target->m_valid_rgb = target->m_valid_alpha_low = target->m_valid_alpha_high = true;
        const auto saved = subject.save();
        require(saved.size() > (16u << 20) + 268 && saved.size() <= gswgpu::AotSession::maxSnapshotBytes,
            "target_pixels_real_envelope_exceeds_previous_transport_cap");
        subject.reset(); subject.load(saved); const auto restored = gswgpu::target_state::capture();
        require(restored.targets.size() == 1 && restored.targets[0].pixels.size() == pattern.size() * 4,
            "target_pixels_large_physical_size");
        std::vector<u8> expected(pattern.size() * 4); std::memcpy(expected.data(), pattern.data(), expected.size());
        equal("target_pixels_large_real_GPU_roundtrip", restored.targets.at(0).pixels, expected);
        std::printf("TARGET_PIXEL_CAPACITY internal_scale=8 physical=%ux%u snapshot_bytes=%zu\n", width, height, saved.size());
    }
    // Existing varied gradients/feedback required with an actual session at
    // every native scale, independent of the raw Freeze reference's limit.
    for (unsigned scale : {1u, 2u, 4u}) {
        Subject subject(nullptr, scale);
        for (unsigned h : {65u, 67u, 79u, 95u})
            for (unsigned v = 0; v < 8; ++v) rta_clear_history(subject, h, v);
    }
}
