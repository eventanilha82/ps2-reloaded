# GS/common source slice from the pinned PCSX2 build; no EE/VU/IOP execution.
set(gs_sources
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/GSClut.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/GSDrawingContext.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/GSDrawingEnvironment.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/GSDump.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/GSLocalMemory.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/GSLzma.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/GSPerfMon.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/GSPng.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/GSRingHeap.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/GSState.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/GSTables.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/GSUtil.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/GSVector.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/MultiISA.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/Common/GSDevice.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/Common/GSDirtyRect.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/Common/GSFunctionMap.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/Common/GSRenderer.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/Common/GSTexture.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/Common/GSVertexTrace.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/HW/GSHwHack.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/HW/GSRendererHW.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/HW/GSTextureCache.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/HW/GSTextureReplacementLoaders.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/HW/GSTextureReplacements.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/SW/GSTextureCacheSW.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/GSBlock.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/GSLocalMemoryMultiISA.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/GSXXH.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/Common/GSVertexTraceFMM.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/HW/GSRendererHWMultiISA.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/SW/GSDrawScanline.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/SW/GSRasterizer.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/SW/GSRendererSW.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/Pcsx2Config.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/AlignedMalloc.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/Assertions.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/Console.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/DynamicLibrary.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/Error.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/FileSystem.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/HostSys.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/Image.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/MemorySettingsInterface.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/Perf.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/ProgressCallback.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/ReadbackSpinManager.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/Semaphore.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/SettingsWrapper.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/SmallString.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/StringUtil.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/TextureDecompress.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/Timer.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/WindowInfo.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/Linux/LnxHostSys.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/3rdparty/imgui/src/imgui.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/3rdparty/imgui/src/imgui_draw.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/3rdparty/imgui/src/imgui_tables.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/3rdparty/imgui/src/imgui_widgets.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/3rdparty/imgui/src/imgui_freetype.cpp"
  "${PS2_RELOADED_PCSX2_SOURCE}/common/FastJmp.cpp"
)

if(WIN32)
    list(REMOVE_ITEM gs_sources "${PS2_RELOADED_PCSX2_SOURCE}/common/Linux/LnxHostSys.cpp")
endif()
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(arm64|aarch64)$")
    list(APPEND gs_sources
        "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/SW/GSDrawScanlineCodeGenerator.arm64.cpp"
        "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/SW/GSSetupPrimCodeGenerator.arm64.cpp")
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")
    list(APPEND gs_sources
        "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/SW/GSDrawScanlineCodeGenerator.all.cpp"
        "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/SW/GSSetupPrimCodeGenerator.all.cpp")
    foreach(emitter bmi fpu groups jmp legacy legacy_sse movs simd x86emitter)
        list(APPEND gs_sources "${PS2_RELOADED_PCSX2_SOURCE}/common/emitter/${emitter}.cpp")
    endforeach()
endif()
if(APPLE)
    list(APPEND gs_sources
        "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/Metal/GSDeviceMTL.mm"
        "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/Metal/GSMTLDeviceInfo.mm"
        "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/Metal/GSTextureMTL.mm"
        "${PS2_RELOADED_PCSX2_SOURCE}/common/CocoaTools.mm"
        "${PS2_RELOADED_PCSX2_SOURCE}/common/Darwin/DarwinThreads.cpp"
        "${PS2_RELOADED_PCSX2_SOURCE}/common/Darwin/DarwinMisc.cpp")
elseif(WIN32)
    list(APPEND gs_sources
        "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/SourceLog.cpp"
        "${PS2_RELOADED_PCSX2_SOURCE}/common/Windows/WinHostSys.cpp"
        "${PS2_RELOADED_PCSX2_SOURCE}/common/Windows/WinThreads.cpp"
        "${PS2_RELOADED_PCSX2_SOURCE}/common/Windows/WinMisc.cpp"
        "${PS2_RELOADED_PCSX2_SOURCE}/common/FastJmp.asm")
else()
    list(APPEND gs_sources
        "${PS2_RELOADED_PCSX2_SOURCE}/common/Linux/LnxThreads.cpp"
        "${PS2_RELOADED_PCSX2_SOURCE}/common/Linux/LnxMisc.cpp")
endif()
if(PS2_RELOADED_GS_BACKEND STREQUAL "vulkan")
    foreach(unit GSDeviceVK GSTextureVK vk_mem_alloc VKBuilders VKLoader VKShaderCache VKStreamBuffer VKSwapChain)
        list(APPEND gs_sources "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/Vulkan/${unit}.cpp")
    endforeach()
    list(APPEND gs_sources "${PS2_RELOADED_PCSX2_SOURCE}/common/MD5Digest.cpp")
endif()

if(PS2_RELOADED_GS_BACKEND STREQUAL "direct3d12")
    foreach(unit GSDevice12 GSTexture12 D3D12Builders D3D12DescriptorHeapManager D3D12ShaderCache D3D12StreamBuffer)
        list(APPEND gs_sources "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/DX12/${unit}.cpp")
    endforeach()
    list(APPEND gs_sources
        "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/DX11/D3D.cpp"
        "${PS2_RELOADED_PCSX2_SOURCE}/common/MD5Digest.cpp")
endif()
