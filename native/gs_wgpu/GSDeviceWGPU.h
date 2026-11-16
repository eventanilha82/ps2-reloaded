// SPDX-License-Identifier: GPL-3.0-or-later
// Experimental GPU device adapter. GS decisions remain in the pinned PCSX2 GS.
#pragma once

#include "GS/Renderers/Common/GSDevice.h"
#include "Context.h"
#include "UploadStream.h"
#include <map>
#include <memory>
#include <stdexcept>

class GSDeviceWGPU;

class GSTextureWGPU final : public GSTexture
{
public:
    GSTextureWGPU(GSDeviceWGPU& owner, Usage usage, int width, int height,
                  int levels, Format format);
    ~GSTextureWGPU() override;
    void* GetNativeHandle() const override { return texture; }
    bool Update(const GSVector4i& rectangle, const void* data, int pitch, int layer) override;
    bool Map(GSMap& map, const GSVector4i* rectangle, int layer) override;
    void Unmap() override;
    void GenerateMipmap() override;
    void CommitClear();
    void MarkDirty() { m_state = State::Dirty; }
    WGPUTexture texture = nullptr;
    WGPUTextureView view = nullptr;
    WGPUTextureView sample_view = nullptr;
    WGPUTextureFormat native_format = WGPUTextureFormat_Undefined;

private:
    GSDeviceWGPU& owner;
    std::vector<u8> upload;
    GSVector4i mapped_rectangle{};
    int mapped_layer = 0;
    bool mapped = false;
};

class GSDownloadTextureWGPU final : public GSDownloadTexture
{
public:
    GSDownloadTextureWGPU(GSDeviceWGPU& owner, u32 width, u32 height, GSTexture::Format format);
    ~GSDownloadTextureWGPU() override;
    void CopyFromTexture(const GSVector4i& destination, GSTexture* source,
                         const GSVector4i& source_rectangle, u32 level,
                         bool use_transfer_pitch) override;
    bool Map(const GSVector4i& rectangle) override;
    void Unmap() override;
    void Flush() override;

private:
    GSDeviceWGPU& owner;
    WGPUBuffer buffer = nullptr;
    size_t bytes = 0;
    bool completed_content = false;
    void MapCompletedBuffer();
};

class GSDeviceWGPU final : public GSDevice
{
public:
#ifdef PS2_RELOADED_GS_WGPU_EMBEDDED_SHADERS
    GSDeviceWGPU(gswgpu::Context& context, RenderAPI api);
#endif
    GSDeviceWGPU(gswgpu::Context& context, RenderAPI api, std::string tfx_source, std::string convert_source,
                 std::string merge_source, std::string interlace_source);
    ~GSDeviceWGPU() override;
    bool Create(GSVSyncMode mode, bool throttle) override;
    void Destroy() override;
    RenderAPI GetRenderAPI() const override { return render_api; }
    bool HasSurface() const override { return context.presentation && context.presentation->has_surface(); }
    void DestroySurface() override;
    bool UpdateWindow() override { return AcquireWindow(false); }
    void ResizeWindow(u32 width, u32 height, float scale) override;
    bool SupportsExclusiveFullscreen() const override { return false; }
    PresentResult BeginPresent(bool skip) override;
    void EndPresent() override;
    void SetVSyncMode(GSVSyncMode mode, bool throttle) override;
    std::string GetDriverInfo() const override { return "experimental GSDeviceWGPU / wgpu-native"; }
    bool SetGPUTimingEnabled(bool) override { return false; }
    float GetAndResetAccumulatedGPUTime() override { return 0; }
    bool SetGPUPipelineStatisticsEnabled(bool) override { return false; }
    GPUPipelineStatistics GetAndResetAccumulatedGPUPipelineStatistics() override { return {}; }
    void PushDebugGroup(const char*, ...) override {}
    void PopDebugGroup() override {}
    void InsertDebugMessage(DebugMessageCategory, const char*, ...) override {}
    std::unique_ptr<GSDownloadTexture> CreateDownloadTexture(u32 width, u32 height, GSTexture::Format format) override;
    void CopyRect(GSTexture* source, GSTexture* destination, const GSVector4i& rectangle,
                  u32 x, u32 y) override;
    void PresentRect(GSTexture*, const GSVector4&, GSTexture*, const GSVector4&,
                     PresentShader, float, Filter) override;
    void UpdateCLUTTexture(GSTexture*, float, u32, u32, GSTexture*, u32, u32) override { Unsupported("CLUT conversion"); }
    void ConvertToIndexedTexture(GSTexture*, float, u32, u32, u32, u32, GSTexture*, u32, u32) override { Unsupported("indexed conversion"); }
    void FilteredDownsampleTexture(GSTexture*, GSTexture*, u32, const GSVector2i&, const GSVector4&) override { Unsupported("filtered downsample"); }
    void RenderHW(GSHWDrawConfig& config) override;
    void ClearSamplerCache() override;

