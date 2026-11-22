// Stable EE-thread payloads; outer snapshot families keep their legacy readers.
#pragma once
#include <cstdint>

namespace ps2::state {
inline constexpr std::uint32_t kThreadFieldsFormat = 14;
#if defined(PS2_RELOADED_GS_HW)
#if defined(PS2_RELOADED_GS_METAL)
#if defined(PS2_RELOADED_SPU2_PCSX2)
inline constexpr std::uint32_t kCurrentFormat = 17, kPreviousFormat = 13;
#else
inline constexpr std::uint32_t kCurrentFormat = 16, kPreviousFormat = 12;
#endif
#elif defined(PS2_RELOADED_GS_D3D12)
#if !defined(__x86_64__) && !defined(_M_X64)
#error "unsupported D3D12 snapshot ABI"
#endif
#if defined(PS2_RELOADED_SPU2_PCSX2)
inline constexpr std::uint32_t kCurrentFormat = 23;
#else
inline constexpr std::uint32_t kCurrentFormat = 22;
#endif
inline constexpr std::uint32_t kPreviousFormat = kCurrentFormat;
#elif defined(PS2_RELOADED_GS_VULKAN)
#if defined(__x86_64__)
inline constexpr std::uint32_t kVulkanBaseFormat = 18;
#elif defined(__aarch64__)
inline constexpr std::uint32_t kVulkanBaseFormat = 20;
#else
#error "unsupported Vulkan snapshot ABI"
#endif
#if defined(PS2_RELOADED_SPU2_PCSX2)
inline constexpr std::uint32_t kCurrentFormat = kVulkanBaseFormat + 1;
#else
inline constexpr std::uint32_t kCurrentFormat = kVulkanBaseFormat;
#endif
inline constexpr std::uint32_t kPreviousFormat = kCurrentFormat;
#else
#if defined(PS2_RELOADED_SPU2_PCSX2)
#error "unsupported SPU2/state combination"
#endif
inline constexpr std::uint32_t kCurrentFormat = 15, kPreviousFormat = 11;
#endif
#else
#if defined(PS2_RELOADED_SPU2_PCSX2)
#error "unsupported SPU2/state combination"
#endif
inline constexpr std::uint32_t kCurrentFormat = 14, kPreviousFormat = 7;
#endif

inline constexpr bool accepts_format(std::uint32_t version) {
    if (version == kCurrentFormat) return true;
#if defined(PS2_RELOADED_GS_HW)
    if (version == kPreviousFormat) return true;
#if !defined(PS2_RELOADED_GS_METAL) && !defined(PS2_RELOADED_GS_VULKAN) && !defined(PS2_RELOADED_GS_D3D12)
    if (version == 10) return true;
#endif
    return false;
#else
    return version >= 2 && version <= kPreviousFormat;
#endif
}
} // namespace ps2::state
