// Original synthetic card data, public SIO2 transactions and real filesystem failures.
#include "iop/sio2.hpp"
#include "ps2/system.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#if defined(_WIN32)
#include <windows.h>
#elif defined(__unix__) || defined(__APPLE__)
#include <csignal>
#include <sys/resource.h>
#endif

namespace fs = std::filesystem;
namespace sio = ps2::iop::sio2;
namespace {
constexpr std::size_t page_bytes = 528, card_bytes = page_bytes * 0x4000;
unsigned saved = 0;

void require(bool passed, const char *message) {
    if (!passed) { std::fprintf(stderr, "[memory-card] FAIL: %s\n", message); std::exit(1); }
}

std::vector<unsigned char> transfer(std::vector<unsigned char> request, unsigned size) {
    sio::write(0x1F808268, 0xC);
    sio::write(0x1F808200, 2u | (static_cast<unsigned>(request.size()) << 8) | (size << 18));
    for (auto value : request) sio::write(0x1F808260, value);
    std::vector<unsigned char> reply(size);
    for (auto &value : reply) value = static_cast<unsigned char>(sio::read(0x1F808264));
    return reply;
}

void address(unsigned page, unsigned char command) {
    auto reply = transfer({0x81, command, static_cast<unsigned char>(page),
        static_cast<unsigned char>(page >> 8), 0, 0, 0}, 9);
    require(reply[7] == 0x2B && reply[8] == 0x55, "card address acknowledgement");
}

void write_page(unsigned page, unsigned char value) {
    address(page, 0x22);
    std::vector<unsigned char> request{0x81, 0x42, 128};
    request.insert(request.end(), 128, value);
    request.push_back(0); // XOR of an even number of identical bytes.
    auto reply = transfer(request, 134);
    require(reply[132] == 0x2B && reply[133] == 0x55, "card write acknowledgement");
}

void read_page(unsigned page, unsigned char value) {
    address(page, 0x23);
    auto reply = transfer({0x81, 0x43, 128}, 134);
    require(reply[3] == 0x2B && reply[133] == 0x55, "card read acknowledgement");
    for (unsigned i = 0; i < 128; ++i) require(reply[4 + i] == value, "reopened SIO2 payload");
}

std::vector<unsigned char> read_file(const fs::path &path) {
    std::ifstream input(path, std::ios::binary);
    require(bool(input), "open synthetic card");
    std::vector<unsigned char> data(static_cast<std::size_t>(fs::file_size(path)));
    input.read(reinterpret_cast<char *>(data.data()), static_cast<std::streamsize>(data.size()));
    require(bool(input), "read synthetic card completely");
    return data;
}

void create_card(const fs::path &path, std::size_t size = card_bytes) {
    const std::vector<unsigned char> data(size, 0xA5);
    std::ofstream output(path, std::ios::binary);
    output.write(reinterpret_cast<const char *>(data.data()), static_cast<std::streamsize>(data.size()));
    require(bool(output), "create original synthetic card");
}

void tick(unsigned count = 50) { for (unsigned i = 0; i < count; ++i) sio::flush_cards(); }

void expect_written(const fs::path &card, unsigned page, unsigned char value, unsigned char initial) {
    auto data = read_file(card);
    require(data.size() == card_bytes, "raw 528-byte-page card size");
    for (std::size_t i = 0; i < data.size(); ++i) {
        const bool written = i >= page * page_bytes && i < page * page_bytes + 128;
        require(data[i] == (written ? value : initial), "whole card contents preserved outside written payload");
    }
}
}

