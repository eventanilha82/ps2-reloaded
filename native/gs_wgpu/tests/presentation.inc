// SPDX-License-Identifier: GPL-3.0-or-later
// Host-owned targets and own colors; no window, display server or game inputs.
std::vector<u32> read_present_target(GSDeviceWGPU& device, const gswgpu::PresentTarget& target)
{
    const u32 pitch = (target.width * 4 + 255) & ~255u;
    auto bd = WGPU_BUFFER_DESCRIPTOR_INIT;
    bd.size = size_t(pitch) * target.height; bd.usage = WGPUBufferUsage_CopyDst | WGPUBufferUsage_MapRead;
    const auto buffer = wgpuDeviceCreateBuffer(device.context.device, &bd);
    const ScopedGuard release([&] { wgpuBufferRelease(buffer); });
    auto ed = WGPU_COMMAND_ENCODER_DESCRIPTOR_INIT;
    const auto encoder = wgpuDeviceCreateCommandEncoder(device.context.device, &ed);
    auto source = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT; source.texture = target.texture;
    auto destination = WGPU_TEXEL_COPY_BUFFER_INFO_INIT;
    destination.buffer = buffer; destination.layout.bytesPerRow = pitch; destination.layout.rowsPerImage = target.height;
    const WGPUExtent3D extent{target.width, target.height, 1};
    wgpuCommandEncoderCopyTextureToBuffer(encoder, &source, &destination, &extent);
    auto cd = WGPU_COMMAND_BUFFER_DESCRIPTOR_INIT;
    const auto command = wgpuCommandEncoderFinish(encoder, &cd);
    wgpuQueueSubmit(device.queue, 1, &command);
    wgpuCommandBufferRelease(command); wgpuCommandEncoderRelease(encoder);
    // Deliberately do not call device.Flush/Wait: the external host read must
    // observe work submitted by Begin/EndPresent, not flush it on their behalf.
    AsyncResult<WGPUMapAsyncStatus> mapped;
    auto callback = WGPU_BUFFER_MAP_CALLBACK_INFO_INIT;
    callback.mode = WGPUCallbackMode_AllowSpontaneous; callback.userdata1 = &mapped;
    callback.callback = [](WGPUMapAsyncStatus status, WGPUStringView, void* output, void*) {
        auto& result = *static_cast<AsyncResult<WGPUMapAsyncStatus>*>(output);
        result.value = status; result.done.store(true, std::memory_order_release);
    };
    wgpuBufferMapAsync(buffer, WGPUMapMode_Read, 0, bd.size, callback);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (!mapped.done.load(std::memory_order_acquire)) {
        if (std::chrono::steady_clock::now() > deadline) std::_Exit(3);
        wgpuDevicePoll(device.context.device, false, nullptr);
        wgpuInstanceProcessEvents(device.context.instance);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    if (mapped.value != WGPUMapAsyncStatus_Success) throw std::runtime_error("host target readback failed");
    const auto* bytes = static_cast<const u8*>(wgpuBufferGetConstMappedRange(buffer, 0, bd.size));
    std::vector<u32> pixels(size_t(target.width) * target.height);
    for (u32 y = 0; y < target.height; y++) std::memcpy(pixels.data() + y * target.width, bytes + y * pitch, target.width * 4);
    wgpuBufferUnmap(buffer);
    if (target.format == WGPUTextureFormat_BGRA8Unorm)
        for (auto& pixel : pixels) pixel = (pixel & 0xff00ff00) | ((pixel & 0xff) << 16) | ((pixel >> 16) & 0xff);
    return pixels;
}

void presentation_checks(GSDeviceWGPU& device)
{
    struct Output final : gswgpu::Presentation {
        gswgpu::PresentTarget target;
        bool attached = true, available = true, leased = false;
        unsigned acquisitions = 0, presented = 0, discarded = 0;
        bool has_surface() const noexcept override { return attached; }
        gswgpu::PresentTarget acquire() override {
            acquisitions++;
            if (!available) return {};
            require(!leased, "single outstanding host target"); leased = true; return target;
        }
        void finish(bool present) noexcept override {
            require(leased, "finish exactly one host target"); leased = false;
            if (present) presented++; else discarded++;
        }
    } output;
    const auto prior_output = device.context.presentation;
    const ScopedGuard detach([&] { device.DestroySurface(); device.context.presentation = prior_output; });
    ImGui::CreateContext();
    const ScopedGuard release_context([] { ImGui::DestroyContext(); });
    auto& io = ImGui::GetIO(); io.IniFilename = nullptr; io.DisplaySize = ImVec2(64, 64); io.DeltaTime = 1.0f / 60;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures; io.Fonts->AddFontDefault();
    const auto end = [&] { ImGui::NewFrame(); device.EndPresent(); };
    const GSVector4 full(0, 0, 1, 1);
    for (unsigned scale : {1u, 2u, 4u}) for (auto format : {WGPUTextureFormat_RGBA8Unorm, WGPUTextureFormat_BGRA8Unorm}) {
        const u32 width = 32 * scale, height = 24 * scale;
        auto descriptor = WGPU_TEXTURE_DESCRIPTOR_INIT;
        descriptor.size = {width, height, 1}; descriptor.format = format;
        descriptor.usage = WGPUTextureUsage_RenderAttachment | WGPUTextureUsage_CopySrc;
        const auto texture = wgpuDeviceCreateTexture(device.context.device, &descriptor);
        const auto view = wgpuTextureCreateView(texture, nullptr);
        const ScopedGuard release_target([&] { device.DestroySurface(); wgpuTextureViewRelease(view); wgpuTextureRelease(texture); });
        output.target = {texture, view, format, width, height}; device.context.presentation = &output;
        require(device.HasSurface(), "host surface attached");
        std::unique_ptr<GSTexture> source(device.CreateTexture(8, 8, 1, GSTexture::Format::Color));
        std::vector<u32> pixels(64);
        for (u32 y = 0; y < 8; y++) for (u32 x = 0; x < 8; x++) pixels[y * 8 + x] = 0xc0800000 | (y * 32 << 8) | (x * 32);
        require(source->Update(source->GetRect(), pixels.data(), 32), "own presentation pattern");
        for (bool crop : {false, true}) for (bool clipped : {false, true}) for (auto filter : {Filter::Nearest, Filter::Biln}) {
            const GSVector4 sr = crop ? GSVector4(0.25f, 0.125f, 0.75f, 0.625f) : full;
            const GSVector4i rectangle(clipped ? -2 * int(scale) : 4 * int(scale), 4 * scale,
                clipped ? 14 * scale : 20 * scale, 20 * scale);
            require(device.BeginPresent(false) == GSDevice::PresentResult::OK, "acquire host frame");
            device.PresentRect(source.get(), sr, nullptr, GSVector4(rectangle), PresentShader::COPY, 0, filter);
            end();
            auto actual = read_present_target(device, output.target);
            std::vector<u32> expected(width * height, 0xff000000);
            const auto channel = [&](int coordinate, int start, int span, int origin, int length) {
                const int numerator = start * 2 * length + (2 * (coordinate - origin) + 1) * span;
                if (filter == Filter::Nearest) return 32 * std::clamp(numerator / (2 * length), 0, 7);
                return std::clamp((numerator - length) * 32 / (2 * length), 0, 224);
            };
            for (int y = std::max(0, rectangle.y); y < std::min(int(height), rectangle.w); y++)
                for (int x = std::max(0, rectangle.x); x < std::min(int(width), rectangle.z); x++) {
                    const u32 red = channel(x, crop ? 2 : 0, crop ? 4 : 8, rectangle.x, rectangle.width());
                    const u32 green = channel(y, crop ? 1 : 0, crop ? 4 : 8, rectangle.y, rectangle.height());
                    expected[y * width + x] = 0xc0800000 | (green << 8) | red;
                }
            compare("host_present_COPY_crop_clip_filter_alpha", actual, expected);
            require(!output.leased, "host frame released after submit");
        }
        require(device.BeginPresent(false) == GSDevice::PresentResult::OK, "acquire blank frame"); end();
        compare("host_present_blank_clears_prior_frame", read_present_target(device, output.target), std::vector<u32>(width * height, 0xff000000));
        const auto acquisitions = output.acquisitions;
        require(device.BeginPresent(true) == GSDevice::PresentResult::FrameSkipped && output.acquisitions == acquisitions, "explicit skip avoids host acquisition");
        output.available = false;
        require(device.BeginPresent(false) == GSDevice::PresentResult::FrameSkipped && !output.leased, "unavailable host skips without lease");
        output.available = true;
        const auto saved = output.target;
        for (unsigned invalid = 0; invalid < 3; invalid++) {
            output.target = saved;
            if (invalid == 0) output.target.width = 0;
            else if (invalid == 1) output.target.view = nullptr;
            else output.target.texture = nullptr;
            bool refused = false; try { device.BeginPresent(false); } catch (const std::exception&) { refused = true; }
            require(refused && !output.leased, "invalid or partial host target discarded");
        }
        output.target = saved;
        require(device.BeginPresent(false) == GSDevice::PresentResult::OK, "acquire before detach");
        bool refused = false; try { device.BeginPresent(false); } catch (const std::exception&) { refused = true; }
        require(refused && output.leased, "double begin preserves existing lease");
        device.DestroySurface(); require(!output.leased && !device.HasSurface(), "detach discards active host lease");
        refused = false; try { device.EndPresent(); } catch (const std::exception&) { refused = true; }
        require(refused && !output.leased, "end without an acquisition is refused");
    }
    // Pending GS work and presentation share one submission; all skip reasons
    // still submit GS work. External readbacks cannot repair a missing flush.
    std::unique_ptr<GSTexture> pending(device.CreateRenderTarget(16, 16, GSTexture::Format::Color));
    device.ClearRenderTarget(pending.get(), 0); static_cast<GSTextureWGPU*>(pending.get())->CommitClear(); device.Flush();
    auto vertices = triangle(0x80402010); const u16 indices[] = {0, 1, 2};
    auto config = configuration(pending.get(), vertices.data(), indices, 3, 3);
    auto td = WGPU_TEXTURE_DESCRIPTOR_INIT;
    td.size = {16, 16, 1}; td.format = WGPUTextureFormat_RGBA8Unorm;
    td.usage = WGPUTextureUsage_RenderAttachment | WGPUTextureUsage_CopySrc;
    const auto host_texture = wgpuDeviceCreateTexture(device.context.device, &td);
    const auto host_view = wgpuTextureCreateView(host_texture, nullptr);
    const ScopedGuard release_host([&] { device.DestroySurface(); wgpuTextureViewRelease(host_view); wgpuTextureRelease(host_texture); });
    output.target = {host_texture, host_view, td.format, 16, 16}; output.available = true;
    device.context.presentation = &output;
    device.RenderHW(config);
    const auto before = device.UploadStatistics().submissions;
    require(device.BeginPresent(false) == GSDevice::PresentResult::OK, "acquire with pending GS work");
    device.PresentRect(pending.get(), full, nullptr, GSVector4(0, 0, 16, 16), PresentShader::COPY, 0, Filter::Nearest);
    end();
    require(device.UploadStatistics().submissions == before + 1, "GS and presentation share one submission");
    compare("host_present_samples_pending_GS", read_present_target(device, output.target), std::vector<u32>(256, 0x80402010));
    auto& target = *static_cast<GSTextureWGPU*>(pending.get());
    for (unsigned reason = 0; reason < 3; reason++) {
        const u32 color = 0x80506070 + reason * 0x000a0a0a;
        if (reason == 2) device.DestroySurface();
        vertices = triangle(color); config.verts = vertices.data(); device.RenderHW(config);
        if (reason == 1) output.available = false;
        require(device.BeginPresent(reason == 0) == GSDevice::PresentResult::FrameSkipped, "pending work with skipped output");
        compare("host_skip_submits_pending_GS", read_present_target(device, {target.texture, target.view, target.native_format, 16, 16}), std::vector<u32>(256, color));
    }
    require(output.presented == 55 && output.discarded == 24, "host frame completion counts");
}
