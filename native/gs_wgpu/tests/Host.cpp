// SPDX-License-Identifier: GPL-3.0-or-later
// Test-only headless GS host. This does not implement any emulated CPU or GS raster logic.
#include "GS/GS.h"
#include "GS/GSCapture.h"
#include "GS/GSExtra.h"
#include "GS/Renderers/Common/GSRenderer.h"
#include "GS/Renderers/Metal/GSMetalCPPAccessible.h"
#include "Host.h"
#include "ImGui/FullscreenUI.h"
#include "ImGui/ImGuiManager.h"
#include "GSDumpReplayer.h"
#include "PerformanceMetrics.h"
#include "VMManager.h"
#include "Memory.h"
#include "imgui.h"
#ifdef _WIN32
#include "WindowsWrappedMemory.h"
#include "Host/AudioStream.h"
#include "SIO/Pad/Pad.h"
#include "USB/USB.h"
#include "common/HostSys.h"
#include "common/CrashHandler.h"
#include <functional>
#else
#include <sys/mman.h>
#include <unistd.h>
#endif
#include <cstdlib>
#include <cstdio>
#include <atomic>
#include <cstdarg>
#include "common/StringUtil.h"

Pcsx2Config::GSOptions GSConfig;
bool FMVstarted=false;
unsigned host_errors=0;
unsigned present_callbacks=0;
std::atomic<double> host_gpu_time{0};
static WindowInfo gs_window=[] {WindowInfo wi;wi.type=WindowInfo::Type::Surfaceless;wi.surface_width=640;wi.surface_height=480;wi.surface_scale=1;return wi;}();
void set_gs_window(void* view,unsigned width,unsigned height,float scale) {
    gs_window.type=WindowInfo::Type::MacOS;gs_window.window_handle=view;
    gs_window.surface_width=width;gs_window.surface_height=height;gs_window.surface_scale=scale;
}
[[noreturn]] static void unsupported(const char* name) { std::fprintf(stderr,"UNSUPPORTED_HOST_CALL: %s\n",name); std::abort(); }
GSRendererType GSGetCurrentRenderer() { return GSConfig.Renderer; }
bool GSIsHardwareRenderer() { return GSConfig.Renderer != GSRendererType::SW; }
std::string GetDefaultAdapter() { return {}; }
bool GSreopen(bool,bool,GSRendererType,std::optional<const Pcsx2Config::GSOptions*>) { unsupported("GSreopen"); }

#ifdef _WIN32
void* GSAllocateWrappedMemory(size_t size,size_t repeat) { return gswgpu::host_memory::allocate(size,repeat); }
void GSFreeWrappedMemory(void* base,size_t size,size_t repeat) {
    if (!gswgpu::host_memory::release(base,size,repeat)) unsupported("unbalanced VRAM free");
}
#else
// Same repeated-alias mapping contract as upstream GSAllocateWrappedMemory.
// Only the host backing file changes: use the probe's owned tmp/ instead of a global /GS.mem name.
static int vram_fd=-1;
void* GSAllocateWrappedMemory(size_t size,size_t repeat) {
    if(vram_fd!=-1 || !size || !repeat || size > SIZE_MAX/repeat) return nullptr;
    char name[]="tmp/gs-vram-XXXXXX";
    vram_fd=mkstemp(name);
    if(vram_fd<0) return nullptr;
    unlink(name);
    if(ftruncate(vram_fd,size*repeat)!=0) { close(vram_fd);vram_fd=-1;return nullptr; }
    void* base=mmap(nullptr,size*repeat,PROT_READ|PROT_WRITE,MAP_SHARED,vram_fd,0);
    if(base==MAP_FAILED) { close(vram_fd);vram_fd=-1;return nullptr; }
    for(size_t i=1;i<repeat;i++) {
        void* addr=static_cast<u8*>(base)+i*size;
        if(mmap(addr,size,PROT_READ|PROT_WRITE,MAP_SHARED|MAP_FIXED,vram_fd,0)!=addr) {
            munmap(base,size*repeat);close(vram_fd);vram_fd=-1;return nullptr;
        }
    }
    return base;
}
void GSFreeWrappedMemory(void* ptr,size_t size,size_t repeat) {
    if(vram_fd<0) unsupported("unbalanced VRAM free");
    munmap(ptr,size*repeat);close(vram_fd);vram_fd=-1;
}
#endif

