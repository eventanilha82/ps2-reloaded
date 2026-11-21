// SPDX-License-Identifier: GPL-3.0-or-later
// Same Windows placeholder/file-view contract as the pinned GS.cpp allocator.
// This host adapter balances the mapping handle and every partial reservation.
#include "WindowsWrappedMemory.h"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <memoryapi.h>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <cstdint>

#ifdef PS2_RELOADED_WRAPPED_MEMORY_TEST
// Only the separate fault fixture replaces this one call; production uses Win32.
extern PVOID WINAPI ps2_test_map_view(HANDLE, HANDLE, PVOID, ULONG64, SIZE_T, ULONG,
    ULONG, MEM_EXTENDED_PARAMETER*, ULONG);
#define PS2_MAP_VIEW ps2_test_map_view
#else
#define PS2_MAP_VIEW MapViewOfFile3
#endif
namespace gswgpu::host_memory {
namespace {
[[noreturn]] void failed_cleanup(const char* operation) noexcept {
    std::fprintf(stderr, "GS_WRAPPED_MEMORY_CLEANUP_FAILED: %s error=%lu\n", operation, GetLastError());
    std::abort();
}
struct Mapping {
    HANDLE file = nullptr;
    unsigned char* base = nullptr;
    std::size_t size = 0, repeat = 0, mapped = 0, parts = 0;
    void reset() noexcept {
        for (std::size_t i = 0; i < mapped; ++i)
            if (!UnmapViewOfFile2(GetCurrentProcess(), base + i * size, MEM_PRESERVE_PLACEHOLDER))
                failed_cleanup("UnmapViewOfFile2");
        if (base) {
            if (parts > 1 && !VirtualFreeEx(GetCurrentProcess(), base, size * repeat,
                    MEM_RELEASE | MEM_COALESCE_PLACEHOLDERS))
                failed_cleanup("coalesce placeholders");
            if (!VirtualFreeEx(GetCurrentProcess(), base, 0, MEM_RELEASE))
                failed_cleanup("release reservation");
        }
        if (file && !CloseHandle(file)) failed_cleanup("CloseHandle");
        file = nullptr; base = nullptr; size = repeat = mapped = parts = 0;
    }
    ~Mapping() { reset(); }
} mapping;
}
void* allocate(std::size_t size, std::size_t repeat) noexcept {
    SYSTEM_INFO info{}; GetSystemInfo(&info);
    if (mapping.file || !size || !repeat || size > std::numeric_limits<std::size_t>::max() / repeat ||
            size % info.dwAllocationGranularity != 0) {
        SetLastError(ERROR_INVALID_PARAMETER); return nullptr;
    }
    mapping.file = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE,
        DWORD(std::uint64_t(size) >> 32), DWORD(size), nullptr);
    if (!mapping.file) return nullptr;
    mapping.size = size; mapping.repeat = repeat;
    mapping.base = static_cast<unsigned char*>(VirtualAlloc2(GetCurrentProcess(), nullptr, size * repeat,
        MEM_RESERVE | MEM_RESERVE_PLACEHOLDER, PAGE_NOACCESS, nullptr, 0));
    if (mapping.base) {
        mapping.parts = 1;
        for (std::size_t i = 0; i < repeat; ++i) {
            auto* address = mapping.base + i * size;
            if (i + 1 != repeat) {
                if (!VirtualFreeEx(GetCurrentProcess(), address, size, MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER)) break;
                ++mapping.parts;
            }
            if (PS2_MAP_VIEW(mapping.file, GetCurrentProcess(), address, 0, size,
                    MEM_REPLACE_PLACEHOLDER, PAGE_READWRITE, nullptr, 0) != address) break;
            ++mapping.mapped;
        }
        if (mapping.mapped == repeat) return mapping.base;
    }
    const DWORD error = GetLastError(); mapping.reset(); SetLastError(error); return nullptr;
}
bool release(void* base, std::size_t size, std::size_t repeat) noexcept {
    if (!mapping.base || base != mapping.base || size != mapping.size || repeat != mapping.repeat)
        return false;
    mapping.reset(); return true;
}
}
