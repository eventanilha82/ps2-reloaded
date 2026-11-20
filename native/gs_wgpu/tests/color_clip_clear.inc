// SPDX-License-Identifier: GPL-3.0-or-later
// Same-batch ColorClip uses original GS coverage and shaders. Separate,
// unblended triangles provide the number of contributions at each pixel.
void color_clip_clear_checks() {
    struct RestoreOptions {
        Pcsx2Config::GSOptions saved = GSConfig;
        ~RestoreOptions() { GSConfig = saved; }
    } restore_options;
    GSConfig.DisableFramebufferFetch = true;
    GSConfig.HWROV = false;
    GSConfig.UseDebugBlend = false;
    GSConfig.AccurateBlendingUnit = AccBlendLevel::Minimum;
    GSConfig.UserHacks_ReadTCOnClose = false;

    constexpr u32 seed = 0xc0bd4d7b, source = 0x8061d3ad;
    constexpr u32 covered = (seed & 0xff000000) | (source & 0xffffff);
    const std::array<std::array<unsigned, 2>, 3> first{{{36, 54}, {932, 190}, {266, 954}}};
    const std::array<std::array<unsigned, 2>, 3> second{{{156, 126}, {1002, 398}, {522, 1018}}};
    for (unsigned scale : {1u, 2u, 3u, 4u}) {
        UI ui;
        Metal backend(scale);
        const unsigned side = 64 * scale;
        const std::vector<u32> initial(side * side, seed);
        const auto download = [&](GSTexture* texture) {
            const auto rect = texture->GetRect();
            auto copy = g_gs_device->CreateDownloadTexture(rect.z, rect.w, texture->GetFormat());
            if (!copy) throw std::runtime_error("ColorClip regression download allocation failed");
            copy->CopyFromTexture(rect, texture, rect, 0, true);
            copy->Flush();
            std::vector<u32> pixels(rect.z * rect.w);
            if (!copy->ReadTexels(rect, pixels.data(), rect.z * sizeof(u32)))
                throw std::runtime_error("ColorClip regression download failed");
            return pixels;
        };
        const auto render = [&](unsigned geometry, bool blend, bool materialize) {
            backend.reset();
            g_texture_cache->GetTargetSize(0, 1, PSMCT32, 64, 64, true);
            backend.send(3, ad({{GIF_A_D_REG_PRMODECONT, 1}, {GIF_A_D_REG_FRAME_1, 1ULL << 16},
                {GIF_A_D_REG_ZBUF_1, 1ULL << 32}, {GIF_A_D_REG_XYOFFSET_1, 0},
                {GIF_A_D_REG_SCISSOR_1, (63ULL << 16) | (63ULL << 48)},
                {GIF_A_D_REG_TEST_1, 0x30000}, {GIF_A_D_REG_COLCLAMP, 1},
                {GIF_A_D_REG_PRIM, 6}, {GIF_A_D_REG_RGBAQ, u64(seed) | (0x3f800000ULL << 32)},
                {GIF_A_D_REG_XYZ2, 0}, {GIF_A_D_REG_XYZ2, 1024ULL | (1024ULL << 16)}}));
            g_gs_renderer->Flush(GSState::SAVESTATE);
            GSTextureCache::Target* target = nullptr;
            for (const auto* candidate : g_texture_cache->GetSnapshotTargets())
                if (candidate->m_type == 0 && candidate->m_TEX0.TBP0 == 0)
                    target = const_cast<GSTextureCache::Target*>(candidate);
            if (!target || target->m_unscaled_size.x != 64 || target->m_unscaled_size.y != 64 ||
                !target->m_dirty.empty() || g_gs_device->GetColorClipTexture())
                throw std::runtime_error("ColorClip regression target differs");

            // These are explicitly authored API inputs. Keep the deferred
            // clear unobserved until the draw; readback would select Dirty.
            g_gs_device->ClearRenderTarget(target->m_texture, seed);
            target->m_valid = GSVector4i(0, 0, 64, 64);
            target->m_drawn_since_read = target->m_valid;
            target->m_rt_alpha_scale = false;
            target->m_valid_rgb = target->m_valid_alpha_low = target->m_valid_alpha_high = true;
            target->m_alpha_min = target->m_alpha_max = 192;
            target->m_alpha_range = false;
            if (materialize)
                equal("ColorClip_materialized_input", download(target->m_texture), initial);
            else
                require(target->m_texture->GetState() == GSTexture::State::Cleared &&
                    target->m_texture->GetClearColor() == seed, "ColorClip_deferred_input");

            auto packet = ad({{GIF_A_D_REG_PRMODECONT, 1},
                {GIF_A_D_REG_FRAME_1, (1ULL << 16) | (0xff000000ULL << 32)},
                {GIF_A_D_REG_ZBUF_1, 1ULL << 32}, {GIF_A_D_REG_XYOFFSET_1, 0},
                {GIF_A_D_REG_SCISSOR_1, (63ULL << 16) | (63ULL << 48)},
                {GIF_A_D_REG_TEST_1, 0x30000}, {GIF_A_D_REG_COLCLAMP, blend ? 0ULL : 1ULL},
                {GIF_A_D_REG_FBA_1, 0}, {GIF_A_D_REG_PABE, 0}, {GIF_A_D_REG_DTHE, 0},
                {GIF_A_D_REG_SCANMSK, 0}, {GIF_A_D_REG_ALPHA_1, 0x68ULL | (128ULL << 32)},
                {GIF_A_D_REG_PRIM, 3ULL | (blend ? 1ULL << 6 : 0)},
                {GIF_A_D_REG_RGBAQ, u64(source) | (0x3f800000ULL << 32)}});
            const auto append = [&](const auto& triangle) {
                for (const auto& point : triangle)
                    packet.push_back({u64(point[0]) | (u64(point[1]) << 16), GIF_A_D_REG_XYZ2});
            };
            if (geometry != 1) append(first);
            if (geometry != 0) append(second);
            packet[0].lo = (packet[0].lo & ~0x7fffULL) | (packet.size() - 1);
            backend.send(3, packet);
            g_gs_renderer->Flush(GSState::SAVESTATE);
            require(!g_gs_device->GetColorClipTexture(), "ColorClip_resolved_after_batch");
            return download(target->m_texture);
        };

        const auto first_pixels = render(0, false, false);
        const auto second_pixels = render(1, false, false);
        std::vector<u32> expected(initial.size(), seed);
        std::array<std::size_t, 3> counts{};
        for (std::size_t i = 0; i < expected.size(); ++i) {
            if ((first_pixels[i] != seed && first_pixels[i] != covered) ||
                (second_pixels[i] != seed && second_pixels[i] != covered))
                throw std::runtime_error("ColorClip coverage oracle has an unexpected color");
            const unsigned contributions = unsigned(first_pixels[i] == covered) +
                unsigned(second_pixels[i] == covered);
            ++counts[contributions];
            for (unsigned channel = 0; channel < 3; ++channel) {
                const unsigned shift = channel * 8;
                const u32 value = (((seed >> shift) & 255) +
                    contributions * ((source >> shift) & 255)) & 255;
                expected[i] = (expected[i] & ~(255u << shift)) | (value << shift);
            }
        }
        require(counts[0] && counts[1] && counts[2], "ColorClip_zero_one_two_contributions");
        equal("ColorClip_deferred_clear_modulo_RGB_and_masked_alpha", render(2, true, false), expected);
        equal("ColorClip_materialized_clear_modulo_RGB_and_masked_alpha", render(2, true, true), expected);
        std::printf("COLOR_CLIP_CLEAR scale=%u zero=%zu one=%zu two=%zu\n",
            scale, counts[0], counts[1], counts[2]);
    }
}
