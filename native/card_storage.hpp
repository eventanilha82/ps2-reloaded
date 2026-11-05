// Runtime-side whole-file commit, following the SDK fsx swap contract.
// Keep the old card intact until a complete new file has been closed.
#pragma once
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#if defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#endif

namespace ps2::iop::card_storage {
inline bool commit(const std::string &path, const std::uint8_t *data, std::size_t size) {
    static std::atomic<std::uint64_t> sequence{0};
    const auto clock = std::chrono::steady_clock::now().time_since_epoch().count();
    const std::string temporary = path + ".pending-" + std::to_string(clock) + "-" + std::to_string(sequence.fetch_add(1));
    // Exclusive creation never truncates a pre-existing file or follows its link.
    std::FILE *file = std::fopen(temporary.c_str(), "wbx");
    if (!file) return false;
    int error = 0;
    const auto failed = [&] { return errno ? errno : EIO; };
    if (std::fwrite(data, 1, size, file) != size) error = failed();
    if (!error && std::fflush(file) != 0) error = failed();
#if defined(__unix__) || defined(__APPLE__)
    if (!error && ::fsync(::fileno(file)) != 0) error = failed();
#endif
    if (std::fclose(file) != 0 && !error) error = failed();
    if (!error && std::rename(temporary.c_str(), path.c_str()) != 0) error = failed();
    if (error) {
        std::remove(temporary.c_str()); // Only the exclusively created file above.
        errno = error;
        return false;
    }
    return true;
}
} // namespace ps2::iop::card_storage
