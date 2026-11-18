#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>

namespace ee_pc_capture {
using Words = std::array<std::uint32_t, 171>;
inline bool write(const char* directory, std::uint32_t site, std::uint32_t raw_pc,
                  std::uint64_t frame, std::uint64_t cycle, std::uint64_t hit,
                  const Words& fields, const std::uint8_t* ram, std::size_t ram_bytes) {
    if (!directory) return false;
    const auto path = std::filesystem::path(directory);
    std::error_code ec;
    if (!std::filesystem::is_directory(path, ec) || ec) return false;
    if (std::filesystem::exists(path / "ee-pc.bin", ec) || ec) return false;
    if (std::filesystem::exists(path / "ee-memory.bin", ec) || ec) return false;
    std::ofstream out(path / "ee-pc.bin", std::ios::binary);
    std::ofstream mem(path / "ee-memory.bin", std::ios::binary);
    if (!out || !mem) return false;
    out.write("EEPCAP1\0", 8);
    auto put32 = [&](std::uint32_t value) {
        const char bytes[4] = {static_cast<char>(value), static_cast<char>(value >> 8),
                              static_cast<char>(value >> 16), static_cast<char>(value >> 24)};
        out.write(bytes, 4);
    };
    auto put64 = [&](std::uint64_t value) {
        put32(static_cast<std::uint32_t>(value));
        put32(static_cast<std::uint32_t>(value >> 32));
    };
    put32(1); put32(site); put32(raw_pc);
    put64(frame); put64(cycle); put64(hit);
    for (const auto word : fields) put32(word);
    mem.write(reinterpret_cast<const char*>(ram), ram_bytes);
    out.flush(); mem.flush();
    const bool good = out.good() && mem.good();
    out.close(); mem.close();
    return good && out.good() && mem.good();
}
}
