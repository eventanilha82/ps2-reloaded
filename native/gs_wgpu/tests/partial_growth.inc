// SPDX-License-Identifier: GPL-3.0-or-later
// Own GIF/CPU/GPU inputs. No game data or replacement rasterizer.
namespace partial_growth_fixture {
std::vector<u32> color(const gswgpu::target_state::Target& target) {
    if (target.type || target.pixels.size() != std::size_t(target.physical_width) * target.physical_height * 4)
        throw std::runtime_error("Partial-growth color plane has another layout");
    std::vector<u32> result(target.pixels.size() / 4);
    std::memcpy(result.data(), target.pixels.data(), target.pixels.size()); return result;
}
const gswgpu::target_state::Target& view(const gswgpu::target_state::State& state, unsigned bp) {
    const gswgpu::target_state::Target* found = nullptr;
    for (const auto& target : state.targets) if (!target.type && (target.tex0 & 16383) == bp) {
        if (found) throw std::runtime_error("Partial-growth owner is ambiguous"); found = &target;
    }
    if (!found) throw std::runtime_error("Partial-growth owner is absent"); return *found;
}
GSTextureCache::Target* owner(unsigned bp) {
    GSTextureCache::Target* found = nullptr;
    for (const auto* target : g_texture_cache->GetSnapshotTargets()) if (!target->m_type && target->m_TEX0.TBP0 == bp) {
        if (found) throw std::runtime_error("Partial-growth live owner is ambiguous");
        found = const_cast<GSTextureCache::Target*>(target);
    }
    if (!found) throw std::runtime_error("Partial-growth live owner is absent"); return found;
}
Packet sprite(unsigned bp, unsigned width, unsigned height, u32 rgba, u32 mask, bool depth, unsigned psm = PSMCT32) {
    return ad({{GIF_A_D_REG_PRMODECONT, 1},
        {GIF_A_D_REG_FRAME_1, (u64(bp) >> 5) | (2ULL << 16) | (u64(psm) << 24) | (u64(mask) << 32)},
        {GIF_A_D_REG_ZBUF_1, (8192ULL >> 5) | (depth ? 0 : 1ULL << 32)}, {GIF_A_D_REG_XYOFFSET_1, 0},
        {GIF_A_D_REG_SCISSOR_1, (63ULL << 16) | (u64(std::max(height, 64u) - 1) << 48)}, {GIF_A_D_REG_TEST_1, 0x30000},
        {GIF_A_D_REG_COLCLAMP, 1}, {GIF_A_D_REG_PRIM, 6}, {GIF_A_D_REG_RGBAQ, rgba | (0x3f800000ULL << 32)},
        {GIF_A_D_REG_XYZ2, 0x12345678ULL << 32},
        {GIF_A_D_REG_XYZ2, u64(width * 16) | (u64(height * 16) << 16) | (0x12345678ULL << 32)}});
}
void send(Subject& subject, const Packet& packet) { subject.send(3, packet); }
void copy_to_ct32(Subject& subject, unsigned psm) {
    send(subject, ad({{GIF_A_D_REG_PRMODECONT, 1}, {GIF_A_D_REG_FRAME_1, (4096ULL >> 5) | (1ULL << 16)},
        {GIF_A_D_REG_ZBUF_1, 1ULL << 32}, {GIF_A_D_REG_XYOFFSET_1, 0},
        {GIF_A_D_REG_SCISSOR_1, (63ULL << 16) | (127ULL << 48)}, {GIF_A_D_REG_TEST_1, 0x30000},
        {GIF_A_D_REG_COLCLAMP, 1}, {GIF_A_D_REG_TEX0_1,
            (2ULL << 14) | (u64(psm) << 20) | (6ULL << 26) | (7ULL << 30) | (1ULL << 34) | (1ULL << 35)},
        {GIF_A_D_REG_TEX1_1, 1}, {GIF_A_D_REG_CLAMP_1, 5}, {GIF_A_D_REG_TEXFLUSH, 0},
        {GIF_A_D_REG_PRIM, 6 | (1 << 4) | (1 << 8)}, {GIF_A_D_REG_RGBAQ, 0x80808080ULL | (0x3f800000ULL << 32)},
        {GIF_A_D_REG_UV, 0}, {GIF_A_D_REG_XYZ2, 0},
        {GIF_A_D_REG_UV, 1024ULL | (2048ULL << 16)}, {GIF_A_D_REG_XYZ2, 1024ULL | (2048ULL << 16)}}));
    g_gs_renderer->Flush(GSState::SAVESTATE);
}
void initialize_display(Subject& subject) {
    GSPrivRegSet registers{};
    registers.PMODE.EN1 = 1;
    registers.SMODE1.LC = 32;
    registers.SMODE1.SPML = 2;
    registers.DISP[0].DISPFB.FBW = 2;
    registers.DISP[0].DISPLAY.DW = 63;
    registers.DISP[0].DISPLAY.DH = 63;
    gswgpu::AotSession::Frame frame;
    frame.number = 1;
    frame.registers[0] = registers.PMODE.U64;
    frame.registers[1] = registers.SMODE1.U64;
    frame.registers[7] = registers.DISP[0].DISPFB.U64;
    frame.registers[8] = registers.DISP[0].DISPLAY.U64;
    subject.frame(frame);
}
void upload(Subject& subject, unsigned psm, unsigned x, unsigned y, unsigned width, unsigned height, std::span<const u8> input) {
    send(subject, ad({{GIF_A_D_REG_BITBLTBUF, (2ULL << 48) | (u64(psm) << 56)},
        {GIF_A_D_REG_TRXPOS, (u64(x) << 32) | (u64(y) << 48)},
        {GIF_A_D_REG_TRXREG, u64(width) | (u64(height) << 32)}, {GIF_A_D_REG_TRXDIR, 0}}));
    const auto count = (input.size() + 15) / 16; Packet image(count + 1);
    image[0] = {u64(count) | (1ULL << 15) | (2ULL << 58), 0};
    std::memcpy(image.data() + 1, input.data(), input.size()); send(subject, image);
}
std::vector<u32> cpu() {
    std::vector<u32> result(128 * 160);
    for (unsigned y = 0; y < 160; ++y) for (unsigned x = 0; x < 128; ++x)
        result[y * 128 + x] = g_gs_renderer->m_mem.ReadPixel32(x, y, 0, 2);
    return result;
}
u32 expand16(u16 packed) {
    return ((packed & 0x8000u) << 16) | ((packed & 0x7c00u) << 9) |
        ((packed & 0x03e0u) << 6) | ((packed & 0x001fu) << 3);
}
std::vector<u32> seed(unsigned bp, unsigned kind, unsigned scale, unsigned psm = PSMCT32) {
    auto* target = owner(bp); const unsigned side = 64 * scale;
    if (target->m_texture->GetWidth() != int(side) || target->m_texture->GetHeight() != int(side) || target->m_TEX0.PSM != psm)
        throw std::runtime_error("Partial-growth initial allocation differs");
    const bool packed16 = psm == PSMCT16 || psm == PSMCT16S;
    std::vector<u32> pixels(side * side);
    for (unsigned y = 0; y < side; ++y) for (unsigned x = 0; x < side; ++x) {
        const u32 rgba = ((192 + ((x * 3 + y * 5 + kind * 11) & 63)) << 24) |
            ((x * 17 + y * 3 + kind * 43) & 255) | (((x * 7 + y * 29 + kind * 61) & 255) << 8) |
            (((x * 31 + y * 11 + kind * 83) & 255) << 16);
        const auto alpha = ((x + y + kind) & 1) << 15;
        pixels[y * side + x] = packed16 ? expand16(u16((native_readback_fixture::packed(rgba) & 0x7fff) | alpha)) : rgba;
    }
    if (!target->m_texture->Update(target->m_texture->GetRect(), pixels.data(), side * 4))
        throw std::runtime_error("Partial-growth synthetic GPU upload failed");
    target->m_rt_alpha_scale = false; target->m_alpha_min = packed16 ? 0 : 192; target->m_alpha_max = packed16 ? 128 : 255;
    target->m_valid_rgb = target->m_valid_alpha_high = true; target->m_valid_alpha_low = !packed16;
    target->m_valid = GSVector4i(0, 0, 64, 64); target->m_dirty.clear(); target->UpdateDrawn(target->m_valid, true);
    return pixels;
}
std::vector<u32> download(GSTexture* texture) {
    auto buffer = g_gs_device->CreateDownloadTexture(texture->GetWidth(), texture->GetHeight(), texture->GetFormat());
    if (!buffer) throw std::runtime_error("Partial-growth reference download allocation failed");
    const auto rect = texture->GetRect(); buffer->CopyFromTexture(rect, texture, rect, 0, true); buffer->Flush();
    std::vector<u32> result(std::size_t(texture->GetWidth()) * texture->GetHeight());
    if (!buffer->ReadTexels(rect, result.data(), texture->GetWidth() * 4))
        throw std::runtime_error("Partial-growth reference download failed");
    return result;
}
void check(unsigned scale, unsigned format, bool complete, bool force_bilinear) {
    GSConfig.InterlaceMode = GSInterlaceMode::Off; GSConfig.UserHacks_ReadTCOnClose = false;
    GSConfig.UserHacks_BilinearHack = force_bilinear ? GSBilinearDirtyMode::ForceBilinear : GSBilinearDirtyMode::ForceNearest;
    Subject subject(nullptr, scale);
    initialize_display(subject);
    std::vector<u32> initial(128 * 160);
    for (unsigned y = 0; y < 160; ++y) for (unsigned x = 0; x < 128; ++x)
        initial[y * 128 + x] = 0xa5000000u | ((x * 17 + y * 3) & 255) |
            (((x * 7 + y * 29) & 255) << 8) | (((x * 31 + y * 11) & 255) << 16);
    upload(subject, PSMCT32, 0, 0, 128, 160, {reinterpret_cast<const u8*>(initial.data()), initial.size() * 4});
    g_texture_cache->GetTargetSize(0, 2, PSMCT32, 64, 64, true);
    send(subject, sprite(0, 64, 64, 0xc0403020u, 0, false)); g_gs_renderer->Flush(GSState::SAVESTATE);
    for (unsigned i = 0; i < 3; ++i) {
        send(subject, sprite(0, 4, 4, 0xc0403020u + i, 0, false)); g_gs_renderer->Flush(GSState::SAVESTATE);
    }
    g_texture_cache->GetTargetSize(128, 2, PSMCT32, 64, 64, true);
    send(subject, sprite(128, 64, 64, 0xc0206040u, 0, false)); g_gs_renderer->Flush(GSState::SAVESTATE);
    g_texture_cache->GetTargetSize(8192, 2, PSMZ32, 64, 128, true);
    send(subject, sprite(12288, 64, 128, 0x80808080u, 0xffffffffu, true)); g_gs_renderer->Flush(GSState::SAVESTATE);
    // Test-input boundary: direct Update can use an early upload encoder.
    // Finish prior original draws before installing the synthetic GPU planes.
    gswgpu::metal::wait(); const auto upper = seed(0, format >= 3 ? 2 : 0, scale), lower = seed(128, format >= 3 ? 9 : 1, scale);
    const auto before = gswgpu::target_state::capture();
    equal("partial_growth_upper_literal_input", color(view(before, 0)), upper);
    equal("partial_growth_lower_literal_input", color(view(before, 128)), lower);
    auto base = upper; base.insert(base.end(), lower.begin(), lower.end());
    const unsigned pw = 64 * scale, ph = 128 * scale, width = format ? 6 : 8, height = format ? 8 : 4;
    const unsigned count = complete ? width * height : format ? 32 : 4;
    const u32 masks[]{0xffffffffu, 0x0f000000u, 0xf0000000u, 0x00ffffffu, 0xff000000u};
    const u32 mask = masks[format];
    const unsigned psms[]{PSMCT32, PSMT4HL, PSMT4HH, PSMCT24, PSMT8H}; std::vector<u8> payload; std::vector<u32> written(count);
    for (unsigned i = 0; i < count; ++i) {
        if (format == 0 || format == 3) {
            written[i] = (0x99e13752u + i * 0x00010203u) & mask;
            for (unsigned c = 0; c < (format == 3 ? 3u : 4u); ++c) payload.push_back(u8(written[i] >> (8 * c)));
        } else if (format == 4) {
            written[i] = u32(u8(3 + i * 5)) << 24;
            payload.push_back(u8(written[i] >> 24));
        } else {
            const u8 nibble = u8((3 + i * 5) & 15); written[i] = u32(nibble) << (format == 1 ? 24 : 28);
            if (i & 1) payload.back() |= nibble << 4; else payload.push_back(nibble);
        }
    }
    auto expected_cpu = cpu(); unsigned stale_tail = 0, stale_complement = 0;
    for (unsigned i = 0; i < width * height; ++i) {
        const unsigned x = 20 + i % width, y = 60 + i / width;
        const u32 gpu = base[std::size_t(y * scale + scale / 2) * pw + x * scale + scale / 2];
        if (i >= count) stale_tail += (expected_cpu[y * 128 + x] & mask) != (gpu & mask);
        if (format) stale_complement += (expected_cpu[y * 128 + x] & ~mask) != (gpu & ~mask);
    }
    require(complete || stale_tail, "partial_growth_unreceived_tail_is_stale");
    require(!format || stale_complement, "partial_growth_GPU_complement_is_stale_in_CPU");
    for (unsigned i = 0; i < count; ++i) {
        auto& pixel = expected_cpu[(60 + i / width) * 128 + 20 + i % width]; pixel = (pixel & ~mask) | written[i];
    }
    // CT24/H8 use whole quadwords: IMAGE padding must not deliver an extra pixel.
    if (format >= 3 && payload.size() % 16) throw std::runtime_error("Layout payload has an incomplete IMAGE quadword");
    upload(subject, psms[format], 20, 60, width, height, payload); g_gs_renderer->Flush(GSState::SAVESTATE);
    equal("partial_growth_received_CPU_fields_and_exterior", cpu(), expected_cpu);
    send(subject, sprite(0, 4, 128, 0x80705030u, 0x00ffffffu, true)); g_gs_renderer->Flush(GSState::SAVESTATE);
    copy_to_ct32(subject, PSMCT32);
    const auto consumed = gswgpu::target_state::capture();
    const auto& source = view(consumed, 0); const auto& destination = view(consumed, 4096);
    require(source.width == 64 && source.height == 128 && source.dirty.empty(), "partial_growth_consumed_source_dimensions_and_pending");
    require(!(source.flags & 64) && !(destination.flags & 64), "partial_growth_native_alpha_encoding");
    std::vector<u32> native(64 * 128);
    for (unsigned y = 0; y < 128; ++y) for (unsigned x = 0; x < 64; ++x)
        native[y * 64 + x] = base[std::size_t(y * scale + scale / 2) * pw + x * scale + scale / 2];
    for (unsigned y = 0; y < ph; ++y) for (unsigned x = 0; x < 4 * scale; ++x)
        base[std::size_t(y) * pw + x] = (base[std::size_t(y) * pw + x] & 0xffffffu) | 0x80000000u;
    for (unsigned y = 0; y < 128; ++y) for (unsigned x = 0; x < 4; ++x) native[y * 64 + x] = (native[y * 64 + x] & 0xffffffu) | 0x80000000u;
    for (unsigned i = 0; i < count; ++i) {
        auto& pixel = native[(60 + i / width) * 64 + 20 + i % width]; pixel = (pixel & ~mask) | written[i];
    }
    auto expected = base; const bool filtered = force_bilinear && scale > 1;
    if (filtered) {
        // Independent source and coverage; no emitted dirty/cache rectangle
        // defines the reference. Original filtering writes RGB for CT24 and
        // alpha for H8/H4. H4 fallback interpolates the complete alpha byte;
        // literal nibble conservation is a separate nearest-only contract.
        std::unique_ptr<GSTexture> input(g_gs_device->CreateTexture(64, 128, 1, GSTexture::Format::Color));
        std::unique_ptr<GSTexture> output(g_gs_device->CreateRenderTarget(pw, ph, GSTexture::Format::Color));
        if (!input || !output || !input->Update(input->GetRect(), native.data(), 64 * 4) ||
            !output->Update(output->GetRect(), base.data(), pw * 4)) throw std::runtime_error("Partial-growth copy reference upload failed");
        std::array<GSDevice::MultiStretchRect, 2> copies{}; unsigned n = 0;
        const auto add = [&](const GSVector4i& rect) {
            auto& copy = copies[n++]; copy.src = input.get(); copy.src_rect = GSVector4(rect) / GSVector4(64.f, 128.f, 64.f, 128.f);
            copy.dst_rect = GSVector4(rect) * GSVector4(float(scale)); copy.filter = Biln; copy.wmask = format == 0 ? 15 : format == 3 ? 7 : 8;
        };
        if (count / width) add(GSVector4i(20, 60, 20 + width, 60 + count / width));
        if (count % width) add(GSVector4i(20, 60 + count / width, 20 + count % width, 61 + count / width));
        g_gs_device->DrawMultiStretchRects(copies.data(), n, output.get(), ShaderConvert::COPY); expected = download(output.get());
    } else {
        for (unsigned i = 0; i < count; ++i) for (unsigned sy = 0; sy < scale; ++sy) for (unsigned sx = 0; sx < scale; ++sx) {
            auto& pixel = expected[std::size_t((60 + i / width) * scale + sy) * pw + (20 + i % width) * scale + sx]; pixel = (pixel & ~mask) | written[i];
        }
    }
    equal("partial_growth_physical_source", color(source), expected);
    equal("partial_growth_actual_texture_consumer", color(destination), expected);
    send(subject, ad({{GIF_A_D_REG_BITBLTBUF, 2ULL << 16}, {GIF_A_D_REG_TRXPOS, 0},
        {GIF_A_D_REG_TRXREG, 64ULL | (128ULL << 32)}, {GIF_A_D_REG_TRXDIR, 1}}));
    std::vector<u32> fifo(64 * 128), expected_fifo(64 * 128);
    subject.session.readFifo({reinterpret_cast<u8*>(fifo.data()), fifo.size() * 4});
    for (unsigned y = 0; y < 128; ++y) for (unsigned x = 0; x < 64; ++x)
        expected_fifo[y * 64 + x] = expected[std::size_t(y * scale + scale / 2) * pw + x * scale + scale / 2];
    equal("partial_growth_FIFO_and_center_phase", fifo, expected_fifo);
    std::printf("PARTIAL_GROWTH scale=%u psm=%u declared_pixels=%u delivered_pixels=%u filter=%s requested_bilinear=%u\n", scale, psms[format], width * height, count, filtered ? "Biln" : "Nearest", force_bilinear);
}
std::vector<u16> read_cpu16(unsigned psm) {
    const auto& memory = g_gs_renderer->m_mem;
    std::vector<u16> result(128 * 160);
    for (unsigned y = 0; y < 160; ++y) for (unsigned x = 0; x < 128; ++x)
        result[y * 128 + x] = psm == PSMCT16 ? memory.ReadPixel16(x, y, 0, 2) : memory.ReadPixel16S(x, y, 0, 2);
    return result;
}
void check_16(unsigned scale, unsigned psm, bool complete) {
    constexpr unsigned lower_bp = 64, destination_bp = 4096;
    constexpr unsigned width = 6, height = 8, left = 20, top = 60;
    constexpr u32 growth_color = 0x80705030u;
    constexpr u32 alpha_scaled = 1u << 6;
    const unsigned count = complete ? width * height : 32;
    GSConfig.UserHacks_BilinearHack = GSBilinearDirtyMode::ForceNearest;
    Subject subject(nullptr, scale);
    initialize_display(subject);
    std::vector<u16> initial(128 * 160);
    for (unsigned i = 0; i < initial.size(); ++i)
        initial[i] = u16(0x13af + i * 171);
    upload(subject, psm, 0, 0, 128, 160, {reinterpret_cast<const u8*>(initial.data()), initial.size() * sizeof(u16)});
    equal("partial_growth_16_CPU_literal_input", read_cpu16(psm), initial);
    for (unsigned bp : {0u, lower_bp}) {
        g_texture_cache->GetTargetSize(bp, 2, psm, 64, 64, true);
        send(subject, sprite(bp, 64, 64, growth_color, 0, false, psm));
        g_gs_renderer->Flush(GSState::SAVESTATE);
    }
    for (unsigned i = 0; i < 3; ++i) {
        send(subject, sprite(0, 4, 4, growth_color + 8 * i, 0, false, psm));
        g_gs_renderer->Flush(GSState::SAVESTATE);
    }
    g_texture_cache->GetTargetSize(8192, 2, PSMZ32, 64, 128, true);
    send(subject, sprite(12288, 64, 128, 0x80808080u, 0xffffffffu, true, psm));
    g_gs_renderer->Flush(GSState::SAVESTATE);
    gswgpu::metal::wait();
    auto expected = seed(0, 1, scale, psm);
    const auto lower = seed(lower_bp, 9, scale, psm);
    const auto before = gswgpu::target_state::capture();
    equal("partial_growth_16_upper_literal_input", color(view(before, 0)), expected);
    equal("partial_growth_16_lower_literal_input", color(view(before, lower_bp)), lower);
    expected.insert(expected.end(), lower.begin(), lower.end());
    const unsigned physical_width = 64 * scale, physical_height = 128 * scale;
    auto expected_cpu = read_cpu16(psm);
    std::vector<u16> written(count);
    bool stale_tail = false;
    for (unsigned i = 0; i < count; ++i) {
        written[i] = u16(0xfa7b ^ (i * 0x527));
        expected_cpu[(top + i / width) * 128 + left + i % width] = written[i];
    }
    for (unsigned i = count; i < width * height; ++i) {
        const unsigned x = left + i % width, y = top + i / width;
        const u32 center = expected[std::size_t(y * scale + scale / 2) * physical_width + x * scale + scale / 2];
        stale_tail |= expected_cpu[y * 128 + x] != native_readback_fixture::packed(center);
    }
    require(complete || stale_tail, "partial_growth_16_unreceived_tail_is_stale");
    upload(subject, psm, left, top, width, height, {reinterpret_cast<const u8*>(written.data()), written.size() * sizeof(u16)});
    g_gs_renderer->Flush(GSState::SAVESTATE);
    equal("partial_growth_16_received_CPU_pixels_and_exterior", read_cpu16(psm), expected_cpu);
    send(subject, sprite(0, 4, 128, growth_color, 0, true, psm));
    g_gs_renderer->Flush(GSState::SAVESTATE);
    send(subject, ad({{GIF_A_D_REG_TEXA, 128ULL << 32}}));
    copy_to_ct32(subject, psm);
    const auto consumed = gswgpu::target_state::capture();
    const auto& source = view(consumed, 0);
    const auto& destination = view(consumed, destination_bp);
    require(source.width == 64 && source.height == 128 && source.dirty.empty() && owner(0)->m_TEX0.PSM == psm,
        "partial_growth_16_consumed_source_layout_dimensions_and_pending");
    require(!(source.flags & alpha_scaled) && (destination.flags & alpha_scaled),
        "partial_growth_16_CT32_consumer_uses_scaled_alpha");
    for (unsigned y = 0; y < physical_height; ++y)
        std::fill_n(expected.begin() + std::size_t(y) * physical_width, 4 * scale, growth_color);
    for (unsigned i = 0; i < count; ++i) {
        const unsigned x = left + i % width, y = top + i / width;
        for (unsigned row = 0; row < scale; ++row)
            std::fill_n(expected.begin() + std::size_t(y * scale + row) * physical_width + x * scale, scale, expand16(written[i]));
    }
    equal("partial_growth_16_physical_source", color(source), expected);
    // The original backend stores logical alpha 128 as full alpha in this
    // CT32 consumer. Check the physical plane and its later guest readback.
    auto expected_consumer = expected;
    for (auto& pixel : expected_consumer)
        if (pixel & 0x80000000u) pixel |= 0xff000000u;
    equal("partial_growth_16_texture_consumer", color(destination), expected_consumer);
    send(subject, ad({{GIF_A_D_REG_BITBLTBUF, (2ULL << 16) | (u64(psm) << 24)}, {GIF_A_D_REG_TRXPOS, 0},
        {GIF_A_D_REG_TRXREG, 64ULL | (128ULL << 32)}, {GIF_A_D_REG_TRXDIR, 1}}));
    std::vector<u16> fifo(64 * 128), expected_fifo(64 * 128);
    std::vector<u32> expected_centers(64 * 128);
    subject.session.readFifo({reinterpret_cast<u8*>(fifo.data()), fifo.size() * sizeof(u16)});
    for (unsigned y = 0; y < 128; ++y) for (unsigned x = 0; x < 64; ++x) {
        const u32 pixel = expected[std::size_t(y * scale + scale / 2) * physical_width + x * scale + scale / 2];
        expected_centers[y * 64 + x] = pixel;
        expected_fifo[y * 64 + x] = u16(native_readback_fixture::packed(pixel));
    }
    equal("partial_growth_16_FIFO_and_center_phase", fifo, expected_fifo);
    send(subject, ad({{GIF_A_D_REG_BITBLTBUF, destination_bp | (1ULL << 16)}, {GIF_A_D_REG_TRXPOS, 0},
        {GIF_A_D_REG_TRXREG, 64ULL | (128ULL << 32)}, {GIF_A_D_REG_TRXDIR, 1}}));
    std::vector<u32> consumer_fifo(64 * 128);
    subject.session.readFifo({reinterpret_cast<u8*>(consumer_fifo.data()), consumer_fifo.size() * sizeof(u32)});
    equal("partial_growth_16_CT32_consumer_FIFO", consumer_fifo, expected_centers);
    std::printf("PARTIAL_GROWTH_16 scale=%u psm=%u declared_pixels=%u delivered_pixels=%u\n", scale, psm, width * height, count);
}
}
void partial_growth_checks() {
    UI ui; const auto previous = GSConfig;
    struct Restore { Pcsx2Config::GSOptions previous; ~Restore() { GSConfig = previous; } } restore{previous};
    for (unsigned scale : {1u, 2u, 3u, 4u}) for (unsigned format = 0; format < 5; ++format)
        for (bool complete : {false, true}) for (bool bilinear : {false, true})
            partial_growth_fixture::check(scale, format, complete, bilinear);
    for (unsigned scale : {1u, 2u, 3u, 4u}) for (unsigned psm : {PSMCT16, PSMCT16S})
        for (bool complete : {false, true})
            partial_growth_fixture::check_16(scale, psm, complete);
}
