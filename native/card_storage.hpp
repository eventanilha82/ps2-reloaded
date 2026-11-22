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
#if defined(_WIN32)
#include <filesystem>
#include <io.h>
#elif defined(__unix__) || defined(__APPLE__)
#include <unistd.h>
#endif

namespace ps2::iop::card_storage {
inline bool commit(const std::string &path, const std::uint8_t *data, std::size_t size) {
    static std::atomic<std::uint64_t> sequence{0};
    const auto clock = std::chrono::steady_clock::now().time_since_epoch().count();
    const std::string temporary = path + ".pending-" + std::to_string(clock) + "-" + std::to_string(sequence.fetch_add(1));
    // Exclusive creation never truncates a pre-existing file or follows its link.
#if defined(_WIN32)
    const auto destination = std::filesystem::u8path(path);
    const auto pending = std::filesystem::u8path(temporary);
    std::FILE *file = ::_wfopen(pending.c_str(), L"wbx");
#else
    std::FILE *file = std::fopen(temporary.c_str(), "wbx");
#endif
    if (!file) return false;
    int error = 0;
    const auto failed = [&] { return errno ? errno : EIO; };
    if (std::fwrite(data, 1, size, file) != size) error = failed();
    if (!error && std::fflush(file) != 0) error = failed();
#if defined(_WIN32)
    if (!error && ::_commit(::_fileno(file)) != 0) error = failed();
#elif defined(__unix__) || defined(__APPLE__)
    if (!error && ::fsync(::fileno(file)) != 0) error = failed();
#endif
    if (std::fclose(file) != 0 && !error) error = failed();
#if defined(_WIN32)
    if (!error) {
        // The Windows CRT rename refuses an existing destination. The MSVC
        // filesystem operation replaces it as one move; never delete it first.
        std::error_code replacement;
        std::filesystem::rename(pending, destination, replacement);
        if (replacement) error = EIO;
    }
#else
    if (!error && std::rename(temporary.c_str(), path.c_str()) != 0) error = failed();
#endif
    if (error) {
        // Only the exclusively created file above.
#if defined(_WIN32)
        ::_wremove(pending.c_str());
#else
        std::remove(temporary.c_str());
#endif
        errno = error;
        return false;
    }
    return true;
}
} // namespace ps2::iop::card_storage
