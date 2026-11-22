# Candidate DSP reuse in the existing native GS build context.
# Explicit checks plus opt-in game linkage selected by the Rust GS builder.
cmake_minimum_required(VERSION 3.20)
if(NOT TARGET PS2Reloaded::ps2_reloaded_gs_core OR NOT TARGET ps2runtime)
    message(FATAL_ERROR "SPU2 checks require the verified GS/AOT runtime build")
endif()
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/source.json" metadata)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/../gs_wgpu/source.json" gs_metadata)
string(JSON expected_commit GET "${metadata}" pcsx2_commit)
string(JSON gs_commit GET "${gs_metadata}" pcsx2_commit)
if(NOT expected_commit STREQUAL gs_commit)
    message(FATAL_ERROR "SPU2 and GS must use the same pinned original source")
endif()
string(JSON count LENGTH "${metadata}" files)
math(EXPR last "${count} - 1")
foreach(index RANGE 0 ${last})
    string(JSON name MEMBER "${metadata}" files ${index})
    string(JSON expected GET "${metadata}" files "${name}")
    file(SHA256 "${PS2_RELOADED_PCSX2_SOURCE}/${name}" actual)
    if(NOT actual STREQUAL expected)
        message(FATAL_ERROR "Original SPU2 input differs: ${name}")
    endif()
endforeach()
set(original "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/SPU2")
add_library(ps2_reloaded_spu2_component STATIC
    System.cpp DmaWrapper.cpp InputWrapper.cpp
    "${original}/Mixer.cpp" "${original}/ADSR.cpp" "${original}/Reverb.cpp"
    "${original}/ReverbResample.cpp" "${original}/RegTable.cpp")
target_compile_features(ps2_reloaded_spu2_component PUBLIC cxx_std_20)
target_include_directories(ps2_reloaded_spu2_component PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(ps2_reloaded_spu2_component PUBLIC PS2Reloaded::ps2_reloaded_gs_core)
add_library(ps2_reloaded_spu2_bridge STATIC RuntimeBridge.cpp HwWrapper.cpp)
target_include_directories(ps2_reloaded_spu2_bridge PRIVATE
    "${PS2_RELOADED_WEB_STAGE}/runtime/src")
target_link_libraries(ps2_reloaded_spu2_bridge PUBLIC ps2_reloaded_spu2_component ps2runtime)
foreach(target ps2_reloaded_spu2_component ps2_reloaded_spu2_bridge)
    if(WIN32)
        target_compile_options(${target} PRIVATE /clang:-fno-strict-aliasing /clang:-ffp-contract=off)
    else()
        target_compile_options(${target} PRIVATE -fno-strict-aliasing -ffp-contract=off)
    endif()
    target_precompile_headers(${target} PRIVATE
        "${PS2_RELOADED_PCSX2_SOURCE}/pcsx2/PrecompiledHeader.h")
endforeach()
add_executable(ps2_reloaded_spu2_routing_checks tests/routing.cpp)
add_executable(ps2_reloaded_spu2_state_checks tests/state.cpp)
add_executable(ps2_reloaded_iop_dma_irq_checks tests/irq.cpp)
add_executable(ps2_reloaded_spu2_eof_checks tests/eof.cpp)
foreach(target ps2_reloaded_spu2_routing_checks ps2_reloaded_spu2_state_checks
               ps2_reloaded_iop_dma_irq_checks ps2_reloaded_spu2_eof_checks)
    target_include_directories(${target} PRIVATE
        "${PS2_RELOADED_WEB_STAGE}/runtime/src" "${CMAKE_CURRENT_SOURCE_DIR}/tests"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../tests")
    target_link_libraries(${target} PRIVATE ps2_reloaded_spu2_bridge)
    if(APPLE)
        target_link_options(${target} PRIVATE -Wl,-dead_strip)
    elseif(WIN32)
        target_link_options(${target} PRIVATE /OPT:REF)
    else()
        target_link_options(${target} PRIVATE -Wl,--gc-sections)
    endif()
endforeach()
foreach(target ps2_reloaded_spu2_component ps2_reloaded_spu2_bridge
               ps2_reloaded_spu2_routing_checks ps2_reloaded_spu2_state_checks
               ps2_reloaded_iop_dma_irq_checks ps2_reloaded_spu2_eof_checks)
    target_compile_definitions(${target} PRIVATE
        "PS2_RELOADED_SPU2_BUILD_REVISION=\"${PS2_RELOADED_INPUT_REVISION}\"")
endforeach()
