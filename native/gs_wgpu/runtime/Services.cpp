// SPDX-License-Identifier: GPL-3.0-or-later
// GS host services for the reused frontend. Unsupported optional UI/capture/SW services fail explicitly.
#include "Services.h"
#include "GS/GS.h"
#include "GS/GSCapture.h"
#include "GS/GSExtra.h"
#include "GS/Renderers/Common/GSRenderer.h"
#ifdef __APPLE__
#include "GS/Renderers/Metal/GSMetalCPPAccessible.h"
#endif
#include "common/StringUtil.h"
#include "ps2/system.hpp"
#include <cstdarg>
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
#else
#include <sys/mman.h>
#include <unistd.h>
#endif
#include <cstdlib>
#include <cstdio>
#include <atomic>
#include <filesystem>
#include <vector>
#include <fcntl.h>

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
bool set_gs_window(const ps2::WindowTarget& target) {
    WindowInfo wi;
    wi.surface_width = target.width; wi.surface_height = target.height; wi.surface_scale = 1.f;
#if defined(PS2_RELOADED_GS_VULKAN)
    wi.display_connection = target.display;
    if (target.kind == ps2::WindowTarget::X11 && target.display && target.window) {
        wi.type = WindowInfo::Type::X11;
        wi.window_handle = reinterpret_cast<void*>(static_cast<std::uintptr_t>(target.window));
    } else if (target.kind == ps2::WindowTarget::Wayland && target.display && target.surface) {
        wi.type = WindowInfo::Type::Wayland; wi.window_handle = target.surface;
    } else return false;
#else
    if (target.kind != ps2::WindowTarget::Metal || !target.surface) return false;
    wi.type = WindowInfo::Type::MacOS; wi.window_handle = target.surface;
#endif
    gs_window = wi; return true;
}
void resize_gs_window(unsigned width,unsigned height) {
    gs_window.surface_width=width;gs_window.surface_height=height;
}
[[noreturn]] static void unsupported(const char* name) { std::fprintf(stderr,"UNSUPPORTED_HOST_CALL: %s\n",name); throw std::runtime_error(name); }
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
// Only the host backing file changes: use a unique, unlinked file in the host temporary directory instead of global /GS.mem.
static int vram_fd=-1;
void* GSAllocateWrappedMemory(size_t size,size_t repeat) {
    if(vram_fd!=-1 || !size || !repeat || size > SIZE_MAX/repeat) return nullptr;
    const auto path=std::filesystem::temp_directory_path()/"ps2-reloaded-gs-XXXXXX";
    const auto text=path.string();std::vector<char> name(text.begin(),text.end());name.push_back(0);
    vram_fd=mkstemp(name.data());
    if(vram_fd<0) return nullptr;
    unlink(name.data());
    fcntl(vram_fd,F_SETFD,FD_CLOEXEC);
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
    if(offset<HostMemoryMap::SWrecOffset || offset>=HostMemoryMap::SWrecOffset+HostMemoryMap::SWrecSize) unsupported("non-GS code allocation");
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
namespace VMManager { std::string GetDiscSerial() { return {}; } u32 GetDiscCRC() { return 0; } }
namespace GSCapture {
void EndCapture() {} bool IsCapturingVideo() { return false; }
bool DeliverVideoFrame(GSTexture*) { unsupported("video capture"); }
GSVector2i GetSize() { unsupported("capture size"); }
}
namespace PerformanceMetrics {
void OnGPUPresent(float milliseconds,u64,u64) {host_gpu_time.fetch_add(milliseconds, std::memory_order_relaxed);}
InternalFPSMethod GetInternalFPSMethod() { return InternalFPSMethod::None; }
void Update(bool,bool,bool) {}
}

// This host runs hardware GS only; threaded software-renderer services are unavailable.
namespace PerformanceMetrics {
void SetGSSWThreadCount(u32) { unsupported("threaded software renderer metrics"); }
void SetGSSWThread(u32, Threading::ThreadHandle) { unsupported("threaded software renderer metrics"); }
}
namespace VMManager::Internal {
const std::vector<u32>& GetSoftwareRendererProcessorList() { unsupported("threaded software renderer affinity"); }
}

// Host diagnostics required by the original Vulkan device.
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
