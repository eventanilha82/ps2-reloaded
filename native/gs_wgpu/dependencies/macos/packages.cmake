# SPDX-License-Identifier: GPL-3.0-or-later
# Rust verifies the complete packaged prefix before and after each build.
if(NOT APPLE OR NOT IS_DIRECTORY "${PS2_GS_MACOS_PREFIX}")
    message(FATAL_ERROR "A verified macOS GS dependency prefix is required")
endif()
if(NOT IS_DIRECTORY "${PS2_GS_MACOS_LIBRARY_DIRECTORY}")
    message(FATAL_ERROR "Verified relocated macOS GS libraries are required before linking")
endif()
# Discovery executes each newly linked host before final packaging.
list(APPEND CMAKE_BUILD_RPATH "${PS2_GS_MACOS_LIBRARY_DIRECTORY}")
# System zlib comes from the selected Apple SDK; all other GS dependencies
# below are explicit imports. No pkg-config or Homebrew search is performed.
list(APPEND CMAKE_IGNORE_PREFIX_PATH /opt/homebrew /usr/local)
find_package(ZLIB REQUIRED)
set(ps2_gs_macos_dependencies ZLIB::ZLIB)
set(ps2_gs_macos_imports "${ZLIB_LIBRARIES}\n")
foreach(name freetype.6 png16.16 jpeg.8 zstd.1 webp.7 sharpyuv.0 brotlidec.1 brotlicommon.1)
    set(library "${PS2_GS_MACOS_LIBRARY_DIRECTORY}/lib${name}.dylib")
    if(NOT EXISTS "${library}")
        message(FATAL_ERROR "Missing verified macOS GS library: ${name}")
    endif()
    add_library(PS2MacOS::${name} SHARED IMPORTED)
    set_target_properties(PS2MacOS::${name} PROPERTIES
        IMPORTED_LOCATION "${library}"
        INTERFACE_INCLUDE_DIRECTORIES "${PS2_GS_MACOS_PREFIX}/include;${PS2_GS_MACOS_PREFIX}/include/freetype2")
    list(APPEND ps2_gs_macos_dependencies PS2MacOS::${name})
    string(APPEND ps2_gs_macos_imports "${library}\n")
endforeach()