namespace {
std::unique_ptr<SharedMemoryMappingArea> gs_code;
}
namespace SysMemory {
u8* GetCodePtr(size_t offset) {
    if(offset<HostMemoryMap::SWrecOffset || offset>HostMemoryMap::SWrecOffset+HostMemoryMap::SWrecSize) unsupported("non-GS code allocation");
    if(!gs_code) {
        gs_code=SharedMemoryMappingArea::Create(HostMemoryMap::SWrecSize,true);
        if(!gs_code || !gs_code->Map(nullptr,0,gs_code->BasePointer(),gs_code->GetSize(),PageAccess_Any())) unsupported("GS software helper allocation failed");
    }
    return gs_code->OffsetPointer(offset-HostMemoryMap::SWrecOffset);
}
}
void release_gs_host_memory() {
    if(gs_code) {gs_code->Unmap(gs_code->BasePointer(),gs_code->GetSize(),false);gs_code.reset();}
}
namespace Host {
bool IsPresentationAvailable() { return true; }
std::uint64_t PresentationEpoch() { return 1; }
std::optional<WindowInfo> AcquireRenderWindow(bool) {
    return gs_window;
}
void BeginPresentFrame() { present_callbacks++; }
void ReportErrorAsync(std::string_view title,std::string_view message) {
    host_errors++;std::fprintf(stderr,"HOST_ERROR: %.*s: %.*s\n",int(title.size()),title.data(),int(message.size()),message.data());
}
std::string_view TranslateToStringView(std::string_view,std::string_view message) { return message; }
void AddKeyedOSDMessage(std::string,std::string message,float) { std::fprintf(stderr,"OSD: %s\n",message.c_str()); }
void AddIconOSDMessage(std::string,const char*,std::string_view message,float) { std::fprintf(stderr,"OSD: %.*s\n",int(message.size()),message.data()); }
}
namespace ImGuiManager { void NewFrame() { ImGui::NewFrame(); } void RenderOSD() {} void SkipFrame() { ImGui::EndFrame();NewFrame(); } }
namespace FullscreenUI { void Render() {} }
namespace GSDumpReplayer { bool IsReplayingDump() { return false; } bool IsRunner() { return false; } void RenderUI() {} }
namespace VMManager { std::string GetDiscSerial() { return "SYNTHETIC-GS-WGPU"; } u32 GetDiscCRC() { return 0; } }
namespace GSCapture {
void EndCapture() {} bool IsCapturingVideo() { return false; }
bool DeliverVideoFrame(GSTexture*) { unsupported("video capture"); }
GSVector2i GetSize() { unsupported("capture size"); }
}
namespace PerformanceMetrics {
void OnGPUPresent(float milliseconds,u64,u64) {host_gpu_time.fetch_add(milliseconds);}
InternalFPSMethod GetInternalFPSMethod() { return InternalFPSMethod::None; }
void Update(bool,bool,bool) {}
}

// The software oracle is explicitly single-threaded. These linker services must remain unused.
namespace PerformanceMetrics {
void SetGSSWThreadCount(u32) { unsupported("threaded SW oracle metrics"); }
void SetGSSWThread(u32, Threading::ThreadHandle) { unsupported("threaded SW oracle metrics"); }
}
namespace VMManager::Internal {
const std::vector<u32>& GetSoftwareRendererProcessorList() { unsupported("threaded SW oracle affinity"); }
}

// Host-only diagnostics/OSD services used by the original Vulkan device.
namespace Host {
std::string TranslateToString(std::string_view, std::string_view message) { return std::string(message); }
void ReportFormattedErrorAsync(std::string_view title, const char* format, ...) {
    std::va_list arguments; va_start(arguments, format);
    const auto message = StringUtil::StdStringFromFormatV(format, arguments);
    va_end(arguments); ReportErrorAsync(title, message);
}
}
namespace ImGuiManager {
void WindowResized() {
    const auto& wi = g_gs_device->GetWindowInfo();
    ImGui::GetIO().DisplaySize = ImVec2(float(wi.surface_width), float(wi.surface_height));
}
}

#ifdef _WIN32
// COFF retains references from original application-only methods in these
// objects. This headless test host has defaults, no CPU scheduler and no
// optional application services. Unexpected requests stop the fixture.
namespace Host {
bool IsFullscreen() { return false; }
void SetFullscreen(bool) { unsupported("Host::SetFullscreen"); }
void RunOnCPUThread(std::function<void()>, bool) { unsupported("Host::RunOnCPUThread"); }
std::string GetStringSettingValue(const char*, const char*, const char* fallback) { return fallback; }
bool GetBaseBoolSettingValue(const char*, const char*, bool fallback) { return fallback; }
const char* TranslateToCString(std::string_view, std::string_view) { unsupported("Host::TranslateToCString"); }
}
namespace VMManager { std::string GetTitle(bool) { unsupported("VMManager::GetTitle"); } }
namespace GSCapture {
bool BeginCapture(float, GSVector2i, float, std::string) { unsupported("GSCapture::BeginCapture"); }
}
namespace CrashHandler { void WriteDumpForCaller() { unsupported("CrashHandler::WriteDumpForCaller"); } }
namespace PageFaultHandler {
HandlerResult HandlePageFault(void*, void*, bool) { return HandlerResult::ExecuteNextHandler; }
}
const char* AudioStream::GetBackendName(AudioBackend) { unsupported("AudioStream::GetBackendName"); }
std::optional<AudioBackend> AudioStream::ParseBackendName(const char*) { unsupported("AudioStream::ParseBackendName"); }
void AudioStreamParameters::LoadSave(SettingsWrapper&, const char*) { unsupported("AudioStreamParameters::LoadSave"); }
namespace USB {
std::string GetConfigSection(int) { unsupported("USB::GetConfigSection"); }
const char* DeviceTypeIndexToName(s32) { unsupported("USB::DeviceTypeIndexToName"); }
s32 DeviceTypeNameToIndex(std::string_view) { unsupported("USB::DeviceTypeNameToIndex"); }
}
namespace Pad {
std::string GetConfigSection(u32) { unsupported("Pad::GetConfigSection"); }
const ControllerInfo* GetControllerInfo(ControllerType) { unsupported("Pad::GetControllerInfo"); }
const ControllerInfo* GetControllerInfoByName(std::string_view) { unsupported("Pad::GetControllerInfoByName"); }
}
#endif
