// SPDX-License-Identifier: GPL-3.0-or-later
// Own GS commands. Copy an upscaled target with adjacent fractional edges.
void sprite_copy_coverage(Subject& subject, unsigned scale) {
    constexpr u32 copied = 0x8036528d, background = 0x80b11f19;
    constexpr unsigned source_page = 32, page_blocks = 32;
    constexpr unsigned ofx = 9, ofy = 23, half = 32 * 16, extent = 64 * 16;
    const auto render = [&](bool vertical, bool gap, unsigned fraction) {
        subject.reset();
        auto source = draw(copied);
        for (auto& word : source) {
            if (word.hi == GIF_A_D_REG_FRAME_1) word.lo |= source_page;
        }
        subject.send(3, source);
        subject.send(3, rta_gradient(3));
        subject.send(3, draw(background));
        subject.session.wait();

        GIFRegTEX0 texture{};
        texture.TBP0 = source_page * page_blocks;
        texture.TBW = 1;
        texture.TW = texture.TH = 6;
        texture.TCC = texture.TFX = 1;
        GIFRegTEX1 filter{};
        filter.LCM = filter.MMAG = filter.MMIN = 1;
        GIFRegCLAMP clamp{};
        clamp.WMS = clamp.WMT = 1;
        subject.send(3, ad({
            {GIF_A_D_REG_TEX0_1, texture.U64}, {GIF_A_D_REG_TEX1_1, filter.U64},
            {GIF_A_D_REG_CLAMP_1, clamp.U64}, {GIF_A_D_REG_XYOFFSET_1, ofx | (u64(ofy) << 32)},
            {GIF_A_D_REG_PRIM, 6 | (1 << 4) | (1 << 8)}
        }));

        const auto vertex = [](unsigned x, unsigned y) {
            return Reg{GIF_A_D_REG_XYZ2, (ofx + x) | (u64(ofy + y) << 16)};
        };
        const auto uv = [](unsigned x, unsigned y) {
            return Reg{GIF_A_D_REG_UV, (x + 8) | (u64(y + 8) << 16)};
        };
        const auto strip = [&](unsigned first, unsigned last) {
            const unsigned x0 = vertical ? 0 : first, y0 = vertical ? first : 0;
            const unsigned x1 = vertical ? extent : last, y1 = vertical ? last : extent;
            subject.send(3, ad({uv(x0, y0), vertex(x0, y0), uv(x1, y1), vertex(x1, y1)}));
        };
        strip(0, half - fraction);
        strip(half + (gap ? 16 : 0), extent);
        subject.session.wait();
        return rta_physical_pixels(scale);
    };

    for (bool vertical : {false, true}) {
        const auto reference = render(vertical, false, 0);
        require(std::none_of(reference.begin(), reference.end(), [](u32 value) {
            return (value & 0xffffff) == (background & 0xffffff);
        }) && std::set<u32>(reference.begin(), reference.end()).size() > 64,
            "sprite_copy_aligned_reference_covers_gradient");
        equal(vertical ? "sprite_copy_fractional_Y" : "sprite_copy_fractional_X",
              render(vertical, false, 8), reference);
    }
    const auto open = render(false, true, 0);
    const unsigned stride = 64 * scale;
    require((open[32 * scale * stride + 32 * scale] & 0xffffff) == (background & 0xffffff),
            "sprite_copy_reference_leaves_native_hole");
    equal("sprite_copy_preserves_native_hole", render(false, true, 8), open);
}