    WGPUCommandEncoder Encoder();
    void Flush();
    void Wait();
    void Validate(const char* operation);
    gswgpu::UploadSlice Upload(const void* data, size_t bytes) { return uploads->upload(data, bytes); }
    const gswgpu::UploadStream& UploadStatistics() const { return *uploads; }
    [[noreturn]] static void Unsupported(const char* operation);
    gswgpu::Context& context;
    WGPUQueue queue = nullptr;
    u64 draw_calls = 0, feedback_copies = 0, pipeline_creations = 0;
    u64 vertex_shader_creations = 0, fragment_shader_creations = 0;
    u64 hardware_passes = 0;
    u64 texture_creations = 0, sampler_creations = 0;
    u64 expansion_draws[6]{}, aa1_draws[4]{};
    u64 conversion_draws[unsigned(ShaderConvert::Count)]{};
    u64 presented_frames = 0;
    u32 last_target_width = 0, last_target_height = 0;

protected:
    GSTexture* CreateSurface(GSTexture::Usage usage, int width, int height, int levels, GSTexture::Format format) override;
    void DoMerge(GSTexture* [3], GSVector4*, GSTexture*, GSVector4*, const GSRegPMODE&, const GSRegEXTBUF&, u32, Filter) override;
    void DoInterlace(GSTexture*, const GSVector4&, GSTexture*, const GSVector4&, ShaderInterlace, Filter, const InterlaceConstantBuffer&) override;
    void DoFXAA(GSTexture*, GSTexture*) override { Unsupported("FXAA"); }
    void DoShadeBoost(GSTexture*, GSTexture*, const float[4]) override { Unsupported("shade boost"); }
    bool DoCAS(GSTexture*, GSTexture*, bool, const std::array<u32, NUM_CAS_CONSTANTS>&) override { Unsupported("CAS"); }
    void DoStretchRect(GSTexture*, const GSVector4&, GSTexture*, const GSVector4&, ShaderConvertSelector, Filter) override;

private:
    RenderAPI render_api;
    WGPURenderPipeline Pipeline(const GSHWDrawConfig& config);
    WGPUSampler Sampler(const WGPUSamplerDescriptor& descriptor);
    std::array<WGPUSampler, 64> sampler_cache{};
    WGPURenderPassEncoder BeginHWPass(WGPUTextureView color, WGPUTextureView depth);
    void EndHWPass();
    void DrawDisplayQuad(GSTexture*, const GSVector4&, GSTexture*, const GSVector4&,
                         const std::string& shader, const std::string& entry, Filter,
                         const void* constants, bool blend, u32 write_mask);
    WGPUCommandEncoder encoder = nullptr;
    WGPURenderPassEncoder hardware_pass = nullptr;
    WGPUTextureView pass_color = nullptr, pass_depth = nullptr;
    std::unique_ptr<gswgpu::UploadStream> uploads;
    gswgpu::PresentTarget present_target;
    gswgpu::Presentation* presenter = nullptr;
    WGPUBindGroupLayout constants_layout = nullptr, textures_layout[2]{};
    WGPUPipelineLayout pipeline_layout[2]{};
    std::unique_ptr<GSTextureWGPU> dummy, dummy_depth;
    std::vector<u16> expansion_indices;
    std::string tfx_source;
    std::string convert_source;
    std::string merge_source, interlace_source;
    std::map<std::string, WGPURenderPipeline> pipelines;
    std::map<u8, WGPUShaderModule> vertex_shaders;
    std::map<std::pair<u64, u64>, WGPUShaderModule> fragment_shaders;
};
