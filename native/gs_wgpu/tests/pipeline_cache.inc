// SPDX-License-Identifier: GPL-3.0-or-later
// Dynamic FIX changes pixels while retaining one pipeline. Different pipeline
// blend operations share shader modules; all expectations are own colors.
void pipeline_cache_checks(GSDeviceWGPU& device)
{
    std::unique_ptr<GSTexture> target(device.CreateRenderTarget(16, 16, GSTexture::Format::Color));
    const auto vertices = triangle(0x80808080); const u16 indices[] = {0, 1, 2};
    auto config = configuration(target.get(), vertices.data(), indices, 3, 3);
    config.blend = GSHWDrawConfig::BlendState(true, GSDevice::CONST_COLOR, GSDevice::CONST_ZERO,
        GSDevice::OP_ADD, GSDevice::CONST_ONE, GSDevice::CONST_ZERO, true, 0);
    const u64 pipelines_before = device.pipeline_creations;
    const auto draw = [&](u32 value, const char* name) {
        device.ClearRenderTarget(target.get(), 0);
        device.RenderHW(config);
        compare(name, read(device, target.get()), std::vector<u32>(256, 0x80000000 | value * 0x010101));
    };
    for (unsigned fix = 0; fix <= 128; fix++) {
        config.blend.constant = fix;
        draw(fix, "pipeline_cache_dynamic_FIX_pixels");
    }
    require(device.pipeline_creations - pipelines_before <= 1, "dynamic FIX reuses one pipeline");
    const u64 vertex_before = device.vertex_shader_creations, fragment_before = device.fragment_shader_creations;
    config.blend.constant = 32;
    config.blend.op = GSDevice::OP_SUBTRACT; draw(32, "pipeline_cache_subtract_pixels");
    config.blend.op = GSDevice::OP_REV_SUBTRACT; draw(0, "pipeline_cache_reverse_pixels");
    require(device.vertex_shader_creations == vertex_before && device.fragment_shader_creations == fragment_before,
        "blend pipeline variants reuse shader modules");
    require(device.pipeline_creations - pipelines_before == 3, "three actual blend descriptors remain distinct");
}
