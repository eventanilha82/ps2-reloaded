// SPDX-License-Identifier: GPL-3.0-or-later
// The first indexed conversion must see the initialized expansion indices.
void metal_startup_copy() {
    struct Restore {
        Pcsx2Config::GSOptions old = GSConfig;
        ~Restore() {
            if (g_gs_device) { g_gs_device->Destroy(); g_gs_device.reset(); }
            GSConfig = old;
        }
    } restore;
    GSConfig.Renderer = GSRendererType::Metal;
    GSConfig.UpscaleMultiplier = 1.f;
    g_gs_device.reset(MakeGSDeviceMTL());
    if (!g_gs_device->Create(GSVSyncMode::Disabled, false))
        throw std::runtime_error("Metal startup device creation failed");
    auto& device = *g_gs_device;
    std::vector<u32> expected(4096), actual(4096);
    for (unsigned i = 0; i < expected.size(); ++i)
        expected[i] = 0xa5000011u | (((i * 29 + 7) & 255u) << 8) | (((i * 13 + 19) & 255u) << 16);
    const GSVector4i rect(0, 0, 64, 64);
    std::unique_ptr<GSTexture> source(device.CreateTexture(64, 64, 1, GSTexture::Format::Color));
    std::unique_ptr<GSTexture> target(device.CreateRenderTarget(64, 64, GSTexture::Format::Color));
    if (!source || !target || !source->Update(rect, expected.data(), 64 * 4))
        throw std::runtime_error("Metal startup fixture upload failed");
    GSDevice::MultiStretchRect copy{};
    copy.src = source.get(); copy.src_rect = GSVector4(0.f, 0.f, 1.f, 1.f);
    copy.dst_rect = GSVector4(0.f, 0.f, 64.f, 64.f);
    copy.wmask.wrgba = 0xf; copy.filter = Nearest;
    device.DrawMultiStretchRects(&copy, 1, target.get(), ShaderConvert::COPY);
    auto download = device.CreateDownloadTexture(64, 64, GSTexture::Format::Color);
    if (!download) throw std::runtime_error("Metal startup fixture download allocation failed");
    download->CopyFromTexture(rect, target.get(), rect, 0, true); download->Flush();
    if (!download->ReadTexels(rect, actual.data(), 64 * 4))
        throw std::runtime_error("Metal startup fixture download failed");
    equal("metal_first_indexed_copy_preserves_own_RGBA", actual, expected);
}
