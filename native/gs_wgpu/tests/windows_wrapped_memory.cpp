// SPDX-License-Identifier: GPL-3.0-or-later
// Native Windows kernel aliases, handles and partial-map rollback; no GS/GPU.
#include "WindowsWrappedMemory.h"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <memoryapi.h>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <initializer_list>
#include <stdexcept>
namespace {
unsigned map_calls = 0, fail_at = 0, checks = 0;
void* reserved_base = nullptr;
constexpr std::size_t bytes = 4u << 20, repeats = 4;
void require(bool okay, const char* message) {
    ++checks; if (!okay) throw std::runtime_error(message);
}
DWORD handles() { DWORD count = 0; require(GetProcessHandleCount(GetCurrentProcess(), &count) != 0, "handle query"); return count; }
void freed(void* base) {
    const auto begin = reinterpret_cast<std::uintptr_t>(base), end = begin + bytes * repeats;
    for (auto address = begin; address < end;) {
        MEMORY_BASIC_INFORMATION info{};
        require(VirtualQuery(reinterpret_cast<void*>(address), &info, sizeof(info)) == sizeof(info) &&
            info.State == MEM_FREE, "all reserved addresses released");
        const auto next = reinterpret_cast<std::uintptr_t>(info.BaseAddress) + info.RegionSize;
        require(next > address, "memory query progress"); address = next;
    }
}
void roundtrip() {
    map_calls = 0; reserved_base = nullptr;
    auto* base = static_cast<volatile std::uint32_t*>(gswgpu::host_memory::allocate(bytes, repeats));
    require(base && map_calls == repeats && reserved_base == const_cast<std::uint32_t*>(base), "four real aliases mapped");
    const auto count = bytes / sizeof(std::uint32_t);
    for (std::size_t i = 0; i < count; ++i) base[i] = std::uint32_t(i * 2654435761u) ^ 0x5a33cc18u;
    bool same = true;
    for (std::size_t alias = 1; alias < repeats; ++alias)
        for (std::size_t i = 0; i < count; ++i)
            if (base[alias * count + i] != (std::uint32_t(i * 2654435761u) ^ 0x5a33cc18u)) same = false;
    require(same, "all four MiB agree through every alias");
    base[3 * count] = 0x12345678; base[2 * count - 1] = 0xabcdef01;
    require(base[0] == 0x12345678 && base[count - 1] == 0xabcdef01, "writes through later aliases are visible");
    require(gswgpu::host_memory::allocate(bytes, repeats) == nullptr, "second live allocation refused");
    require(!gswgpu::host_memory::release(const_cast<std::uint32_t*>(base), bytes * 2, repeats), "wrong free dimensions refused");
    require(base[0] == 0x12345678, "refusal preserves allocation");
    void* address = const_cast<std::uint32_t*>(base);
    require(gswgpu::host_memory::release(address, bytes, repeats), "balanced release"); freed(address);
}
}
PVOID WINAPI ps2_test_map_view(HANDLE file, HANDLE process, PVOID base, ULONG64 offset, SIZE_T size,
    ULONG allocation, ULONG protection, MEM_EXTENDED_PARAMETER* parameters, ULONG count)
{
    ++map_calls; if (map_calls == 1) reserved_base = base;
    if (map_calls == fail_at) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); return nullptr; }
    return MapViewOfFile3(file, process, base, offset, size, allocation, protection, parameters, count);
}
int main() {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    try {
        roundtrip(); // Warm up CRT/OS discovery before measuring handle lifetime.
        const DWORD before = handles();
        for (unsigned failure = 1; failure <= repeats; ++failure) {
            map_calls = 0; fail_at = failure; reserved_base = nullptr;
            require(gswgpu::host_memory::allocate(bytes, repeats) == nullptr && map_calls == failure,
                "injected map failure reported");
            require(reserved_base != nullptr, "failure occurred after real reservation");
            freed(reserved_base); require(handles() == before, "failed allocation releases its mapping handle");
            fail_at = 0; roundtrip(); require(handles() == before, "reuse after rollback releases handles");
        }
        SYSTEM_INFO info{}; GetSystemInfo(&info); map_calls = 0;
        for (const auto size : {std::size_t(0), std::size_t(info.dwAllocationGranularity + 1), std::numeric_limits<std::size_t>::max()})
            require(gswgpu::host_memory::allocate(size, repeats) == nullptr, "invalid sizes refused");
        require(gswgpu::host_memory::allocate(bytes, 0) == nullptr && map_calls == 0, "invalid repeat refused before mapping");
        for (unsigned i = 0; i < 64; ++i) { roundtrip(); require(handles() == before, "repeated allocations preserve handle count"); }
        require(!gswgpu::host_memory::release(nullptr, bytes, repeats), "unbalanced free refused");
        std::printf("WINDOWS_WRAPPED_MEMORY_CHECK {\"passed\":true,\"checks\":%u,\"bytes\":4194304,\"aliases\":4,\"map_failure_positions\":4,\"repeated_cycles\":64,\"handle_count_preserved\":true,\"all_reservations_released\":true,\"GS_or_guest_CPU_started\":false}\n", checks);
        return 0;
    } catch (const std::exception& error) { std::fprintf(stderr, "WRAPPED_MEMORY_FAILED: %s\n", error.what()); return 1; }
}
