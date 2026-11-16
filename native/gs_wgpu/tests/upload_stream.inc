// SPDX-License-Identifier: GPL-3.0-or-later
// Own bytes verify disjoint ranges, page growth and queue-ordered reuse without
// a CPU/GPU wait between submissions. GS fixtures separately exercise bindings.
std::vector<u32> read_upload_result(GSDeviceWGPU& device, WGPUBuffer buffer, size_t bytes)
{
    AsyncResult<WGPUMapAsyncStatus> mapped;
    auto callback = WGPU_BUFFER_MAP_CALLBACK_INFO_INIT;
    callback.mode = WGPUCallbackMode_AllowSpontaneous; callback.userdata1 = &mapped;
    callback.callback = [](WGPUMapAsyncStatus status, WGPUStringView, void* output, void*) {
        auto& result = *static_cast<AsyncResult<WGPUMapAsyncStatus>*>(output);
        result.value = status; result.done.store(true, std::memory_order_release);
    };
    wgpuBufferMapAsync(buffer, WGPUMapMode_Read, 0, bytes, callback);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (!mapped.done.load(std::memory_order_acquire)) {
        if (std::chrono::steady_clock::now() > deadline) std::_Exit(3);
        wgpuDevicePoll(device.context.device, false, nullptr);
        wgpuInstanceProcessEvents(device.context.instance);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    if (mapped.value != WGPUMapAsyncStatus_Success) throw std::runtime_error("upload stream readback failed");
    std::vector<u32> result(bytes / 4);
    std::memcpy(result.data(), wgpuBufferGetConstMappedRange(buffer, 0, bytes), bytes);
    wgpuBufferUnmap(buffer);
    return result;
}

void upload_stream_checks(GSDeviceWGPU& device)
{
    device.Wait();
    device.context.begin_scope();
    gswgpu::UploadStream stream(device.context.device, device.queue);
    constexpr size_t count = 1024, large_words = (gswgpu::UploadStream::page_size + 256) / 4;
    std::vector<u32> expected(count * 4 + 4 + large_words);
    const auto make_readback = [&](size_t bytes) {
        auto descriptor = WGPU_BUFFER_DESCRIPTOR_INIT;
        descriptor.size = bytes; descriptor.usage = WGPUBufferUsage_CopyDst | WGPUBufferUsage_MapRead;
        return wgpuDeviceCreateBuffer(device.context.device, &descriptor);
    };
    const auto first_result = make_readback(expected.size() * 4), second_result = make_readback(16);
    const ScopedGuard release([&] { wgpuBufferRelease(first_result); wgpuBufferRelease(second_result); });
    auto ed = WGPU_COMMAND_ENCODER_DESCRIPTOR_INIT;
    const auto encoder = wgpuDeviceCreateCommandEncoder(device.context.device, &ed);
    gswgpu::UploadSlice first;
    for (size_t i = 0; i < count; i++) {
        const std::array<u32, 4> words{u32(i), u32(~i), u32(i * 65537), u32(0xa5012345 ^ i)};
        std::copy(words.begin(), words.end(), expected.begin() + i * 4);
        const auto slice = stream.upload(words.data(), 16);
        if (!i) first = slice;
        wgpuCommandEncoderCopyBufferToBuffer(encoder, slice.buffer, slice.offset, first_result, i * 16, 16);
    }
    const std::array<u8, 13> odd{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};
    std::memcpy(expected.data() + count * 4, odd.data(), odd.size());
    const auto padded = stream.upload(odd.data(), odd.size());
    wgpuCommandEncoderCopyBufferToBuffer(encoder, padded.buffer, padded.offset, first_result, count * 16, 16);
    auto* large = expected.data() + count * 4 + 4;
    for (size_t i = 0; i < large_words; i++) large[i] = u32(0x6d2b79f5 ^ (i * 0x01010101));
    const auto grown = stream.upload(large, large_words * 4);
    require(grown.buffer != first.buffer && stream.buffer_creations == 2, "upload stream grows beyond one page");
    wgpuCommandEncoderCopyBufferToBuffer(encoder, grown.buffer, grown.offset, first_result, count * 16 + 16, large_words * 4);
    auto cd = WGPU_COMMAND_BUFFER_DESCRIPTOR_INIT;
    const auto first_commands = wgpuCommandEncoderFinish(encoder, &cd);
    stream.submit(first_commands);
    wgpuCommandBufferRelease(first_commands); wgpuCommandEncoderRelease(encoder);

    // No wait here: the next staged write must follow the earlier GPU copies.
    const std::array<u32, 4> next{0x12345678, 0xabcdef01, 0x76543210, 0xffeeddcc};
    const auto reused = stream.upload(next.data(), 16);
    require(reused.buffer == first.buffer && reused.offset == first.offset, "upload stream reuses submitted page");
    const auto later = wgpuDeviceCreateCommandEncoder(device.context.device, &ed);
    wgpuCommandEncoderCopyBufferToBuffer(later, reused.buffer, reused.offset, second_result, 0, 16);
    const auto second_commands = wgpuCommandEncoderFinish(later, &cd);
    stream.submit(second_commands);
    wgpuCommandBufferRelease(second_commands); wgpuCommandEncoderRelease(later);
    device.Validate("upload stream queue ordering");
    compare("upload_stream_disjoint_growth_padding", read_upload_result(device, first_result, expected.size() * 4), expected);
    compare("upload_stream_reuse_after_submit", read_upload_result(device, second_result, 16), std::vector<u32>(next.begin(), next.end()));
    require(stream.allocations == count + 3 && stream.buffer_creations == 2, "upload stream bounds buffer creation");
    require(stream.write_calls < 16, "upload stream batches staging calls");
    for (auto bytes : {size_t(0), SIZE_MAX}) {
        bool refused = false;
        try { stream.upload(next.data(), bytes); } catch (const std::runtime_error&) { refused = true; }
        require(refused, "upload stream rejects invalid allocation before GPU access");
    }
}
