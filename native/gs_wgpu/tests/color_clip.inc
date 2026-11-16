// SPDX-License-Identifier: GPL-3.0-or-later
// Own inputs. Original GS/Metal and integer pixels are independent oracles.
void color_clip_checks(GSDeviceWGPU& device, bool strict_metal_clear)
{
    using Mode = GSHWDrawConfig::ColClipMode;
    const auto read_wide = [&](GSDevice& backend, GSTexture* texture) {
        auto download = backend.CreateDownloadTexture(texture->GetWidth(), texture->GetHeight(), GSTexture::Format::ColorClip);
        download->CopyFromTexture(texture->GetRect(), texture, texture->GetRect(), 0, true); download->Flush();
        std::vector<u32> words(size_t(texture->GetWidth()) * texture->GetHeight() * 2);
        require(download->ReadTexels(texture->GetRect(), words.data(), texture->GetWidth() * 8), "download pending colclip words");
        return words;
    };
    const auto render = [&](GSDevice& backend, bool original_metal) {
        std::vector<std::vector<u32>> outputs;
        const u16 indices[] = {0, 1, 2};
        const auto record = [&](const char* name, GSTexture* target, const std::vector<u32>& expected) {
            outputs.push_back(read(backend, target)); compare(name, outputs.back(), expected);
        };
        const auto color_at = [](u32 value) { return std::array<u32, 4>{value & 255, (value >> 8) & 255,
            (value >> 16) & 255, value >> 24}; };
        for (unsigned scale : {1u, 2u, 4u}) for (bool dirty : {false, true}) {
            const unsigned side = 16 * scale;
            const auto background = dirty ? pattern(side, side) : std::vector<u32>(side * side, 0xa35b9dce);
            for (bool early : {false, true}) for (bool masked_feedback : {false, true}) {
                std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(side, side, GSTexture::Format::Color));
                if (dirty) require(target->Update(target->GetRect(), background.data(), side * 4), "upload colclip background");
                else backend.ClearRenderTarget(target.get(), background[0]);
                // The pinned Metal clear branch divides by cxpr(int) bit
                // patterns. Keep that differential available as an explicit
                // failing mode; compare equivalent materialized pixels here.
                if (original_metal && !dirty && !strict_metal_clear)
                    compare("Metal_materialized_colclip_clear_input", read(backend, target.get()), background);
                auto expected = background;
                std::vector<std::array<u32, 4>> wide;
                for (u32 pixel : background) wide.push_back(color_at(pixel));
                GSVector4i pending;
                auto vertices = triangle(0x80c0b0a0);
                auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
                const auto area = [&](unsigned x, unsigned y, unsigned z, unsigned w) {
                    return GSVector4i(x * scale, y * scale, z * scale, w * scale);
                };
                const auto write = [&](const GSVector4i& rectangle, u32 value, unsigned operation) {
                    const auto source = color_at(value);
                    for (int y = rectangle.y; y < rectangle.w; y++) for (int x = rectangle.x; x < rectangle.z; x++) {
                        auto& pixel = wide[y * side + x];
                        for (unsigned c = 0; c < 3; c++) pixel[c] = operation == 1 ? pixel[c] + source[c] :
                            operation == 2 ? (source[c] & ~31u) | (pixel[c] & 31u) : source[c];
                        pixel[3] = source[3];
                    }
                };
                const auto resolve = [&](const GSVector4i& rectangle) {
                    for (int y = rectangle.y; y < rectangle.w; y++) for (int x = rectangle.x; x < rectangle.z; x++) {
                        const auto& pixel = wide[y * side + x];
                        expected[y * side + x] = (pixel[0] & 255) | ((pixel[1] & 255) << 8) |
                            ((pixel[2] & 255) << 16) | (pixel[3] << 24);
                    }
                };
                config.colclip_mode = Mode::ConvertOnly; config.ps.colclip_hw = 1;
                config.drawarea = config.scissor = area(1, 2, 9, 10);
                backend.RenderHW(config); write(config.drawarea, 0x80c0b0a0, 0); pending = config.drawarea;
                auto* retained = backend.GetColorClipTexture();
                require(retained && retained->GetFormat() == GSTexture::Format::ColorClip, "retain native colclip target");
                const auto record_wide = [&] {
                    std::vector<u32> expected_words(wide.size() * 2);
                    for (unsigned i = 0; i < wide.size(); i++) {
                        const auto& pixel = wide[i];
                        expected_words[2 * i] = pixel[0] | (pixel[1] << 16);
                        expected_words[2 * i + 1] = pixel[2] | ((pixel[3] * 257u) << 16);
                    }
                    outputs.push_back(read_wide(backend, retained));
                    compare("colclip_pending_native_u16", outputs.back(), expected_words);
                };
                record_wide();
                record("colclip_ConvertOnly_preserves_original", target.get(), expected);

                vertices = triangle(0x81a0b0c0);
                config.colclip_mode = Mode::NoModify; config.ps.colclip_hw = 0;
                config.drawarea = config.scissor = area(6, 5, 14, 14);
                if (masked_feedback) {
                    config.ps.fbmask = 1; config.cb_ps.FbMask = GSVector4i(31, 31, 31, 0);
                    config.require_one_barrier = true;
                } else config.blend = {true, GSDevice::CONST_ONE, GSDevice::CONST_ONE, GSDevice::OP_ADD,
                    GSDevice::CONST_ONE, GSDevice::CONST_ZERO, false, 0};
                backend.RenderHW(config); write(config.drawarea, 0x81a0b0c0, masked_feedback ? 2 : 1);
                pending = pending.runion(config.drawarea);
                require(backend.GetColorClipTexture() == retained, "NoModify reuses pending colclip target");
                record_wide();
                record("colclip_NoModify_preserves_original", target.get(), expected);

                vertices = triangle(0x82d0c0b0);
                config.ps.fbmask = 0; config.require_one_barrier = false;
                config.drawarea = config.scissor = area(0, 1, 5, 7);
                config.colclip_mode = early ? Mode::EarlyResolve : Mode::ResolveOnly;
                if (early) {
                    config.ps.colclip_hw = 0; config.blend = {};
                    resolve(pending);
                    for (int y = config.drawarea.y; y < config.drawarea.w; y++)
                        for (int x = config.drawarea.x; x < config.drawarea.z; x++) expected[y * side + x] = 0x82d0c0b0;
                } else {
                    config.blend = {true, GSDevice::CONST_ONE, GSDevice::CONST_ONE, GSDevice::OP_ADD,
                        GSDevice::CONST_ONE, GSDevice::CONST_ZERO, false, 0};
                    write(config.drawarea, 0x82d0c0b0, 1); resolve(pending.runion(config.drawarea));
                }
                backend.RenderHW(config);
                require(!backend.GetColorClipTexture(), "resolve releases retained colclip target");
                record(early ? "colclip_EarlyResolve_before_draw" : "colclip_ResolveOnly_after_draw", target.get(), expected);

                vertices = triangle(0x83715423); config.ps.colclip_hw = 0; config.colclip_mode = Mode::NoModify;
                config.blend = {}; config.drawarea = config.scissor = area(10, 0, 16, 4);
                backend.RenderHW(config);
                for (int y = config.drawarea.y; y < config.drawarea.w; y++)
                    for (int x = config.drawarea.x; x < config.drawarea.z; x++) expected[y * side + x] = 0x83715423;
                record("colclip_returns_to_color_pipeline", target.get(), expected);
            }
            for (bool alpha : {false, true}) {
                std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(side, side, GSTexture::Format::Color));
                if (dirty) require(target->Update(target->GetRect(), background.data(), side * 4), "upload combined colclip background");
                else backend.ClearRenderTarget(target.get(), background[0]);
                if (original_metal && !dirty && !strict_metal_clear)
                    compare("Metal_materialized_combined_clear_input", read(backend, target.get()), background);
                auto vertices = triangle(0x96e1a253);
                auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
                config.ps.colclip_hw = 1; config.colclip_mode = Mode::ConvertAndResolve;
                config.drawarea = config.scissor = GSVector4i(2 * scale, 3 * scale, 13 * scale, 12 * scale);
                config.colormask.key = 5;
                if (alpha) {
                    auto& second = config.alpha_second_pass; second.enable = true; second.ps = config.ps;
                    second.depth = config.depth; second.colormask.key = 10; second.ps_aref = 127;
                }
                backend.RenderHW(config);
                auto expected = background;
                for (int y = config.drawarea.y; y < config.drawarea.w; y++) for (int x = config.drawarea.x; x < config.drawarea.z; x++) {
                    auto& pixel = expected[y * side + x];
                    pixel = alpha ? 0x96e1a253 : (pixel & 0xff00ff00) | 0x00e10053;
                }
                require(!backend.GetColorClipTexture(), "combined conversion resolves in same draw");
                record(alpha ? "colclip_ConvertAndResolve_alpha" : "colclip_ConvertAndResolve_masks", target.get(), expected);
            }
        }
        // Utility conversions exercise all 16 source bits, independently of
        // GS drawing. Alpha values are byte-exact multiples of 257.
        for (unsigned scale : {1u, 2u, 4u}) {
            const unsigned side = 16 * scale;
            std::unique_ptr<GSTexture> source(backend.CreateRenderTarget(side, side, GSTexture::Format::Color));
            std::unique_ptr<GSTexture> own_wide(original_metal ? nullptr :
                backend.CreateFeedbackTarget(side, side, GSTexture::Format::ColorClip, false));
            std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(side, side, GSTexture::Format::Color));
            const auto data = pattern(side, side);
            require(source->Update(source->GetRect(), data.data(), side * 4), "upload colclip conversion source");
            auto vertices = triangle(0); auto config = configuration(source.get(), vertices.data(), indices, 3, 3);
            config.colormask.key = 0;
            // Metal keeps these converters in its RenderHW pipelines rather
            // than the generic StretchRect table. Exercise that original path.
            const auto initialize = [&]() -> GSTexture* {
                if (original_metal) {
                    config.rt = source.get(); config.colclip_mode = Mode::ConvertOnly; config.ps.colclip_hw = 1;
                    backend.RenderHW(config); return backend.GetColorClipTexture();
                }
                backend.StretchRect(source.get(), GSVector4(0, 0, 1, 1), own_wide.get(), GSVector4(own_wide->GetRect()), ShaderConvert::COLCLIP_INIT, Filter::Nearest);
                return own_wide.get();
            };
            GSTexture* wide = initialize(); require(wide, "initialized native colclip texture");
            const auto resolve = [&] {
                if (original_metal) {
                    config.rt = target.get(); config.colclip_mode = Mode::EarlyResolve; config.ps.colclip_hw = 0;
                    backend.RenderHW(config);
                } else backend.StretchRect(wide, GSVector4(0, 0, 1, 1), target.get(), GSVector4(target->GetRect()), ShaderConvert::COLCLIP_RESOLVE, Filter::Nearest);
            };
            auto download = backend.CreateDownloadTexture(side, side, GSTexture::Format::ColorClip);
            download->CopyFromTexture(wide->GetRect(), wide, wide->GetRect(), 0, true); download->Flush();
            std::vector<u32> raw(side * side * 2), expected(raw.size());
            require(download->ReadTexels(wide->GetRect(), raw.data(), side * 8), "download native colclip words");
            for (unsigned i = 0; i < data.size(); i++) {
                expected[2 * i] = (data[i] & 255) | (((data[i] >> 8) & 255) << 16);
                expected[2 * i + 1] = ((data[i] >> 16) & 255) | ((data[i] >> 24) * 257u << 16);
            }
            outputs.push_back(raw); compare("colclip_init_native_u16", raw, expected);
            resolve();
            record("colclip_init_resolve_round_trip", target.get(), data);
            const u32 values[] = {0, 1, 127, 128, 255, 256, 257, 511, 512, 1023, 4095, 32767, 32768, 65407, 65534, 65535};
            std::vector<u32> resolved(side * side);
            for (unsigned i = 0; i < resolved.size(); i++) {
                const u32 r = values[i % 16], g = values[(i + 5) % 16], b = values[(i + 11) % 16], a = (i * 73) & 255;
                raw[2 * i] = r | (g << 16); raw[2 * i + 1] = b | ((a * 257u) << 16);
                resolved[i] = (r & 255) | ((g & 255) << 8) | ((b & 255) << 16) | (a << 24);
            }
            if (original_metal) {
                wide = initialize();
                // Its early upload encoder may run before a queued draw to
                // the same target. Complete reference initialization first.
                download->CopyFromTexture(wide->GetRect(), wide, wide->GetRect(), 0, true); download->Flush();
                std::vector<u32> initialized(raw.size());
                require(download->ReadTexels(wide->GetRect(), initialized.data(), side * 8), "complete Metal colclip init before synthetic upload");
                compare("Metal_quiesced_colclip_before_upload", initialized, expected);
            }
            require(wide->Update(wide->GetRect(), raw.data(), side * 8), "upload own full-range colclip words");
            download->CopyFromTexture(wide->GetRect(), wide, wide->GetRect(), 0, true); download->Flush();
            std::vector<u32> uploaded(raw.size());
            require(download->ReadTexels(wide->GetRect(), uploaded.data(), side * 8), "download uploaded native colclip words");
            outputs.push_back(uploaded); compare("colclip_native_u16_upload_round_trip", uploaded, raw);
            resolve();
            record("colclip_resolve_low_u8_preserves_alpha", target.get(), resolved);
        }
        return outputs;
    };
    const auto candidate = render(device, false);
    for (unsigned scale : {1u, 2u, 4u}) {
        const unsigned side = 16 * scale;
        const u16 indices[] = {0, 1, 2};
        auto vertices = triangle(0x90807060);
        std::unique_ptr<GSTexture> target(device.CreateRenderTarget(side, side, GSTexture::Format::Color));
        device.ClearRenderTarget(target.get(), 0xa1234567);
        auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
        config.ps.colclip_hw = 1; config.colclip_mode = Mode::ConvertOnly;
        config.drawarea = config.scissor = GSVector4i(2 * scale, 3 * scale, 12 * scale, 13 * scale);
        device.RenderHW(config);
        auto* pending = device.GetColorClipTexture(); const auto before = read_wide(device, pending);
        for (bool alpha : {false, true}) {
            auto invalid = config; invalid.ps.colclip_hw = 0;
            invalid.colclip_mode = alpha ? Mode::ResolveOnly : Mode::EarlyResolve;
            if (alpha) { invalid.alpha_second_pass.enable = true; invalid.alpha_second_pass.ps = invalid.ps; invalid.alpha_second_pass.ps.rov_color = 1; }
            else invalid.ps.rov_color = 1;
            const auto draws = device.draw_calls; bool rejected = false;
            try { device.RenderHW(invalid); }
            catch (const std::runtime_error& error) { rejected = std::string(error.what()) == "GSDeviceWGPU unimplemented: ROV draw"; }
            require(rejected && device.draw_calls == draws && device.GetColorClipTexture() == pending &&
                invalid.rt == target.get() && !invalid.ps.colclip_hw && invalid.colclip_mode == (alpha ? Mode::ResolveOnly : Mode::EarlyResolve),
                "refused draw preserves pending clip and caller configuration");
            compare("refused_draw_preserves_pending_colclip", read_wide(device, pending), before);
            compare("refused_draw_preserves_original_target", read(device, target.get()), std::vector<u32>(side * side, 0xa1234567));
        }
        std::vector<u32> expected(side * side, 0xa1234567);
        for (int y = config.drawarea.y; y < config.drawarea.w; y++)
            for (int x = config.drawarea.x; x < config.drawarea.z; x++) expected[y * side + x] = 0x90807060;
        config.ps.colclip_hw = 0; config.colclip_mode = Mode::EarlyResolve;
        config.drawarea = config.scissor = GSVector4i(0);
        device.RenderHW(config);
        require(!device.GetColorClipTexture(), "empty-scissor EarlyResolve releases pending clip");
        compare("empty_scissor_preserves_required_resolve", read(device, target.get()), expected);
        vertices = triangle(0x91c0a080);
        config.ps.colclip_hw = 1; config.colclip_mode = Mode::ConvertOnly;
        config.drawarea = config.scissor = GSVector4i(4 * scale, 1 * scale, 14 * scale, 9 * scale);
        device.RenderHW(config); pending = device.GetColorClipTexture();
        const GSVector4 area(config.colclip_update_area);
        device.StretchRect(pending, area / GSVector4(GSVector4i(pending->GetSize()).xyxy()), target.get(), area,
            ShaderConvert::COLCLIP_RESOLVE, Filter::Nearest);
        device.Recycle(pending); device.SetColorClipTexture(nullptr);
        for (int y = config.drawarea.y; y < config.drawarea.w; y++)
            for (int x = config.drawarea.x; x < config.drawarea.z; x++) expected[y * side + x] = 0x91c0a080;
        compare("frontend_resolve_and_recycle", read(device, target.get()), expected);
        config.colclip_mode = Mode::ConvertOnly;
        device.RenderHW(config);
        require(device.GetColorClipTexture(), "new clip after frontend recycle");
        target.reset();
        device.Destroy(); device.Destroy();
        require(!device.GetColorClipTexture(), "Destroy releases unresolved clip exactly once");
        require(device.Create(GSVSyncMode::Disabled, false), "recreate after unresolved clip teardown");
    }
    auto keep_candidate = std::move(g_gs_device);
    const ScopedGuard restore([&] {
        if (g_gs_device) { g_gs_device->Destroy(); g_gs_device.reset(); }
        g_gs_device = std::move(keep_candidate);
    });
    g_gs_device.reset(MakeGSDeviceMTL());
    if (!g_gs_device || !g_gs_device->Create(GSVSyncMode::Disabled, false)) throw std::runtime_error("colclip Metal device failed");
    const auto reference = render(*g_gs_device, true);
    for (unsigned i = 0; i < candidate.size(); i++)
        compare(("colclip_wgpu_vs_Metal_" + std::to_string(i)).c_str(), candidate[i], reference[i]);
}
