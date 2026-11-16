// SPDX-License-Identifier: GPL-3.0-or-later
// Own short-line grid, coordinate magnitudes and depth planes; no game payloads.
void aa1_coordinate_checks(GSDeviceWGPU& device)
{
    struct Result { std::string name; std::vector<u32> pixels; bool raw = false; unsigned visible = 0; };
    auto render = [&](GSDevice& backend) {
        std::vector<Result> outputs;
        constexpr unsigned width = 512, height = 418, scale = 2, origin = 32768, side = 48;
        constexpr u32 clear = 0x80100804;
        std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(width * scale, height * scale, GSTexture::Format::Color));
        std::unique_ptr<GSTexture> depth(backend.CreateDepthStencil(width * scale, height * scale));
        std::unique_ptr<GSTexture> depth_copy(backend.CreateTexture(side, side, 1, GSTexture::Format::DepthColor));
        const GSVector4i rectangle(0, 0, side, side);
        const auto read_area = [&](GSTexture* texture) {
            auto download = backend.CreateDownloadTexture(side, side, texture->GetFormat());
            download->CopyFromTexture(rectangle, texture, rectangle, 0, true); download->Flush();
            std::vector<u32> pixels(side * side);
            require(download->ReadTexels(rectangle, pixels.data(), side * 4), "read own line ROI");
            return pixels;
        };
        const auto constants = [&](GSHWDrawConfig& config) {
            const GSVector2 scaling(2.0f / (width * 16), 2.0f / (height * 16));
            config.cb_vs.vertex_scale = scaling;
            config.cb_vs.vertex_offset = GSVector2(1.0f + origin * scaling.x, 1.0f + origin * scaling.y);
            config.cb_vs.point_size = GSVector2(2.0f / width, 2.0f / height);
            config.cb_vs.line_aa1_width = 1.0f;
        };
        std::vector<std::pair<int, int>> directions;
        for (int x = -3; x <= 3; ++x) for (int y = -3; y <= 3; ++y)
            if (x || y) directions.emplace_back(x, y);
        for (auto pair : {std::pair{16, 0}, {0, 16}, {16, 16}, {-16, 0}, {0, -16}, {-16, -16}})
            directions.push_back(pair);
        unsigned always_visible = 0, gequal_visible = 0, gequal_empty = 0, eligible_visible = 0;
        for (unsigned kind = 0; kind < 4; ++kind) {
            const u32 middle = kind & 1 ? 0x00801234 : 1024;
            const bool plane = kind & 2;
            backend.ClearDepth(depth.get(), float(middle) * 0x1p-32f);
            if (plane) {
                auto vertices = triangle(0x80808080); const u16 indices[] = {0, 1, 2};
                for (auto& v : vertices) { v.XYZ.X = origin; v.XYZ.Y = origin; }
                vertices[1].XYZ.X += 64 * 16; vertices[2].XYZ.Y += 64 * 16;
                vertices[0].XYZ.Z = middle - 40; vertices[1].XYZ.Z = middle + 88; vertices[2].XYZ.Z = middle + 152;
                auto config = configuration(target.get(), vertices.data(), indices, 3, 3); constants(config);
                config.rt = nullptr; config.ds = depth.get(); config.depth.zwe = 1; config.ps.zfloor = 1;
                config.ps.no_color = 1; config.colormask.key = 0;
                backend.RenderHW(config);
            }
            backend.CopyRect(depth.get(), depth_copy.get(), rectangle, 0, 0);
            auto seed = read(backend, depth_copy.get());
            if (!plane) {
                const float expected = float(middle) * 0x1p-32f; u32 bits; std::memcpy(&bits, &expected, 4);
                require(seed == std::vector<u32>(side * side, bits), "own flat seed depth bits");
            }
            outputs.push_back({"seed_before_" + std::to_string(kind), seed, true, 0});
            for (auto [dx, dy] : directions) for (unsigned phase : {0u, 5u, 10u, 15u})
                for (unsigned coverage : {0u, 1u}) for (unsigned gradient : {0u, 1u}) for (unsigned ztest : {1u, 2u}) {
                backend.ClearRenderTarget(target.get(), clear);
                std::array<GSVertex, 2> vertices{};
                for (unsigned i = 0; i < 2; ++i) {
                    auto& v = vertices[i]; v.RGBAQ.Q = 1.0f;
                    const int x = int(phase) + (i ? dx : 0), y = int(phase * 3 % 16) + (i ? dy : 0);
                    v.XYZ.X = u16(int(origin + 8 * 16) + x); v.XYZ.Y = u16(int(origin + 8 * 16) + y);
                    v.XYZ.Z = u32(int(middle) + (plane ? (2 * x + 3 * y) / 16 : (i ? 1 : -1)));
                    v.RGBAQ.R = i && gradient ? 223 : 224; v.RGBAQ.G = i && gradient ? 66 : 64;
                    v.RGBAQ.B = i && gradient ? 159 : 160; v.RGBAQ.A = 128;
                }
                const u16 indices[] = {0, 1, 6, 1, 6, 7};
                auto config = configuration(target.get(), vertices.data(), indices, 2, 6); constants(config);
                config.indices_per_prim = 6; config.vs.expand = GSHWDrawConfig::VSExpand::LineAA1;
                config.ds = depth.get(); config.depth.ztst = ztest;
                config.ps.aa1 = coverage ? GSShader::PS_AA1::LINE : GSShader::PS_AA1::NONE;
                config.ps.blend_a = 0; config.ps.blend_b = 2; config.ps.blend_c = 0; config.ps.blend_d = 2;
                config.cb_ps.LineCovScale = 1.0f;
                config.blend = GSHWDrawConfig::BlendState(true, GSDevice::CONST_ONE, GSDevice::CONST_ONE,
                    GSDevice::OP_ADD, GSDevice::CONST_ONE, GSDevice::CONST_ZERO, false, 0);
                backend.RenderHW(config); auto pixels = read_area(target.get());
                const unsigned visible = unsigned(std::count_if(pixels.begin(), pixels.end(), [](u32 c) { return (c & 0xffffff) != (clear & 0xffffff); }));
                if (ztest == 1) always_visible += visible != 0;
                else { gequal_visible += visible != 0; gequal_empty += visible == 0; }
                if (ztest == 1 && !coverage && dx * dx + dy * dy >= 256) {
                    require(visible != 0, "eligible full-coverage line is visible inside ROI"); ++eligible_visible;
                }
                const std::string name = "line_k" + std::to_string(kind) + "_dx" + std::to_string(dx) +
                    "_dy" + std::to_string(dy) + "_p" + std::to_string(phase) + "_cov" + std::to_string(coverage) +
                    "_gradient" + std::to_string(gradient) + "_test" + std::to_string(ztest);
                outputs.push_back({name, std::move(pixels), false, visible});
            }
            backend.CopyRect(depth.get(), depth_copy.get(), rectangle, 0, 0); auto after = read(backend, depth_copy.get());
            require(after == seed, "line passes do not write depth");
            outputs.push_back({"seed_after_" + std::to_string(kind), std::move(after), true, 0});
        }
        require(always_visible && gequal_visible && gequal_empty && eligible_visible, "visible and rejected own line cases exercised");
        std::printf("LINE_VISIBILITY always=%u gequal_visible=%u gequal_empty=%u eligible=%u\n", always_visible, gequal_visible, gequal_empty, eligible_visible);
        return outputs;
    };
    const auto candidate = render(device); auto keep = std::move(g_gs_device);
    const ScopedGuard restore([&] { if (g_gs_device) { g_gs_device->Destroy(); g_gs_device.reset(); } g_gs_device = std::move(keep); });
    g_gs_device.reset(MakeGSDeviceMTL());
    require(g_gs_device && g_gs_device->Create(GSVSyncMode::Disabled, false), "create original Metal line oracle");
    const auto reference = render(*g_gs_device); require(candidate.size() == reference.size(), "line case counts agree");
    for (unsigned i = 0; i < candidate.size(); ++i) {
        const auto& a = candidate[i]; const auto& b = reference[i];
        require(a.name == b.name && a.pixels.size() == b.pixels.size(), "line case identity");
        unsigned count = 0, maximum = 0, alpha = 0, gt5 = 0;
        for (unsigned pixel = 0; pixel < a.pixels.size(); ++pixel) {
            count += a.pixels[pixel] != b.pixels[pixel]; unsigned delta = 0;
            for (unsigned channel = 0; channel < 3; ++channel) {
                const int first = (a.pixels[pixel] >> (channel * 8)) & 255, second = (b.pixels[pixel] >> (channel * 8)) & 255;
                delta = std::max(delta, unsigned(std::abs(first - second)));
            }
            alpha = std::max(alpha, unsigned(std::abs(int(a.pixels[pixel] >> 24) - int(b.pixels[pixel] >> 24))));
            gt5 += delta > 5; maximum = std::max(maximum, delta);
        }
        checks += a.pixels.size(); failures += count;
        std::printf("CASE %s pixels=%zu mismatches=%u maxRGB=%u maxA=%u gt5=%u rawDepth=%u visibleA=%u visibleB=%u\n",
            a.name.c_str(), a.pixels.size(), count, maximum, alpha, gt5, a.raw ? 1u : 0u, a.visible, b.visible);
    }
}
