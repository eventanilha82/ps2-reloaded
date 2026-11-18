# Experimental macOS component build; no guest CPU or game is linked.
cmake_minimum_required(VERSION 3.20...4.1)
project(ps2_reloaded_gs_component LANGUAGES C CXX OBJCXX)
if(NOT APPLE OR NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(arm64|aarch64)$")
    message(FATAL_ERROR "This component build is currently validated only on macOS ARM64")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OBJCXX_STANDARD 20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(PS2_RELOADED_GS_BACKEND "wgpu" CACHE STRING "GS backend selected by Rust")
foreach(input PS2_RELOADED_PCSX2_SOURCE PS2_RELOADED_GS_HELPERS PS2_RELOADED_GS_FRONTEND_SOURCE PS2_RELOADED_GS_FRONTEND_SHA256 PS2_RELOADED_GS_FRONTEND_INCLUDE PS2_RELOADED_GS_CACHE_HEADER_SHA256 PS2_RELOADED_GS_INPUT_REVISION)
    if(NOT DEFINED ${input})
        message(FATAL_ERROR "Run the runtime-bridge component build: missing ${input}")
    endif()
endforeach()

# Versions come from third_party/pins.toml through runtime-bridge.
find_package(PkgConfig REQUIRED)
foreach(package FREETYPE PNG JPEG ZSTD WEBP)
    if(NOT DEFINED PS2_GS_${package}_SPEC)
        message(FATAL_ERROR "Missing pinned package specification for ${package}")
    endif()
    pkg_check_modules(${package} REQUIRED IMPORTED_TARGET "${PS2_GS_${package}_SPEC}")
endforeach()
find_package(ZLIB REQUIRED)
file(WRITE "${CMAKE_BINARY_DIR}/dependency-files.txt" "${ZLIB_LIBRARIES}\n")
foreach(package FREETYPE PNG JPEG ZSTD WEBP)
    foreach(library IN LISTS ${package}_LINK_LIBRARIES)
        if(NOT IS_ABSOLUTE "${library}" OR NOT EXISTS "${library}")
            message(FATAL_ERROR "Cannot record the linked library ${library}")
        endif()
        file(APPEND "${CMAKE_BINARY_DIR}/dependency-files.txt" "${library}\n")
    endforeach()
endforeach()
set(FMT_DOC OFF CACHE BOOL "" FORCE)
set(FMT_TEST OFF CACHE BOOL "" FORCE)
set(CPUINFO_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
set(CPUINFO_BUILD_UNIT_TESTS OFF CACHE BOOL "" FORCE)
set(CPUINFO_BUILD_MOCK_TESTS OFF CACHE BOOL "" FORCE)
set(CPUINFO_BUILD_BENCHMARKS OFF CACHE BOOL "" FORCE)
add_subdirectory("${PS2_RELOADED_PCSX2_SOURCE}/3rdparty/fmt" fmt)
add_subdirectory("${PS2_RELOADED_PCSX2_SOURCE}/3rdparty/cpuinfo" cpuinfo)
add_subdirectory("${PS2_RELOADED_PCSX2_SOURCE}/3rdparty/vixl" vixl)
add_subdirectory("${PS2_RELOADED_PCSX2_SOURCE}/3rdparty/lzma" lzma)

include(Sources.cmake)
# Select the sole audited frontend from the verified active tree. Refuse a
# changed source list or derived file before compiling.
list(LENGTH gs_sources original_source_count)
list(REMOVE_ITEM gs_sources "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS/Renderers/HW/GSRendererHW.cpp")
list(LENGTH gs_sources remaining_source_count)
math(EXPR expected_source_count "${original_source_count} - 1")
if(NOT remaining_source_count EQUAL expected_source_count)
    message(FATAL_ERROR "GS frontend source list changed; re-audit upstream")
endif()
file(SHA256 "${PS2_RELOADED_GS_FRONTEND_SOURCE}" frontend_hash)
if(NOT frontend_hash STREQUAL PS2_RELOADED_GS_FRONTEND_SHA256)
    message(FATAL_ERROR "GS frontend override differs from its audited hash")
endif()
list(APPEND gs_sources "${PS2_RELOADED_GS_FRONTEND_SOURCE}")
set_source_files_properties("${PS2_RELOADED_GS_FRONTEND_SOURCE}" PROPERTIES
    COMPILE_DEFINITIONS "PS2_RELOADED_GS_FRONTEND_REVISION=\"${PS2_RELOADED_GS_FRONTEND_SHA256}\"")
add_library(ps2_reloaded_gs_core STATIC ${gs_sources} "${PS2_RELOADED_GS_HELPERS}")
file(SHA256 "${PS2_RELOADED_GS_FRONTEND_INCLUDE}/GS/Renderers/HW/GSTextureCache.h" cache_header_hash)
if(NOT PS2_RELOADED_GS_FRONTEND_INCLUDE STREQUAL "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2")
    message(FATAL_ERROR "GS headers must belong to the same verified active source tree")
endif()
if(NOT cache_header_hash STREQUAL PS2_RELOADED_GS_CACHE_HEADER_SHA256)
    message(FATAL_ERROR "GS cache header differs from its audited hash")
endif()
# All users, including quoted sibling includes and PCH, share the active tree.
# Runtime-bridge verifies its complete inventory before and after the build.
target_include_directories(ps2_reloaded_gs_core BEFORE PUBLIC "${PS2_RELOADED_GS_FRONTEND_INCLUDE}")
target_include_directories(ps2_reloaded_gs_core PUBLIC
    "${PS2_RELOADED_PCSX2_SOURCE}" "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2"
    "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/GS" "${PS2_RELOADED_PCSX2_SOURCE}/3rdparty/include"
    "${PS2_RELOADED_PCSX2_SOURCE}/3rdparty/imgui/include"
    "${PS2_RELOADED_PCSX2_SOURCE}/3rdparty/fast_float/include")
target_compile_definitions(ps2_reloaded_gs_core PUBLIC __POSIX__)
target_compile_options(ps2_reloaded_gs_core PRIVATE -fno-strict-aliasing -ffp-contract=off
    -Wno-deprecated-declarations -Wno-unknown-warning-option "$<$<COMPILE_LANGUAGE:OBJCXX>:-fno-objc-arc>")
target_precompile_headers(ps2_reloaded_gs_core PRIVATE "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/PrecompiledHeader.h")
target_link_libraries(ps2_reloaded_gs_core PUBLIC fmt::fmt cpuinfo vixl pcsx2-lzma
    PkgConfig::FREETYPE PkgConfig::PNG PkgConfig::JPEG PkgConfig::ZSTD PkgConfig::WEBP ZLIB::ZLIB
    "-framework AppKit" "-framework Metal" "-framework QuartzCore" "-framework IOKit")
set_source_files_properties("${PS2_RELOADED_PCSX2_SOURCE}/common/CocoaTools.mm"
    PROPERTIES SKIP_PRECOMPILE_HEADERS ON COMPILE_OPTIONS "-fobjc-arc")

if(PS2_RELOADED_GS_BACKEND STREQUAL "wgpu")
    foreach(input PS2_RELOADED_WGPU_ROOT PS2_RELOADED_GS_WGPU_RESOURCES)
        if(NOT DEFINED ${input})
            message(FATAL_ERROR "Missing GS/wgpu input: ${input}")
        endif()
    endforeach()
    add_library(ps2_reloaded_wgpu_native SHARED IMPORTED)
    set_target_properties(ps2_reloaded_wgpu_native PROPERTIES
        IMPORTED_LOCATION "${PS2_RELOADED_WGPU_ROOT}/lib/libwgpu_native.dylib"
        INTERFACE_INCLUDE_DIRECTORIES "${PS2_RELOADED_WGPU_ROOT}/include")
endif()
add_library(ps2_reloaded_gs_test_host STATIC ../tests/Host.cpp)
target_include_directories(ps2_reloaded_gs_test_host PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../..")
target_link_libraries(ps2_reloaded_gs_test_host PUBLIC ps2_reloaded_gs_core)
target_precompile_headers(ps2_reloaded_gs_test_host PRIVATE "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/PrecompiledHeader.h")
target_compile_options(ps2_reloaded_gs_test_host PRIVATE -fno-strict-aliasing -ffp-contract=off)
set(PS2_RELOADED_GS_WGPU_TESTS ON CACHE BOOL "Build component oracle" FORCE)
add_subdirectory(.. adapter)
# The command-line definition makes Ninja invalidate local objects on a content
# change even when a checkout/restore preserves old source timestamps.
foreach(target ps2_reloaded_gs_wgpu ps2_reloaded_gs_test_host ps2_reloaded_gs_wgpu_checks ps2_reloaded_gs_aot ps2_reloaded_gs_aot_checks ps2_reloaded_gs_native_checks)
    if(TARGET ${target})
        target_compile_definitions(${target} PRIVATE "PS2_RELOADED_GS_BUILD_REVISION=\"${PS2_RELOADED_GS_INPUT_REVISION}\"")
    endif()
endforeach()
if(TARGET ps2_reloaded_gs_wgpu_checks)
    target_link_options(ps2_reloaded_gs_wgpu_checks PRIVATE -Wl,-dead_strip)
endif()
if(TARGET ps2_reloaded_gs_aot_checks)
    target_link_options(ps2_reloaded_gs_aot_checks PRIVATE -Wl,-dead_strip)
endif()

# A game host imports these build-tree targets instead of copying include,
# dependency and compiler settings out of an earlier private build.
set(component_exports ps2_reloaded_gs_core fmt cpuinfo vixl pcsx2-lzma)
if(TARGET ps2_reloaded_gs_wgpu)
    list(APPEND component_exports ps2_reloaded_gs_wgpu)
endif()
if(TARGET ps2_reloaded_gs_aot)
    list(APPEND component_exports ps2_reloaded_gs_aot)
endif()
export(TARGETS ${component_exports} NAMESPACE PS2Reloaded::
    FILE "${CMAKE_BINARY_DIR}/GSComponentTargets.cmake")