int main(int argc, char **argv) {
    require(argc == 3, "expected scenario and private directory");
    const std::string mode = argv[1];
    const fs::path dir = argv[2], card = dir / "Card d'Ação.ps2";
    fs::create_directories(dir);
    ps2::g_options.memcard_path = card.string();
    ps2::g_options.on_memcard_saved = [] { ++saved; };
    if (mode == "reopen") {
        sio::reset(); read_page(7, 0x3C);
        require(saved == 0, "read-only reopening does not rewrite card");
    } else if (mode == "truncated") {
        create_card(card, 64);
        const auto original = read_file(card);
        sio::reset();
        auto reply = transfer({0x81, 0x26}, 13);
        require(reply[2] == 0xFF, "unsupported/truncated card must not become a writable blank card");
        tick();
        require(read_file(card) == original && saved == 0, "rejected card preserved");
    } else {
        if (mode == "new") require(!fs::exists(card), "first commit starts without a card file");
        else create_card(card);
        if (mode == "hardlink") fs::create_hard_link(card, dir / "Original preserved.ps2");
        if (mode == "shutdown" || mode == "shutdown-failure") ps2::boot(0x100000, {"synthetic-card-test"});
        else sio::reset();
        write_page(7, 0x3C);
        if (mode == "new" || mode == "persist") {
            tick(49);
            require(saved == 0, "debounce before success callback");
            if (mode == "new") require(!fs::exists(card), "debounce before first file creation");
            else require(read_file(card)[7 * page_bytes] == 0xA5, "debounce before replacement");
            tick(1);
            require(saved == 1, "successful commit callback");
        } else if (mode == "retry") {
            const fs::path hidden = dir.string() + "-temporarily-unavailable";
            fs::rename(dir, hidden);
            tick();
            require(saved == 0, "no success callback after failed write");
            fs::rename(hidden, dir);
            tick();
            require(saved == 1, "failed write remains pending and retries");
        } else if (mode == "replace-failure") {
#if defined(_WIN32)
            const auto original = read_file(card);
            // Keep the directory writable but deny replacement of this file.
            const auto handle = CreateFileW(card.c_str(), GENERIC_READ,
                FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
            require(handle != INVALID_HANDLE_VALUE, "hold old card without FILE_SHARE_DELETE");
            tick();
            const bool intact = read_file(card) == original && saved == 0;
            require(CloseHandle(handle), "release replacement refusal");
            require(intact, "failed replacement preserves entire old card and callback count");
            for (const auto &entry : fs::directory_iterator(dir))
                require(entry.path() == card, "failed replacement removes only its owned temporary");
            tick();
            require(saved == 1, "failed replacement stays dirty and retries after recovery");
#else
            require(false, "replacement sharing case requires Windows");
#endif
        } else if (mode == "partial") {
#if defined(__unix__) || defined(__APPLE__)
            const auto original = read_file(card);
            rlimit before{};
            require(getrlimit(RLIMIT_FSIZE, &before) == 0, "read test-process file limit");
            rlimit limited = before; limited.rlim_cur = 4096;
            auto handler = std::signal(SIGXFSZ, SIG_IGN);
            require(setrlimit(RLIMIT_FSIZE, &limited) == 0, "apply test-process-only file limit");
            tick();
            const bool intact = read_file(card) == original;
            require(setrlimit(RLIMIT_FSIZE, &before) == 0, "restore test-process file limit");
            std::signal(SIGXFSZ, handler);
            require(intact && saved == 0, "partial write must preserve complete previous card");
            tick();
            require(saved == 1, "partial failure retries after recovery");
#else
            require(false, "partial-write case requires a POSIX host");
#endif
        } else if (mode == "hardlink") {
            tick();
            const auto original = read_file(dir / "Original preserved.ps2");
            for (auto byte : original) require(byte == 0xA5, "commit must not write through original hard link");
            require(saved == 1, "whole-file hard-link swap callback");
        } else if (mode == "shutdown-failure") {
            const fs::path hidden = dir.string() + "-temporarily-unavailable";
            fs::rename(dir, hidden);
            ps2::halt("window closed");
            const int result = ps2::run();
            const auto reason = ps2::halt_reason();
            fs::rename(hidden, dir);
            require(result != 0 && reason == "memory card write failed" && saved == 0,
                    "shutdown persistence failure must report failure and terminal reason");
            require(read_file(card)[7 * page_bytes] == 0xA5, "failed shutdown preserves previous save");
            std::fprintf(stderr, "[memory-card] shutdown-failure passed: reported failure and preserved old card\n");
            return 0;
        } else if (mode == "shutdown") {
            ps2::halt("window closed");
            require(ps2::run() == 0, "normal runtime shutdown");
            require(saved == 1, "shutdown commits data inside debounce interval");
        } else require(false, "unknown scenario");
        expect_written(card, 7, 0x3C, mode == "new" ? 0xFF : 0xA5);
        read_page(7, 0x3C);
    }
    std::fprintf(stderr, "[memory-card] %s passed: original synthetic card and real SIO2/filesystem\n", mode.c_str());
    return 0;
}
