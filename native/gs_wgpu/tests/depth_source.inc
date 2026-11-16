// SPDX-License-Identifier: GPL-3.0-or-later
// Own synthetic depth/color sources; no guest CPU or game data.
void depth_source_checks(GSDeviceWGPU& device)
{
    const u32 depths[] = {0, 1, 0x1234, 0xabcd, 0x00800000, 0x12345600, 0x80000000, 0xffffff00};
    const u32 colors[] = {0, 0x7f050702, 0x80040807, 0x80302010, 0xa0707050, 0xff341278, 0x007f4020, 0x80000000};
    const auto decoded = [](u32 value, unsigned format) {
        if (format != 2) return value;
        return ((value & 31) << 3) | (((value >> 5) & 31) << 11) |
            (((value >> 10) & 31) << 19) | (((value >> 15) & 1) << 31);
    };
    const auto render = [&](GSDevice& backend) {
        std::vector<std::vector<u32>> outputs;
        for (unsigned scale : {1u, 2u, 4u}) for (unsigned format : {1u, 2u, 3u}) {
            const unsigned side = 16 * scale, source_side = 4 * scale;
            std::unique_ptr<GSTexture> source(format == 3 ?
                backend.CreateTexture(source_side, source_side, 1, GSTexture::Format::Color) :
                backend.CreateDepthStencil(source_side, source_side));
            std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(side, side, GSTexture::Format::Color));
            auto vertices = triangle(0x80808080);
            const u16 indices[] = {0, 1, 2};
            auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
            config.tex = source.get(); config.vs.tme = 1; config.vs.fst = 1;
            config.ps.fst = 1; config.ps.depth_fmt = format; config.ps.tfx = 1; config.ps.tcc = 1;
            config.cb_vs.texture_scale = GSVector2(1.0f / 64);
            config.cb_ps.WH = GSVector4(4.0f);
            config.cb_ps.ScaleFactor.x = float(scale) / 16;
            for (unsigned sample = 0; sample < std::size(depths); sample++) {
                const u32 z = depths[sample];
                if (format == 3) {
                    const std::vector<u32> data(source_side * source_side, colors[sample]);
                    require(source->Update(source->GetRect(), data.data(), source_side * 4), "upload depth-format color source");
                } else backend.ClearDepth(source.get(), float(z) * 0x1p-32f);
                backend.RenderHW(config);
                const u32 expected = decoded(format == 3 ? colors[sample] : z, format);
                outputs.push_back(read(backend, target.get()));
                const std::string name = "depth_source_" + std::to_string(scale) + "x_fmt" + std::to_string(format) +
                    "_sample" + std::to_string(sample);
                compare(name.c_str(), outputs.back(), std::vector<u32>(side * side, expected));
            }
        }
        struct Sample { unsigned u, v, fst, q, alpha_format, aem, coordinates; bool linear; };
        const Sample samples[] = {
            {1, 1, 1, 1, 0, 0, 0, false}, {6, 1, 0, 2, 1, 0, 0, true},
            {1, 6, 1, 1, 1, 1, 0, false}, {6, 6, 0, 1, 2, 1, 0, true},
            {12, 12, 1, 1, 2, 0, 2, true}, {9, 14, 0, 2, 0, 0, 3, false},
            {3, 3, 0, 2, 1, 1, 4, true}, {12, 14, 1, 1, 2, 1, 5, true}};
        for (unsigned scale : {1u, 2u, 4u}) for (unsigned format : {1u, 2u, 3u}) for (unsigned group : {0u, 4u}) {
            const unsigned side = 16 * scale, source_side = 8 * scale;
            std::unique_ptr<GSTexture> source(format == 3 ?
                backend.CreateTexture(source_side, source_side, 1, GSTexture::Format::Color) :
                backend.CreateDepthStencil(source_side, source_side));
            std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(side, side, GSTexture::Format::Color));
            const u16 indices[] = {0, 1, 2};
            if (format == 3) {
                std::vector<u32> data(source_side * source_side);
                for (unsigned y = 0; y < source_side; y++) for (unsigned x = 0; x < source_side; x++)
                    data[y * source_side + x] = colors[group + (y / (4 * scale)) * 2 + x / (4 * scale)];
                require(source->Update(source->GetRect(), data.data(), source_side * 4), "upload spatial depth-format color source");
            } else {
                for (unsigned quadrant = 0; quadrant < 4; quadrant++) {
                    auto vertices = triangle(0);
                    for (auto& vertex : vertices) vertex.XYZ.Z = depths[group + quadrant];
                    auto fill = configuration(target.get(), vertices.data(), indices, 3, 3);
                    fill.rt = nullptr; fill.ds = source.get(); fill.ps.no_color = 1; fill.depth.zwe = 1;
                    const unsigned x = (quadrant % 2) * 4 * scale, y = (quadrant / 2) * 4 * scale;
                    fill.scissor = fill.drawarea = GSVector4i(x, y, x + 4 * scale, y + 4 * scale);
                    backend.RenderHW(fill);
                }
            }
            for (const auto& sample : samples) {
                auto vertices = triangle(0x80808080);
                for (auto& vertex : vertices) {
                    vertex.UV = sample.u * 16 | ((sample.v * 16) << 16);
                    vertex.RGBAQ.Q = float(sample.q);
                    vertex.ST.S = float(sample.u * sample.q) / 8;
                    vertex.ST.T = float(sample.v * sample.q) / 8;
                }
                auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
                config.tex = source.get(); config.vs.tme = 1; config.vs.fst = sample.fst;
                config.ps.fst = sample.fst; config.ps.depth_fmt = format; config.ps.tfx = 1; config.ps.tcc = 1;
                config.ps.aem_fmt = sample.alpha_format; config.ps.aem = sample.aem; config.sampler.biln = sample.linear;
                config.cb_vs.texture_scale = GSVector2(1.0f / 128); config.cb_ps.WH = GSVector4(8.0f);
                config.cb_ps.ScaleFactor.x = float(scale) / 16;
                config.cb_ps.TA_MaxDepth_Af = GSVector4(37.0f / 255, 219.0f / 255, 0.0f, 0.0f);
                unsigned u = sample.u, v = sample.v;
                if (sample.coordinates == 2) {
                    config.ps.wms = config.ps.wmt = 2;
                    config.cb_ps.MinMax = GSVector4::cast(GSVector4i(0, 0, 7, 7)); u = v = 7;
                } else if (sample.coordinates == 3) {
                    config.ps.wms = config.ps.wmt = 3;
                    config.cb_ps.MinMax = GSVector4::cast(GSVector4i(7, 7, 0, 0)); u &= 7; v &= 7;
                } else if (sample.coordinates == 4) {
                    config.ps.region_rect = 1;
                    config.cb_ps.STRange = GSVector4(float(2 * scale), float(2 * scale), float(7 * scale), float(7 * scale));
                    u += 2; v += 2;
                } else if (sample.coordinates == 5) {
                    config.ps.wms = 2; config.ps.wmt = 3;
                    config.cb_ps.MinMax = GSVector4::cast(GSVector4i(0, 7, 7, 0)); u = 7; v &= 7;
                }
                backend.RenderHW(config);
                const unsigned slot = group + (v / 4) * 2 + u / 4;
                u32 expected = decoded(format == 3 ? colors[slot] : depths[slot], format);
                if (sample.alpha_format) {
                    const unsigned alpha = sample.alpha_format == 2 && (expected >> 24) >= 128 ? 219 :
                        sample.aem && !(expected & 0xffffff) ? 0 : 37;
                    expected = (expected & 0xffffff) | (alpha << 24);
                }
                outputs.push_back(read(backend, target.get()));
                compare("spatial_depth_source_oracle", outputs.back(), std::vector<u32>(side * side, expected));
            }
        }
        // Same shader selectors, alternating the source resource class. This
        // must remain valid even when a pipeline already exists in the cache.
        for (unsigned step = 0; step < 5; step++) {
            const bool scalar = step == 1 || step == 3;
            const float value = step == 1 ? 0.0f : 1.0f;
            const u32 color = step == 2 ? 0xffa06020 : 0x80010203;
            std::unique_ptr<GSTexture> source(backend.CreateTexture(4, 4, 1,
                scalar ? GSTexture::Format::DepthColor : GSTexture::Format::Color));
            std::array<u32, 16> data;
            u32 bits; std::memcpy(&bits, &value, 4); data.fill(scalar ? bits : color);
            require(source->Update(source->GetRect(), data.data(), 16), "upload alternating source class");
            std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(16, 16, GSTexture::Format::Color));
            auto vertices = triangle(0x80808080); const u16 indices[] = {0, 1, 2};
            for (auto& vertex : vertices) vertex.ST.S = vertex.ST.T = 0.5f;
            auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
            config.tex = source.get(); config.vs.tme = 1; config.ps.tfx = 1; config.ps.tcc = 1;
            config.cb_vs.texture_scale = GSVector2(1.0f / 64); config.cb_ps.WH = GSVector4(4.0f);
            backend.RenderHW(config);
            outputs.push_back(read(backend, target.get()));
            compare("source_class_cache_round_trip", outputs.back(), std::vector<u32>(256,
                scalar ? (step == 1 ? 0xff000000 : 0xff0000ff) : color));
        }
        return outputs;
    };
    const auto candidate = render(device);
    {
        std::unique_ptr<GSTexture> source(device.CreateTexture(4, 4, 1, GSTexture::Format::DepthColor));
        std::unique_ptr<GSTexture> target(device.CreateRenderTarget(16, 16, GSTexture::Format::Color));
        device.ClearRenderTarget(target.get(), 0x80402010);
        auto vertices = triangle(0x80808080); const u16 indices[] = {0, 1, 2};
        auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
        config.tex = source.get(); config.vs.tme = 1; config.ps.tfx = 1; config.sampler.biln = 1;
        const auto before = device.draw_calls;
        bool rejected = false;
        try { device.RenderHW(config); }
        catch (const std::runtime_error& error) { rejected = std::string(error.what()) == "GSDeviceWGPU unimplemented: filtered float32 source"; }
        require(rejected && device.draw_calls == before, "ordinary filtered float32 source refused before drawing");
        compare("filtered_float32_refusal_preserves_target", read(device, target.get()), std::vector<u32>(256, 0x80402010));
    }
    auto keep_candidate = std::move(g_gs_device);
    const ScopedGuard restore([&] {
        if (g_gs_device) { g_gs_device->Destroy(); g_gs_device.reset(); }
        g_gs_device = std::move(keep_candidate);
    });
    g_gs_device.reset(MakeGSDeviceMTL());
    if (!g_gs_device || !g_gs_device->Create(GSVSyncMode::Disabled, false))
        throw std::runtime_error("depth-source upstream Metal device failed");
    const auto reference = render(*g_gs_device);
    for (unsigned i = 0; i < candidate.size(); i++)
        compare(("depth_source_wgpu_vs_Metal_" + std::to_string(i)).c_str(), candidate[i], reference[i]);
}
