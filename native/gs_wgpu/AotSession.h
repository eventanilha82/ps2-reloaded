// SPDX-License-Identifier: GPL-3.0-or-later
// Guest-independent boundary to the pinned GS frontend, not a CPU or renderer.
#pragma once

#include "GS/GS.h"
#include <array>
#include <memory>
#include <span>
#include <vector>

namespace gswgpu {
class Context;

class AotSession final
{
public:
    struct Frame {
        // PMODE through BGCOLOR, then CSR, IMR, BUSDIR and SIGLBLID.
        std::array<std::uint64_t, 19> registers{};
        std::uint64_t number = 0;
        std::uint32_t field = 0;
    };
    struct Statistics {
        std::uint64_t frames = 0, qwords = 0, primitives = 0;
    };

    // The caller owns Context, ImGui and GS host services. They must outlive
    // the session. Only one session/GS frontend can exist in this process.
    // Native Metal requires no WebGPU context; the wgpu build requires one.
    explicit AotSession(Context* context, RenderAPI native_api, unsigned scale);
    ~AotSession();
    AotSession(const AotSession&) = delete;
    AotSession& operator=(const AotSession&) = delete;

    void transfer(unsigned path, std::span<const std::uint8_t> bytes);
    void readFifo(std::span<std::uint8_t> bytes);
    void reset(bool hard);
    void resetGif();
    bool frame(const Frame& frame); // A duplicate frame number is a no-op.
    bool download(std::vector<std::uint32_t>& pixels, std::uint32_t& width, std::uint32_t& height);
    void wait();

    // The existing queue performs the synchronization around these calls.
    // Release drains the GS before making it available to another thread.
    void releaseOwner();
    void claimOwner();
    void close(); // Must run on the current owner before destroying Context.
    Statistics statistics() const;

    // Same-scale, pinned-frontend states. Validation precedes Defrost/mutation.
    // Format 2 includes native target-size history, MRU order and age; format 1
    // remains readable without that history. GPU pixels/interlace history and
    // pending primitive vertices are not included. Exact mid-primitive continuation
    // is not guaranteed; the fixture resumes GIF AD before its vertices.
    // Pending cached FIFO reads are refused because v9 omits their buffer.
    std::vector<std::uint8_t> save();
    void load(std::span<const std::uint8_t> snapshot);

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
}
