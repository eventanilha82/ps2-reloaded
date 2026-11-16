// SPDX-License-Identifier: GPL-3.0-or-later
// Own packed integers and exact f32 Z. No commercial geometry or texture data.
void depth_conversion_checks(GSDeviceWGPU& device)
{
    const auto render = [&](GSDevice& backend) {
        std::vector<std::vector<u32>> outputs;
        const u32 values[] = {0, 1, 0x1234, 0x00812345, 0x00abcdef, 0x12345600, 0x80000000, 0xffffff00};
        const u32 spatial_values[] = {0x00010203, 0x00812345, 0x12345600, 0x80000000};
        const auto convert = [](ShaderConvert shader, u32 value) {
            if (shader == ShaderConvert::RGBA8_TO_DEPTH24 || shader == ShaderConvert::DEPTH32_TO_DEPTH24) value &= 0xffffff;
            else if (shader == ShaderConvert::RGBA8_TO_DEPTH16) value &= 0xffff;
            else if (shader == ShaderConvert::RGB5A1_TO_DEPTH16)
                value = ((value & 0xf8) >> 3) | (((value >> 8) & 0xf8) << 2) |
                    (((value >> 16) & 0xf8) << 7) | (((value >> 24) & 0x80) << 8);
            return float(value) * 0x1p-32f;
        };
        for (unsigned scale : {1u, 2u, 4u}) for (auto shader : {
            ShaderConvert::RGBA8_TO_DEPTH32, ShaderConvert::RGBA8_TO_DEPTH24,
            ShaderConvert::RGBA8_TO_DEPTH16, ShaderConvert::RGB5A1_TO_DEPTH16,
            ShaderConvert::DEPTH_COPY, ShaderConvert::DEPTH32_TO_DEPTH24}) {
            const ShaderConvertSelector selector(shader, 0xf, true);
            const unsigned side = 16 * scale, source_side = 4 * scale;
            std::unique_ptr<GSTexture> source(backend.CreateTexture(source_side, source_side, 1,
                selector.Float32Input() ? GSTexture::Format::DepthColor : GSTexture::Format::Color));
            std::unique_ptr<GSTexture> depth(backend.CreateDepthStencil(side, side));
            std::unique_ptr<GSTexture> copied(backend.CreateRenderTarget(side, side, GSTexture::Format::DepthColor));
            std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(side, side, GSTexture::Format::Color));
            for (unsigned sample = 0; sample <= std::size(values); sample++) {
                const bool spatial = sample == std::size(values);
                std::vector<u32> data(source_side * source_side);
                for (unsigned y = 0; y < source_side; y++) for (unsigned x = 0; x < source_side; x++) {
                    const u32 value = spatial ? spatial_values[(y >= source_side / 2) * 2 + (x >= source_side / 2)] : values[sample];
                    const float z = float(value) * 0x1p-32f;
                    u32 bits; std::memcpy(&bits, &z, 4);
                    data[y * source_side + x] = selector.Float32Input() ? bits : value;
                }
                require(source->Update(source->GetRect(), data.data(), source_side * 4), "upload own depth-conversion source");
                backend.ClearDepth(depth.get(), 0.375f);
                const GSVector4i rectangle = spatial ? GSVector4i(2 * scale, 4 * scale, 14 * scale, 12 * scale) :
                    GSVector4i(2 * scale, 3 * scale, 13 * scale, 12 * scale);
                backend.StretchRect(source.get(), GSVector4(0, 0, 1, 1), depth.get(), GSVector4(rectangle), selector, Filter::Nearest);
                backend.CopyRect(depth.get(), copied.get(), depth->GetRect(), 0, 0);
                outputs.push_back(read(backend, copied.get()));
                std::vector<u32> expected(side * side, 0x3ec00000); // Unwritten clear = 0.375.
                std::vector<u32> visible(side * side, 0x80402010);
                for (int y = rectangle.y; y < rectangle.w; y++) for (int x = rectangle.x; x < rectangle.z; x++) {
                    const unsigned quadrant = (y >= rectangle.y + rectangle.height() / 2) * 2 + (x >= rectangle.x + rectangle.width() / 2);
                    const float z = convert(shader, spatial ? spatial_values[quadrant] : values[sample]);
                    u32 bits; std::memcpy(&bits, &z, 4); expected[y * side + x] = bits;
                    if (0x1p-8f >= z) visible[y * side + x] = 0x80c0a060;
                }
                compare("utility_fragment_depth_integer_oracle", outputs.back(), expected);
                // A later GEQUAL draw must observe the converted Z, rather
                // than the utility quad's unrelated Z=0.5.
                backend.ClearRenderTarget(target.get(), 0x80402010);
                auto vertices = triangle(0x80c0a060); const u16 indices[] = {0, 1, 2};
                for (auto& vertex : vertices) vertex.XYZ.Z = 0x01000000;
                auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
                config.ds = depth.get(); config.depth.ztst = 2;
                backend.RenderHW(config);
                outputs.push_back(read(backend, target.get()));
                compare("utility_depth_controls_later_visibility", outputs.back(), visible);
            }
        }
        return outputs;
    };
    const auto candidate = render(device);
    auto keep_candidate = std::move(g_gs_device);
    const ScopedGuard restore([&] {
        if (g_gs_device) { g_gs_device->Destroy(); g_gs_device.reset(); }
        g_gs_device = std::move(keep_candidate);
    });
    g_gs_device.reset(MakeGSDeviceMTL());
    if (!g_gs_device || !g_gs_device->Create(GSVSyncMode::Disabled, false)) throw std::runtime_error("depth-conversion Metal device failed");
    const auto reference = render(*g_gs_device);
    for (unsigned i = 0; i < candidate.size(); i++)
        compare(("utility_fragment_depth_wgpu_vs_Metal_" + std::to_string(i)).c_str(), candidate[i], reference[i]);
}
