// Explicit snapshot families and the introduction of persistent EE ACC history.
#pragma once
#include <cstdint>

namespace ps2::state {
inline constexpr std::uint32_t kThreadFieldsFormat = 14;
inline constexpr std::uint32_t kAccumulatorHistoryFormat = 24;
inline constexpr std::uint32_t kIpuFifoFormat = 44;
#if defined(PS2_RELOADED_GS_HW)
#if defined(PS2_RELOADED_GS_METAL)
#if defined(PS2_RELOADED_SPU2_PCSX2)
inline constexpr std::uint32_t kLegacyFormat = 17, kPreviousFormat = 13;
#else
inline constexpr std::uint32_t kLegacyFormat = 16, kPreviousFormat = 12;
#endif
#elif defined(PS2_RELOADED_GS_D3D12)
#if !defined(__x86_64__) && !defined(_M_X64)
#error "unsupported D3D12 snapshot ABI"
#endif
#if defined(PS2_RELOADED_SPU2_PCSX2)
inline constexpr std::uint32_t kLegacyFormat = 23;
#else
inline constexpr std::uint32_t kLegacyFormat = 22;
#endif
inline constexpr std::uint32_t kPreviousFormat = kLegacyFormat;
#elif defined(PS2_RELOADED_GS_VULKAN)
#if defined(__x86_64__)
inline constexpr std::uint32_t kVulkanBaseFormat = 18;
#elif defined(__aarch64__)
inline constexpr std::uint32_t kVulkanBaseFormat = 20;
#else
#error "unsupported Vulkan snapshot ABI"
#endif
#if defined(PS2_RELOADED_SPU2_PCSX2)
inline constexpr std::uint32_t kLegacyFormat = kVulkanBaseFormat + 1;
#else
inline constexpr std::uint32_t kLegacyFormat = kVulkanBaseFormat;
#endif
inline constexpr std::uint32_t kPreviousFormat = kLegacyFormat;
#else
#if defined(PS2_RELOADED_SPU2_PCSX2)
#error "unsupported SPU2/state combination"
#endif
inline constexpr std::uint32_t kLegacyFormat = 15, kPreviousFormat = 11;
#endif
#else
#if defined(PS2_RELOADED_SPU2_PCSX2)
#error "unsupported SPU2/state combination"
#endif
inline constexpr std::uint32_t kLegacyFormat = 14, kPreviousFormat = 7;
#endif
inline constexpr std::uint32_t kPreVblankPhaseFormat = kLegacyFormat + 10;
inline constexpr std::uint32_t kVblankPhaseFormat = kLegacyFormat + 20;
inline constexpr std::uint32_t kCurrentFormat = kLegacyFormat + 30;
inline constexpr bool accepts_format(std::uint32_t version) {
    if (version == kCurrentFormat || version == kVblankPhaseFormat || version == kPreVblankPhaseFormat ||
        version == kLegacyFormat) return true;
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
