// SPDX-License-Identifier: GPL-3.0-or-later
// Own integer-Z planes. The independent pixel oracle uses exact rational
// pixel-center coordinates, including the GS shader's existing 0.05 offset.
void depth_gradient_checks(GSDeviceWGPU& device, WGPUAdapter adapter)
{
    const auto render = [&](GSDevice& backend) {
        std::vector<std::vector<u32>> outputs;
        for (unsigned scale : {1u, 2u, 4u}) {
            const unsigned side = 16 * scale;
            std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(side, side, GSTexture::Format::Color));
            std::unique_ptr<GSTexture> depth(backend.CreateDepthStencil(side, side));
            std::unique_ptr<GSTexture> copied(backend.CreateTexture(side, side, 1, GSTexture::Format::DepthColor));
            auto vertices = triangle(0x801020e0); const u16 indices[] = {0, 1, 2};
            auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
            config.ds = depth.get(); config.depth.zwe = 1;
            for (const u32 z : {1u, 2u, 3u, 17u, 127u, 0x1234u, 0xffffu, 0x123456u, 0x80000000u}) {
                for (auto& vertex : vertices) vertex.XYZ.Z = z;
                config.ps.zfloor = 0; backend.RenderHW(config);
                backend.CopyRect(depth.get(), copied.get(), depth->GetRect(), 0, 0);
                outputs.push_back(read(backend, copied.get()));
                const float expected = float(z) * 0x1p-32f; u32 bits; std::memcpy(&bits, &expected, 4);
                compare("flat_small_depth_integer_oracle", outputs.back(), std::vector<u32>(side * side, bits));
            }
            vertices[0].XYZ.Z = 17; vertices[1].XYZ.Z = 145; vertices[2].XYZ.Z = 81;
            config.ps.zfloor = 1; backend.RenderHW(config);
            backend.CopyRect(depth.get(), copied.get(), depth->GetRect(), 0, 0);
            std::vector<u32> expected_z(side * side);
            for (unsigned y = 0; y < side; ++y) for (unsigned x = 0; x < side; ++x) {
                const u32 z = (17 * 10240 * scale + 128 * (160 * (2*x+1) + scale) + 64 * (160 * (2*y+1) + scale)) / (10240 * scale);
                const float value = float(z) * 0x1p-32f; std::memcpy(&expected_z[y * side + x], &value, 4);
            }
            outputs.push_back(read(backend, copied.get()));
            compare("sloped_depth_integer_oracle", outputs.back(), expected_z);
            // The same GS integer-Z plane must pass GEQUAL and fail GREATER,
            // even when a flat/unfloored path precedes shader depth writes.
            for (auto& vertex : vertices) { vertex.RGBAQ.R = 0x30; vertex.RGBAQ.G = 0x50; vertex.RGBAQ.B = 0x70; }
            config.depth.zwe = 0; config.depth.ztst = 2; config.ps.zfloor = 0;
            backend.RenderHW(config); outputs.push_back(read(backend, target.get()));
            compare("equal_sloped_depth_passes_GEQUAL", outputs.back(), std::vector<u32>(side * side, 0x80705030));
            for (auto& vertex : vertices) vertex.RGBAQ.R = 0xf0;
            config.depth.ztst = 3; config.ps.zfloor = 1;
            backend.RenderHW(config); outputs.push_back(read(backend, target.get()));
            compare("equal_sloped_depth_fails_GREATER", outputs.back(), std::vector<u32>(side * side, 0x80705030));
        }
        // Authored non-power-of-two viewports and integer-Z planes. These
        // compare complete depth words against the unchanged Metal backend;
        // no physical PS2 observation or closed-form interpolation is claimed.
        for (unsigned scale : {1u, 2u, 4u}) for (const auto dimensions : {std::pair{31u, 27u}, std::pair{37u, 23u}, std::pair{43u, 35u}}) {
            const auto [width, height] = dimensions;
            std::unique_ptr<GSTexture> target(backend.CreateRenderTarget(width * scale, height * scale, GSTexture::Format::Color));
            std::unique_ptr<GSTexture> depth(backend.CreateDepthStencil(width * scale, height * scale));
            std::unique_ptr<GSTexture> copy(backend.CreateTexture(width * scale, height * scale, 1, GSTexture::Format::DepthColor));
            auto vertices = triangle(0x80406080); const u16 indices[] = {0, 1, 2};
            vertices[1].XYZ.X = width * 32; vertices[2].XYZ.Y = height * 32;
            auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
            config.cb_vs.vertex_scale = GSVector2(2.0f / (width * 16), 2.0f / (height * 16));
            config.ds = depth.get(); config.depth.zwe = 1; config.ps.zfloor = 1;
            u32 seed = 0x47535747;
            for (unsigned plane = 0; plane < 8; ++plane) {
                for (auto& vertex : vertices) { seed = seed * 1664525u + 1013904223u; vertex.XYZ.Z = (seed & 0xffffffu) | 1u; }
                backend.RenderHW(config);
                backend.CopyRect(depth.get(), copy.get(), depth->GetRect(), 0, 0);
                outputs.push_back(read(backend, copy.get()));
            }
        }
        return outputs;
    };
    auto info = WGPU_ADAPTER_INFO_INIT;
    require(wgpuAdapterGetInfo(adapter, &info) == WGPUStatus_Success, "query adapter identity");
    std::printf("DEPTH_ADAPTER backend=%u vendor=%x workaround=%u\n", unsigned(info.backendType), info.vendorID, device.context.needs_shader_depth_workaround() ? 1u : 0u);
    wgpuAdapterInfoFreeMembers(info);
    const auto candidate = render(device);
    auto keep = std::move(g_gs_device);
    const ScopedGuard restore([&] { if (g_gs_device) { g_gs_device->Destroy(); g_gs_device.reset(); } g_gs_device = std::move(keep); });
    g_gs_device.reset(MakeGSDeviceMTL());
    require(g_gs_device && g_gs_device->Create(GSVSyncMode::Disabled, false), "create original Metal depth oracle");
    const auto reference = render(*g_gs_device);
    require(candidate.size() == reference.size(), "same depth-plane case count");
    for (unsigned i = 0; i < candidate.size(); ++i)
        compare("depth_planes_wgpu_vs_Metal", candidate[i], reference[i]);
}
