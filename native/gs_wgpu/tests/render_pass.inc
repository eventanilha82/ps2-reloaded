// SPDX-License-Identifier: GPL-3.0-or-later
// Same-attachment draws coalesce; GPU copies, lazy clears and RT/DS switches
// preserve their original boundaries. Colors and expectations are synthetic.
void render_pass_checks(GSDeviceWGPU& device)
{
    std::unique_ptr<GSTexture> target(device.CreateRenderTarget(16, 16, GSTexture::Format::Color));
    std::unique_ptr<GSTexture> other(device.CreateRenderTarget(16, 16, GSTexture::Format::Color));
    std::unique_ptr<GSTexture> snapshot(device.CreateTexture(16, 16, 1, GSTexture::Format::Color));
    std::unique_ptr<GSTexture> depth_a(device.CreateDepthStencil(16, 16)), depth_b(device.CreateDepthStencil(16, 16));
    for (auto* t : {target.get(), other.get()}) {
        device.ClearRenderTarget(t, 0); static_cast<GSTextureWGPU*>(t)->CommitClear();
    }
    device.ClearDepth(depth_a.get(), 0.25f); static_cast<GSTextureWGPU*>(depth_a.get())->CommitClear();
    device.ClearDepth(depth_b.get(), 0.75f); static_cast<GSTextureWGPU*>(depth_b.get())->CommitClear();
    device.Flush();
    auto vertices = triangle(0x80101010); const u16 indices[] = {0, 1, 2};
    auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
    const auto before = device.hardware_passes;
    device.RenderHW(config);
    vertices = triangle(0x80202020); config.scissor = GSVector4i(8, 0, 16, 16); device.RenderHW(config);
    require(device.hardware_passes == before + 1, "consecutive compatible draws share a hardware pass");
    device.CopyRect(target.get(), snapshot.get(), target->GetRect(), 0, 0);
    vertices = triangle(0x80303030); config.scissor = target->GetRect(); device.RenderHW(config);
    require(device.hardware_passes == before + 2, "copy ends hardware pass before taking snapshot");
    device.ClearRenderTarget(target.get(), 0x80404040);
    vertices = triangle(0x80505050); config.scissor = GSVector4i(0, 0, 8, 16); device.RenderHW(config);
    require(device.hardware_passes == before + 3, "lazy clear starts a new hardware pass");
    config.rt = other.get(); config.scissor = other->GetRect();
    vertices = triangle(0x80606060); device.RenderHW(config);
    require(device.hardware_passes == before + 4, "color attachment change starts a new pass");
    config.depth.ztst = 2; config.depth.zwe = 1; // GEQUAL and write.
    const auto z_draw = [&](GSTexture* depth, u32 color, u32 z, const GSVector4i& scissor) {
        config.ds = depth; config.scissor = scissor; vertices = triangle(color);
        for (auto& vertex : vertices) vertex.XYZ.Z = z;
        device.RenderHW(config);
    };
    const GSVector4i left(0, 0, 8, 16), right(8, 0, 16, 16);
    z_draw(depth_a.get(), 0x80707070, 0x80000000, left);  // 0.5 >= 0.25: writes A.
    z_draw(depth_b.get(), 0x80808080, 0x80000000, right); // 0.5 < 0.75: rejected.
    z_draw(depth_a.get(), 0x80909090, 0x60000000, left);  // 0.375 < A's new 0.5.
    z_draw(depth_b.get(), 0x80a0a0a0, 0xa0000000, left);  // 0.625 < unchanged B.
    require(device.hardware_passes == before + 8, "depth attachment changes start new passes");
    std::unique_ptr<GSTexture> z_a(device.CreateTexture(16, 16, 1, GSTexture::Format::DepthColor));
    std::unique_ptr<GSTexture> z_b(device.CreateTexture(16, 16, 1, GSTexture::Format::DepthColor));
    device.CopyRect(depth_a.get(), z_a.get(), depth_a->GetRect(), 0, 0);
    device.CopyRect(depth_b.get(), z_b.get(), depth_b->GetRect(), 0, 0);
    std::vector<u32> expected_snapshot(256), expected_target(256), expected_other(256), expected_z_a(256);
    for (unsigned y = 0; y < 16; y++) for (unsigned x = 0; x < 16; x++) {
        expected_snapshot[y * 16 + x] = x < 8 ? 0x80101010 : 0x80202020;
        expected_target[y * 16 + x] = x < 8 ? 0x80505050 : 0x80404040;
        expected_other[y * 16 + x] = x < 8 ? 0x80707070 : 0x80606060;
        expected_z_a[y * 16 + x] = x < 8 ? 0x3f000000 : 0x3e800000;
    }
    compare("hardware_pass_snapshot_before_later_draws", read(device, snapshot.get()), expected_snapshot);
    compare("hardware_pass_clear_and_scissor", read(device, target.get()), expected_target);
    compare("hardware_pass_attachment_switch", read(device, other.get()), expected_other);
    compare("hardware_pass_depth_A_writes", read(device, z_a.get()), expected_z_a);
    compare("hardware_pass_depth_B_preserved", read(device, z_b.get()), std::vector<u32>(256, 0x3f400000));
}
