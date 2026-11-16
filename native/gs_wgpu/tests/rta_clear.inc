// SPDX-License-Identifier: GPL-3.0-or-later
// Own GS commands/colors; actual TryTargetClear, TFX, VRAM and Freeze/Defrost.
Packet rta_clear_packet(unsigned alpha, unsigned height = 64) {
    return ad({{GIF_A_D_REG_PRMODECONT, 1}, {GIF_A_D_REG_FRAME_1, 1ULL << 16},
        {GIF_A_D_REG_ZBUF_1, 1ULL << 32}, {GIF_A_D_REG_XYOFFSET_1, 0},
        {GIF_A_D_REG_SCISSOR_1, (63ULL << 16) | (u64(height - 1) << 48)},
        {GIF_A_D_REG_TEST_1, 0x30000}, {GIF_A_D_REG_COLCLAMP, 1}, {GIF_A_D_REG_PRIM, 6},
        {GIF_A_D_REG_RGBAQ, 0x00120d07ULL | (u64(alpha) << 24) | (0x3f800000ULL << 32)},
        {GIF_A_D_REG_XYZ2, 0}, {GIF_A_D_REG_XYZ2, (64ULL * 16) | ((u64(height) * 16) << 16)}});
}
std::vector<u32> rta_physical_pixels(unsigned scale) {
    auto* target = g_texture_cache->FindOverlappingTarget(0, 1, 0, GSVector4i(0, 0, 64, 64));
    if (!target) throw std::runtime_error("Own RTA target unavailable");
    auto* texture = target->m_texture;
    auto download = g_gs_device->CreateDownloadTexture(texture->GetWidth(), texture->GetHeight(), texture->GetFormat());
    const GSVector4i rect(0, 0, 64 * scale, 64 * scale);
    download->CopyFromTexture(rect, texture, rect, 0, true); download->Flush();
    std::vector<u32> result(64 * 64 * scale * scale);
    if (!download->ReadTexels(rect, result.data(), 64 * scale * 4)) throw std::runtime_error("Own RTA download failed");
    return result;
}
std::vector<u32> rta_native_pixels() {
    std::vector<u32> result(64 * 64);
    for (unsigned y = 0; y < 64; ++y) for (unsigned x = 0; x < 64; ++x)
        result[y * 64 + x] = g_gs_renderer->m_mem.ReadPixel32(x, y, 0, 1);
    return result;
}
template<class Backend> void rta_clear_domain(Backend& backend, unsigned scale, unsigned alpha) {
    const u32 color = 0x00120d07u | (alpha << 24);
    // Independent UNORM8 quantization of the existing TFX alpha A/128.
    const unsigned encoded = alpha <= 128 ? (alpha * 255 + 64) / 128 : alpha;
    const std::vector<u32> physical(64 * 64 * scale * scale, 0x00120d07u | (encoded << 24));
    backend.reset(); backend.send(3, rta_clear_packet(alpha)); const auto saved = backend.save();
    equal("RTA_clear_physical_RGBA", rta_physical_pixels(scale), physical);
    equal("RTA_clear_native_VRAM", rta_native_pixels(), std::vector<u32>(4096, color));
    backend.load(saved); equal("RTA_clear_restored_FIFO", read(backend, 3), std::vector<u32>(4096, color));
    backend.reset(); backend.send(3, draw(color)); backend.save();
    equal("RTA_clear_matches_TFX_RGBA", rta_physical_pixels(scale), physical);
    equal("RTA_TFX_native_VRAM", rta_native_pixels(), std::vector<u32>(4096, color));
}
Packet rta_gradient(unsigned variant) {
    const auto rgba = [variant](u32 rgb) { return u64(rgb ^ (variant * 0x00030705u)) | (u64(17 + variant * 11) << 24) | (0x3f800000ULL << 32); };
    return ad({{GIF_A_D_REG_PRIM, 3 | (1 << 3)},
        {GIF_A_D_REG_RGBAQ, rgba(0x00005bff)}, {GIF_A_D_REG_XYZ2, 1 | (3ULL << 16)},
        {GIF_A_D_REG_RGBAQ, rgba(0x00df2407)}, {GIF_A_D_REG_XYZ2, 1021 | (11ULL << 16)},
        {GIF_A_D_REG_RGBAQ, rgba(0x0012eb80)}, {GIF_A_D_REG_XYZ2, 35 | (1005ULL << 16)}});
}
Packet rta_feedback(unsigned variant) {
    GIFRegTEX0 tex{}; tex.TBW = 1; tex.TW = 6; tex.TH = 6; tex.TCC = 1; tex.TFX = 1;
    GIFRegTEX1 filter{}; filter.LCM = 1; filter.MMAG = 1; filter.MMIN = 1;
    GIFRegCLAMP clamp{}; clamp.WMS = 1; clamp.WMT = 1;
    const float dx = float((variant * 13) % 31 + 1) / 32, dy = float((variant * 7) % 31 + 1) / 32;
    const auto st = [](float x, float y) { return u64(std::bit_cast<u32>(x)) | (u64(std::bit_cast<u32>(y)) << 32); };
    return ad({{GIF_A_D_REG_TEX0_1, tex.U64}, {GIF_A_D_REG_TEX1_1, filter.U64}, {GIF_A_D_REG_CLAMP_1, clamp.U64},
        {GIF_A_D_REG_TEXFLUSH, 0}, {GIF_A_D_REG_PRIM, 6 | (1 << 4)},
        {GIF_A_D_REG_RGBAQ, 0x80808080ULL | (0x3f800000ULL << 32)},
        {GIF_A_D_REG_ST, st(dx / 64, dy / 64)}, {GIF_A_D_REG_XYZ2, 0},
        {GIF_A_D_REG_ST, st((64 + dx) / 64, (64 + dy) / 64)}, {GIF_A_D_REG_XYZ2, (64ULL * 16) | ((64ULL * 16) << 16)}});
}
template<class Backend> void rta_clear_history(Backend& backend, unsigned height, unsigned variant) {
    backend.reset();
    g_texture_cache->GetTargetSize(0, 1, 0, 64, height, true);
    backend.send(3, rta_clear_packet(255, height)); backend.send(3, rta_clear_packet(17 + variant * 11));
    backend.send(3, rta_gradient(variant)); const auto saved = backend.save();
    const auto continuation = [&] {
        backend.send(3, rta_feedback(variant));
        backend.send(3, ad({{GIF_A_D_REG_ALPHA_1, 0x54}, {GIF_A_D_REG_PRIM, 6 | (1 << 6)},
            {GIF_A_D_REG_RGBAQ, u64(0x00215ad6u ^ (variant * 0x00030705u)) | (u64(17 + variant * 11) << 24) | (0x3f800000ULL << 32)},
            {GIF_A_D_REG_XYZ2, 0}, {GIF_A_D_REG_XYZ2, (64ULL * 16) | ((64ULL * 16) << 16)}}));
        return read(backend, 3);
    };
    const auto warm = continuation(); backend.load(saved); const auto cold = continuation();
    require(std::set<u32>(warm.begin(), warm.end()).size() >= 64, "RTA_history_contains_varied_own_pixels");
    equal("RTA_clear_history_restore_RGBA", cold, warm);
}
template<class Backend> void rta_clear_checks(Backend& backend, unsigned scale, const char* name, bool strict_upscaled_history) {
    for (unsigned alpha = 0; alpha < 256; ++alpha) rta_clear_domain(backend, scale, alpha);
    // Freeze stores native VRAM, not the supersampled target history. C43's
    // history equality contract is 1x; the clear/TFX domain above covers all scales.
    const unsigned history_cases = scale == 1 || strict_upscaled_history ? 32u : 0u;
    if (history_cases) for (unsigned height : {65u, 67u, 79u, 95u}) for (unsigned variant = 0; variant < 8; ++variant)
        rta_clear_history(backend, height, variant);
    std::printf("RTA_CLEAR backend=%s scale=%u alpha_values=256 history_cases=%u\n", name, scale, history_cases);
}
