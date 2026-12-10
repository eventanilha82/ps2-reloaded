// SPDX-License-Identifier: GPL-3.0-or-later
// Own end-to-end contracts for the candidate and the real IOP scheduler/hardware.
#include "Component.hpp"
#include "iop/spu2.hpp"
#include "iop/hw.hpp"
#include "iop/iop.hpp"
#include "iop/kernel.hpp"
#include "ps2/state.hpp"
#include "AutoDmaInputs.hpp"
#include "Core1Inputs.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <span>
#include <stdexcept>
#include <string_view>
#include <vector>
namespace io = ps2::iop;
namespace hw = ps2::iop::hw;
namespace spu = ps2::iop::spu2;
namespace dsp = ps2_reloaded::spu2;
namespace {
unsigned checks = 0;
void require(bool good, const char* message) {
    ++checks;
    if (!good) throw std::runtime_error(message);
}
void put(unsigned core, unsigned off, unsigned value) {
    hw::write(0x1f900000u + core * 0x400 + off, value, 2);
}
unsigned base(unsigned core) { return core ? 0x1f801500u : 0x1f8010c0u; }
void start(unsigned core, unsigned address, unsigned words, bool write) {
    hw::write(base(core), address, 4);
    hw::write(base(core) + 4, (1u << 16) | words, 4);
    hw::write(base(core) + 8, 0x01000000u | unsigned(write), 4);
}
void step(unsigned cycles) {
    io::run(std::uint64_t{cycles} * io::kClockDivider);
    // MMIO synchronization at the exact observed scheduler clock.
    (void)spu::read(0x1f90019a, 2);
    require(!io::kernel::current() && io::g_cpu.pc == 0, "guest CPU must remain stopped");
}
void setup(unsigned core, unsigned tsa, bool irq) {
    io::reset();
    // Enable the tested DMA IRQ so cancellation checks also detect stray delivery.
    hw::write(core ? 0x1f801574 : 0x1f8010f4, core ? 0x00810000 : 0x00900000, 4);
    std::memset(io::ram_ptr(0x80000), 0, 0x10000);
    put(core, 0x19a, irq ? 0x8060 : 0x8020);
    put(core, 0x19c, tsa >> 16);
    put(core, 0x19e, (tsa + 4) & 0xffff);
    put(core, 0x1a8, tsa >> 16);
    put(core, 0x1aa, tsa & 0xffff);
}
std::vector<std::uint8_t> state() {
    ps2::state::Writer writer;
    writer.set_version(12);
    io::state(writer);
    return std::move(writer.out);
}
void restore(const std::vector<std::uint8_t>& bytes) {
    class Reader final : public ps2::state::Stream {
    public:
        explicit Reader(std::span<const std::uint8_t> data) : Stream(false), data(data) {set_version(12);}
        void bytes(void* out, std::size_t count) override {
            if (data.size() < count) throw std::runtime_error("short own IOP state");
            std::memcpy(out, data.data(), count);
            data = data.subspan(count);
        }
        std::span<const std::uint8_t> data;
    } reader(bytes);
    io::state(reader);
    require(reader.data.empty(), "IOP state must be consumed exactly");
}
template<class T> void store(const std::filesystem::path& path, const T& data) {
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(data.data()), data.size() * sizeof(data[0]));
    require(bool(file), "own evidence write failed");
}
void check_reverb_restore(const std::filesystem::path& output, bool core1) {
    constexpr unsigned checkpoint_frames = 95;
    constexpr unsigned continuation_frames = 1025;
    constexpr unsigned sample_cycles = 768;
    constexpr unsigned final_cycles = (checkpoint_frames + continuation_frames) * sample_cycles;

    io::reset();
    auto* memory = spu::ram();
    memory[0x3000] = 0x0700;
    for (unsigned n = 1; n < 8; ++n) memory[0x3000 + n] = 0x1111;
    const auto cases = core1 ? std::span<const MixInput>(dsp::fixture::kCore1Cases)
                             : std::span<const MixInput>(dsp::fixture::kCases);
    const std::string_view name = core1 ? "core1-both-dry-wet" : "reverb-wet-only";
    const auto input = std::find_if(cases.begin(), cases.end(), [name](const auto& entry) { return name == entry.name; });
    require(input != cases.end(), "missing reverb input");
    const auto write = [](unsigned off, unsigned value) { hw::write(0x1f900000 + off, value, 2); };
    if (core1) {
        dsp::fixture::seed_core1_voice(memory);
        dsp::fixture::configure_core1(*input, write);
    } else {
        dsp::fixture::configure(*input, write);
    }

    std::vector<std::int16_t> pcm;
    spu::set_sink([&](const auto* samples, std::size_t frames) { pcm.insert(pcm.end(), samples, samples + frames * 2); });
    step(checkpoint_frames * sample_cycles);
    require(io::cycles() == checkpoint_frames * sample_cycles, "reverb checkpoint scheduler clock differs");
    require(pcm.size() == 64 * 2, "expected 31 PCM frames pending before checkpoint");
    const auto first_output_frame = pcm.size() / 2;
    const auto checkpoint = state();
    store(output / "reverb-checkpoint.state", checkpoint);

    pcm.clear();
    step(continuation_frames * sample_cycles);
    require(io::cycles() == final_cycles, "continuous reverb scheduler clock differs");
    const auto continuous = state();
    const auto pcm_continuous = pcm;
    io::reset();
    restore(checkpoint);
    pcm.clear();
    step(continuation_frames * sample_cycles);
    require(io::cycles() == final_cycles, "restored reverb scheduler clock differs");
    const auto resumed = state();
    spu::set_sink({});

    store(output / "reverb-continuous.state", continuous);
    store(output / "reverb-resumed.state", resumed);
    store(output / "pcm-continuous.pcm", pcm_continuous);
    store(output / "pcm-resumed.pcm", pcm);
    require(pcm_continuous.size() == 1056 * 2, "pending PCM was not flushed exactly");
    require(pcm_continuous == pcm, "post-restore reverb/PCM differs");
    require(continuous == resumed, "complete reverb IOP state differs after restore");
    std::printf("CASE reverb-partial-PCM-state core=%u input=%s checkpoint=%u pcm_range=[%zu,%zu) complete_IOP_and_PCM_equal=yes\n",
                unsigned(core1), input->name, checkpoint_frames, first_output_frame,
                first_output_frame + pcm_continuous.size() / 2);
}

