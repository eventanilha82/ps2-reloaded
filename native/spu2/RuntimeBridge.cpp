// SPDX-License-Identifier: GPL-3.0-or-later
// Candidate replacement for the staged SPU2 boundary; no DSP algorithm here.
#include "Component.hpp"
#include "iop/spu2.hpp"
#include "iop/hw.hpp"
#include "iop/kernel.hpp"
#include "iop/iop.hpp"
#include "ps2/state.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <vector>
namespace ps2::iop::hw {
std::uint32_t& native_spu2_dma_register(unsigned, bool);
}
namespace ps2::iop::spu2 {
namespace {
namespace dsp = ps2_reloaded::spu2;
std::function<void(const std::int16_t*, std::size_t)> sink;
std::vector<std::int16_t> recording;
bool record = false, active = false, pending = false;
std::uint64_t pending_at = 0, generation = 0;
void schedule_next() {
    if (!active) return;
    const auto at = dsp::deadline();
    if (at <= kernel::now()) throw std::runtime_error("native SPU2 overdue event after advance");
    if (pending && pending_at <= at) return;
    if (generation == std::numeric_limits<std::uint64_t>::max())
        throw std::runtime_error("native SPU2 event generation exhausted");
    ++generation;
    pending_at = at;
    pending = true;
    kernel::schedule(at, kernel::Job{kernel::kJobSpuTick,
                     static_cast<std::uint32_t>(generation),
                     static_cast<std::uint32_t>(generation >> 32)});
}
void advance() {
    active = true;
    dsp::advance(kernel::now());
}
}
void reset() {
    kernel::register_job(kernel::kJobSpuTick, [](const kernel::Job& job) {
        const auto token = std::uint64_t{job.a} | (std::uint64_t{job.b} << 32);
        if (!pending || token != generation) return;
        pending = false;
        advance();
        schedule_next();
    });
    dsp::bind({
        [](std::uint32_t a) { return ps2::iop::ram_ptr(a); },
        hw::native_spu2_dma_register,
        [] { hw::raise_interrupt(9); },
        [](unsigned core) { hw::dma_done(core ? 7 : 4); },
        [](const std::int16_t* pcm, std::size_t frames) {
            if (record) recording.insert(recording.end(), pcm, pcm + frames * 2);
            if (sink) sink(pcm, frames);
        }
    });
    dsp::reset(0);
    record = std::getenv("PS2_DUMP_AUDIO") != nullptr;
    recording.clear();
    active = pending = false;
    pending_at = generation = 0;
}
std::uint16_t* ram() { return dsp::ram(); }
std::uint32_t read(std::uint32_t a, unsigned size) {
    advance();
    std::uint32_t value = dsp::read(a);
    if (size == 4) value |= std::uint32_t{dsp::read(a + 2)} << 16;
    schedule_next();
    return value;
}
void write(std::uint32_t a, std::uint32_t value, unsigned size) {
    advance();
    dsp::write(a, static_cast<std::uint16_t>(value));
    if (size == 4) dsp::write(a + 2, static_cast<std::uint16_t>(value >> 16));
    schedule_next();
}
void dma(int core, std::uint32_t madr, std::uint32_t words, bool to_spu, int channel) {
    if (core < 0 || core > 1 || channel != (core ? 7 : 4) ||
        words > std::numeric_limits<std::uint32_t>::max() / 2)
        throw std::runtime_error("invalid native SPU2 DMA request");
    advance();
    if (hw::native_spu2_dma_register(core, false) != madr)
        throw std::runtime_error("native SPU2 DMA source differs from hardware register");
    dsp::dma(core, words * 2, to_spu);
    schedule_next();
}
void stop_dma(int core) {
    advance();
    dsp::stop_dma(core);
    schedule_next();
}
void set_sink(std::function<void(const std::int16_t*, std::size_t)> value) {
    sink = std::move(value);
}
void finish() { dsp::flush_output(); }
const char* backend_name() { return "pcsx2"; }
void dump_voices() { dsp::dump_voices(); }
void dump_audio(const char* path) {
    auto* file = std::fopen(path, "wb");
    if (!file) return;
    const auto bytes = static_cast<std::uint32_t>(recording.size() * 2);
    const std::uint32_t header[]{0x46464952u, 36 + bytes, 0x45564157u,
        0x20746d66u, 16, 0x00020001u, 48000, 192000, 0x00100004u, 0x61746164u, bytes};
    std::fwrite(header, 4, std::size(header), file);
    std::fwrite(recording.data(), 2, recording.size(), file);
    std::fclose(file);
}
void state(ps2::state::Stream& stream) {
    stream.tag("spunat");
    std::uint32_t format = 1;
    stream.pod(format);
    if (format != 1) throw std::runtime_error("unsupported native SPU2 runtime state");
    auto bytes = stream.saving() ? dsp::save() : std::vector<std::uint8_t>{};
    stream.vec(bytes);
    if (stream.loading()) dsp::load(bytes);
    stream.pod(active);
    stream.pod(pending);
    stream.pod(pending_at);
    stream.pod(generation);
}
}
