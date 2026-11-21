// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "Sha256.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <limits>

// Opt-in diagnostics: hash ordered GS inputs without retaining packets.
// Disabled in normal execution; does not change GS data or guest clocks.
class CommandDigest final {
    struct Hash {
        CSha256 state{};
        Hash() {
            static const bool prepared = [] { Sha256Prepare(); return true; }();
            (void)prepared;
            Sha256_Init(&state);
        }
        void bytes(const void* data, size_t count) {
            auto* p = static_cast<const unsigned char*>(data);
            while (count) {
                const size_t n = std::min(count, size_t(std::numeric_limits<std::uint32_t>::max()));
                Sha256_Update(&state, p, n); p += n; count -= n;
            }
        }
        void word(std::uint64_t value) {
            unsigned char data[8];
            for (unsigned i = 0; i < 8; ++i) data[i] = static_cast<unsigned char>(value >> (i * 8));
            bytes(data, sizeof(data));
        }
        void hex(char (&out)[65]) const {
            auto copy = state; unsigned char digest[SHA256_DIGEST_SIZE];
            Sha256_Final(&copy, digest);
            static constexpr char digits[] = "0123456789abcdef";
            for (unsigned i = 0; i < sizeof(digest); ++i) { out[2*i] = digits[digest[i] >> 4]; out[2*i+1] = digits[digest[i] & 15]; }
            out[64] = 0;
        }
    } commands, readbacks;
    std::uint64_t transfers = 0, payload_bytes = 0, frames = 0;
public:
    CommandDigest() {
        static constexpr char c[] = "PS2Reloaded.GS.commands.v1", r[] = "PS2Reloaded.GS.readbacks.v1";
        commands.bytes(c, sizeof(c)-1); readbacks.bytes(r, sizeof(r)-1);
    }
    void reset(bool hard) { commands.word(1); commands.word(hard); }
    void gif_reset() { commands.word(2); }
    void transfer(int path, const std::uint8_t* data, std::uint32_t count) {
        commands.word(3); commands.word(path); commands.word(count);
        const size_t bytes = size_t(count) * 16; commands.bytes(data, bytes);
        ++transfers; payload_bytes += bytes;
    }
    template<class Registers> void frame(const Registers& r) {
        commands.word(4); commands.word(r.frame); commands.word(r.field);
        for (unsigned i = 0; i < 19; ++i) commands.word(r.values[i]);
        ++frames;
    }
    void fifo_request(std::uint32_t count) { commands.word(5); commands.word(count); }
    void fifo_result(const std::uint8_t* data, std::uint32_t count) {
        readbacks.word(count); readbacks.bytes(data, size_t(count) * 16);
    }
    void report() const {
        char c[65], r[65]; commands.hex(c); readbacks.hex(r);
        std::fprintf(stderr, "[GS-command-digest] commands_sha256=%s readbacks_sha256=%s transfers=%llu payload_bytes=%llu frames=%llu\n",
            c, r, static_cast<unsigned long long>(transfers), static_cast<unsigned long long>(payload_bytes), static_cast<unsigned long long>(frames));
    }
};