int check_autodma(int argc, char** argv) {
    if (argc != 4 && argc != 5) return 2;
    const std::string_view unit(argv[2]), mode(argv[3]);
    const bool resumed = argc == 5;
    const bool change = mode == "change";
    if ((unit != "0" && unit != "1") || (!change && mode != "control") || (resumed && !change)) return 2;
    const unsigned core = unit == "1";
    const std::filesystem::path output(argv[1]);
    auto* data = io::ram_ptr(fixture::start);
    std::array<std::uint16_t, fixture::halfwords> samples;
    constexpr unsigned buffered_start = fixture::cut / 32 * 32;
    if (resumed) {
        io::reset();
        std::ifstream checkpoint(argv[4], std::ios::binary);
        require(bool(checkpoint), "AutoDMA checkpoint is absent");
        const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(checkpoint)), {});
        require(bytes.size() < 16 * 1024 * 1024, "AutoDMA checkpoint exceeds its bound");
        restore(bytes);
        require(io::cycles() == fixture::cut * fixture::ticks_per_sample, "wrong AutoDMA restore clock");
        require(hw::read(base(core) + 8, 4) & 0x01000000u, "AutoDMA inactive at restore");
    } else {
        setup(core, 0x4000, false);
        fixture::configure(core, [](unsigned reg, unsigned value) { hw::write(0x1F900000u + reg, value, 2); });
        fixture::seed(samples.data());
        std::memcpy(data, samples.data(), sizeof(samples));
        hw::write(base(core), fixture::start, 4);
        hw::write(base(core) + 4, (1u << 16) | (fixture::halfwords / 2), 4);
        hw::write(base(core) + 8, 0x01000201u, 4);
    }
    std::vector<std::int16_t> pcm;
    spu::set_sink([&](const auto* samples, std::size_t frames) { pcm.insert(pcm.end(), samples, samples + frames * 2); });
    std::vector<fixture::Observation> trace;
    for (unsigned frame = resumed ? fixture::cut : 0; frame < fixture::frames; ++frame) {
        if (change && frame == fixture::patch_frame) {
            std::memcpy(samples.data(), data, sizeof(samples));
            fixture::change(samples.data());
            std::memcpy(data, samples.data(), sizeof(samples));
        }
        step(fixture::ticks_per_sample);
        const bool active = hw::read(base(core) + 8, 4) & 0x01000000u;
        trace.push_back({frame + 1, hw::read(base(core), 4), hw::read(base(core) + 12, 4), active});
        if (change && !resumed && frame + 1 == fixture::cut) {
            require(active, "AutoDMA completed before the checkpoint");
            require(pcm.size() / 2 == buffered_start, "wrong PCM extent at the AutoDMA checkpoint");
            store(output / "checkpoint.state", state());
        }
    }
    spu::finish();
    spu::set_sink({});
    require(pcm.size() == (fixture::frames - (resumed ? buffered_start : 0)) * 2, "wrong AutoDMA PCM extent");
    require(io::cycles() == fixture::frames * fixture::ticks_per_sample, "wrong AutoDMA clock endpoint");
    require(!trace.back().back() && (hw::read(0x1f801070, 4) & 8), "AutoDMA completion IRQ absent");
    store(output / "mix.pcm", pcm);
    store(output / "trace.u32", trace);
    if (change) store(output / "final.state", state());
    std::printf("EXPLICIT_STOP: own live IOP AutoDMA complete core=%u samples=%zu cycles=%llu restored=%d\n",
                core, pcm.size() / 2, static_cast<unsigned long long>(io::cycles()), resumed);
    return 0;
}
}
int main(int argc, char** argv) {
    if (argc >= 2 && std::string_view(argv[1]) == "--autodma") return check_autodma(argc - 1, argv + 1);
    if (argc != 2 && argc != 4) return 2;
    const std::filesystem::path output(argv[1]);
    if (argc == 4) {
        io::reset();
        std::ifstream file(argv[2], std::ios::binary);
        const std::vector<std::uint8_t> checkpoint((std::istreambuf_iterator<char>(file)), {});
        require(bool(file) && checkpoint.size() < 16 * 1024 * 1024, "replay checkpoint");
        restore(checkpoint);
        std::vector<std::int16_t> pcm;
        spu::set_sink([&](const auto* data, std::size_t frames) {pcm.insert(pcm.end(), data, data + frames * 2);});
        step(static_cast<unsigned>(std::stoul(argv[3])));
        spu::set_sink({});
        store(output / "replayed.state", state());
        store(output / "replayed.pcm", pcm);
        std::puts("EXPLICIT_STOP: own fresh-process SPU2 state replay complete");
        return 0;
    }
    for (unsigned core = 0; core < 2; ++core) {
        setup(core, 0x4000, true);
        for (unsigned n = 0; n < 16; ++n) {
            const std::uint16_t value = 0x1230 + n;
            std::memcpy(io::ram_ptr(0x80000 + n * 2), &value, 2);
        }
        start(core, 0x80000, 8, true);
        for (unsigned n = 0; n < 16; ++n)
            require(spu::ram()[0x4000 + n] == 0x1230 + n, "initial original DMA write chunk");
        require(hw::read(base(core) + 12, 4) == 0x80020, "DMA end register must be live");
        step(383);
        require(hw::read(base(core) + 8, 4) & 0x01000000, "DMA write completed before its counter");
        require(!(hw::read(0x1f801070, 4) & (1u << 9)), "deferred SPU2 IRQ fired too early");
        step(1);
        require(!(hw::read(base(core) + 8, 4) & 0x01000000), "DMA write did not complete");
        require(hw::read(base(core), 4) == 0x80020, "DMA write MADR endpoint");
        require(hw::read(0x1f801070, 4) & (1u << 9), "SPU2 IRQ not delivered");
        std::printf("CASE dma-write-core%u deadline=384 live_registers=yes deferred_IRQ=yes\n", core);

        setup(core, 0x4000, false);
        for (unsigned n = 0; n < 16; ++n) spu::ram()[0x4000 + n] = 0x4560 + n;
        start(core, 0x81000, 8, false);
        step(383);
        require(io::read16(0x81000) == 0, "DMA read copied before its delay");
        spu::ram()[0x4005] ^= 0x0100; // Original read must observe live sample RAM.
        step(1);
        require(io::read16(0x8100a) == ((0x4560 + 5) ^ 0x0100), "DMA read used a frozen sample copy");
        require(hw::read(base(core) + 8, 4) & 0x01000000, "DMA read omitted final IRQ delay");
        step(24);
        require(!(hw::read(base(core) + 8, 4) & 0x01000000), "DMA read completion missing");
        require(hw::read(base(core), 4) == 0x81020, "DMA read MADR endpoint");
        std::printf("CASE dma-read-core%u deadline=408 live_sample_RAM=yes\n", core);
    }
    setup(0, 0x5000, false);
    for (unsigned n = 0; n < 1024; ++n) {
        const std::uint16_t value = 0x2000 + n;
        std::memcpy(io::ram_ptr(0x80000 + n * 2), &value, 2);
    }
    start(0, 0x80000, 512, true);
    require(spu::ram()[0x5000 + 300] == 0, "large DMA copied pending chunks immediately");
    const std::uint16_t changed = (0x2000 + 300) ^ 0x0200;
    std::memcpy(io::ram_ptr(0x80000 + 300 * 2), &changed, 2);
    step(24576);
    require(spu::ram()[0x5000 + 300] == changed, "pending DMA did not read live IOP RAM");
    require(!(hw::read(base(0) + 8, 4) & 0x01000000), "large DMA incomplete");
    std::puts("CASE large-write live_IOP_RAM=yes no_parallel_memory_copy=yes");

    setup(0, 0xffff8, false);
    for (unsigned n = 0; n < 16; ++n) {
        const std::uint16_t value = 0x6800 + n;
        std::memcpy(io::ram_ptr(0x80000 + n * 2), &value, 2);
    }
    start(0, 0x80000, 8, true);
    step(384);
    for (unsigned n = 0; n < 16; ++n)
        require(spu::ram()[(0xffff8 + n) & 0xfffff] == 0x6800 + n, "SPU2 RAM wrap differs");
    std::puts("CASE sample-RAM-wrap original_two_branch_copy=yes");

    setup(0, 0x5000, false);
    std::memset(io::ram_ptr(0x80000), 0x35, 2048);
    start(0, 0x80000, 512, true);
    step(1000);
    hw::write(base(0) + 8, 0, 4);
    step(30000);
    require(spu::ram()[0x5000 + 300] == 0, "stopped DMA continued copying");
    require(!(hw::read(0x1f801070, 4) & 8), "stopped DMA signaled completion");
    std::puts("CASE stopped-DMA pending_copy_and_completion_cancelled=yes");

    setup(0, 0x4000, true);
    std::memset(io::ram_ptr(0x80000), 0x47, 32);
    start(0, 0x80000, 8, true);
    step(383);
    const auto dma_checkpoint = state();
    store(output / "dma-checkpoint.state", dma_checkpoint);
    step(1000);
    const auto dma_continuous = state();
    io::reset();
    restore(dma_checkpoint);
    step(1000);
    const auto dma_resumed = state();
    store(output / "dma-continuous.state", dma_continuous);
    store(output / "dma-resumed.state", dma_resumed);
    require(dma_continuous == dma_resumed, "pending DMA/IRQ complete IOP state differs after restore");
    std::puts("CASE pending-DMA-state complete_IOP_bytes_equal=yes");

    check_reverb_restore(output, false);

    const auto intact = dsp::save();
    for (unsigned mode = 0; mode < 3; ++mode) {
        auto broken = intact;
        if (mode == 0) broken[0] ^= 1;
        if (mode == 1) broken[4] ^= 1;
        if (mode == 2) broken.pop_back();
        bool rejected = false;
        try {dsp::load(broken);} catch (const std::runtime_error&) {rejected = true;}
        require(rejected && dsp::save() == intact, "invalid DSP state changed the component");
    }
    std::puts("CASE malformed-component-state refused_without_mutation=yes");

    setup(0, 0x4000, false);
    bool refused = false;
    try {start(0, 0x1ffff0, 8, true);} catch (const std::runtime_error&) {refused = true;}
    require(refused, "unqualified wrapped IOP span was not refused");
    std::puts("CASE unqualified-IOP-wrap refused_not_accepted=yes");
    std::filesystem::create_directory(output / "core1");
    check_reverb_restore(output / "core1", true);
    require(!io::kernel::current() && io::g_cpu.pc == 0, "guest CPU executed");
    std::printf("EXPLICIT_STOP: own live-runtime DMA/state checks complete checks=%u\n", checks);
}
