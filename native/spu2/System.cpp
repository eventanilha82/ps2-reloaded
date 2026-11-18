// SPDX-License-Identifier: GPL-3.0-or-later
// Component boundary around unchanged original DSP/system/state bodies.
#include "Bus.hpp"
#include "SPU2/spu2sys.cpp"
#include "SPU2/spu2freeze.cpp"
#undef MADR
#undef TADR
#include <limits>
#include <map>
#include <stdexcept>
#include <type_traits>

alignas(16) psxRegisters psxRegs{};
psxCounter psxCounters[NUM_COUNTERS]{};
decltype(psxNextDeltaCounter) psxNextDeltaCounter{};
decltype(psxNextStartCounter) psxNextStartCounter{};
u64 lClocks = 0;
const StereoOut32 StereoOut32::Empty(0, 0);
namespace {
ps2_reloaded::spu2::Host host{};
std::array<std::int16_t, 64> output_batch{};
std::uint32_t output_frames = 0;
void complete(unsigned core) {
    auto& c = Cores[core];
    if (c.DmaMode) c.Regs.STATX |= 0x80;
    c.Regs.STATX &= ~0x400;
    c.TSA = c.ActiveTSA;
    host.dma_done(core);
}
template<class T> void append(std::vector<std::uint8_t>& data, const T& value) {
    static_assert(std::is_trivially_copyable_v<T>);
    const auto p = reinterpret_cast<const std::uint8_t*>(&value);
    data.insert(data.end(), p, p + sizeof(value));
}
template<class T> T take(std::span<const std::uint8_t>& data) {
    static_assert(std::is_trivially_copyable_v<T>);
    if (data.size() < sizeof(T)) throw std::runtime_error("truncated native SPU2 state");
    T value;
    std::memcpy(&value, data.data(), sizeof(T));
    data = data.subspan(sizeof(T));
    return value;
}
}
namespace ps2_reloaded::spu2 {
void flush_output() {
    if (!output_frames) return;
    host.output(output_batch.data(), output_frames);
    output_frames = 0;
}
}
void spu2Irq() { host.irq(); }
void spu2DMA4Irq() { complete(0); }
void spu2DMA7Irq() { complete(1); }
namespace SPU2 { bool IsRunningPSXMode() { return false; } }
void spu2Output(StereoOut32 out) {
    output_batch[output_frames * 2] = static_cast<s16>(clamp_mix(out.Left));
    output_batch[output_frames * 2 + 1] = static_cast<s16>(clamp_mix(out.Right));
    if (++output_frames == 32) {
        host.output(output_batch.data(), output_frames);
        output_frames = 0;
    }
}
namespace ps2_reloaded::spu2 {
void bind(Host callbacks) {
    if (!callbacks.memory || !callbacks.dma_register || !callbacks.irq ||
        !callbacks.dma_done || !callbacks.output)
        throw std::runtime_error("incomplete native SPU2 host bindings");
    host = callbacks;
}
std::uint8_t* bus_memory(std::uint32_t address) { return host.memory(address); }
std::uint32_t& bus_dma_register(unsigned core, bool end) {
    if (core > 1) throw std::runtime_error("invalid SPU2 core");
    return host.dma_register(core, end);
}
void reset(std::uint64_t now) {
    if (!host.memory) throw std::runtime_error("native SPU2 reset before bind");
    static_assert(std::is_trivially_copyable_v<V_Core>);
    std::memset(static_cast<void*>(Cores), 0, sizeof(Cores));
    std::memset(spu2regs, 0, sizeof(spu2regs));
    std::memset(_spu2mem, 0, sizeof(_spu2mem));
    std::memset(pcm_cache_data, 0, sizeof(pcm_cache_data));
    std::memset(_spu2mem + 0x2800, 7, 0x10);
    std::memset(_spu2mem + 0xe870, 7, 0x10);
    std::memset(&Spdif, 0, sizeof(Spdif));
    psxRegs = {};
    std::memset(psxCounters, 0, sizeof(psxCounters));
    psxNextStartCounter = now;
    psxNextDeltaCounter = std::numeric_limits<s32>::max();
    psxCounters[6].startCycle = now;
    psxCounters[6].deltaCycles = std::numeric_limits<s32>::max();
    psxRegs.cycle = lClocks = now;
    Cycles = OutPos = InputPos = 0;
    PlayMode = 0;
    has_to_call_irq_dma[0] = has_to_call_irq_dma[1] = false;
    output_batch.fill(0);
    output_frames = 0;
    spu2Mix = MULTI_ISA_SELECT(spu2Mix);
    ReverbDownsample = MULTI_ISA_SELECT(ReverbDownsample);
    ReverbUpsample = MULTI_ISA_SELECT(ReverbUpsample);
    Cores[0].Init(0);
    Cores[1].Init(1);
}
void advance(std::uint64_t now) {
    if (now < psxRegs.cycle) throw std::runtime_error("native SPU2 clock moved backwards");
    // Do not trigger the original large-gap sanity skip when activating late.
    while (now - psxRegs.cycle > 32 * 768) {
        psxRegs.cycle += 32 * 768;
        TimeUpdate(psxRegs.cycle);
    }
    psxRegs.cycle = now;
    TimeUpdate(now);
}
std::uint16_t* ram() { return reinterpret_cast<std::uint16_t*>(_spu2mem); }
std::uint16_t read(std::uint32_t address) {
    const auto offset = address & 0x7fe;
    return *regtable[offset >> 1];
}
void write(std::uint32_t address, std::uint16_t value) {
    SPU2_FastWrite(address, value);
}
void dma(unsigned core, std::uint32_t halfwords, bool to_spu) {
    if (core > 1) throw std::runtime_error("invalid SPU2 DMA core");
    const auto address = bus_dma_register(core, false) & 0x1fffff;
    // This first candidate refuses spans requiring mirrored host addresses;
    // live wrapped RAM mapping is not yet qualified. Never copy out of bounds.
    if (halfwords > (0x200000 - address) / 2)
        throw std::runtime_error("native SPU2 DMA needs unqualified wrapped IOP RAM span");
    auto* memory = reinterpret_cast<u16*>(bus_memory(address));
    if (to_spu) Cores[core].DoDMAwrite(memory, halfwords);
    else Cores[core].DoDMAread(memory, halfwords);
}
void stop_dma(unsigned core) {
    if (core > 1) throw std::runtime_error("invalid SPU2 DMA core");
    auto& c = Cores[core];
    c.DMAICounter = 0;
    c.ReadSize = c.InputDataLeft = c.InputDataTransferred = c.InputDataProgress = 0;
    c.AdmaInProgress = false;
    c.DMAPtr = c.DMARPtr = nullptr;
}
std::uint64_t deadline() {
    std::uint64_t next = lClocks + 768;
    for (const auto& c : Cores)
        if (c.DMAICounter > 0)
            next = std::min(next, c.LastClock + static_cast<u64>(c.DMAICounter));
    return next;
}
std::vector<std::uint8_t> save() {
    auto original = std::make_unique<SPU2Savestate::DataBlock>();
    std::memset(static_cast<void*>(original.get()), 0, sizeof(*original));
    if (SPU2Savestate::FreezeIt(*original) != 0)
        throw std::runtime_error("original SPU2 FreezeIt failed");
    // The decoder still consumes the current cached block after a load.
    // Retain only referenced lines and each voice's null/non-null relationship;
    // no host pointer or independently synthesized ADPCM value is stored.
    std::array<std::array<u32, 24>, 2> refs;
    std::map<u32, PcmCacheEntry> active_cache;
    const auto first = reinterpret_cast<std::uintptr_t>(pcm_cache_data[0].Sampledata);
    for (unsigned c = 0; c < 2; ++c)
        for (unsigned v = 0; v < 24; ++v) {
            const auto* pointer = Cores[c].Voices[v].SBuffer;
            refs[c][v] = 0xffffffff;
            if (pointer) {
                const auto address = reinterpret_cast<std::uintptr_t>(pointer);
                if (address < first || (address - first) % sizeof(PcmCacheEntry))
                    throw std::runtime_error("SPU2 decoder pointer is outside its cache");
                const auto index = (address - first) / sizeof(PcmCacheEntry);
                if (index >= pcm_BlockCount)
                    throw std::runtime_error("SPU2 decoder cache index exceeds its bound");
                refs[c][v] = static_cast<u32>(index);
                active_cache[static_cast<u32>(index)] = pcm_cache_data[index];
            }
            original->Cores[c].Voices[v].SBuffer = nullptr;
        }
    std::vector<std::uint8_t> data;
    append(data, std::uint32_t{0x31555053});
    append(data, std::uint32_t{2});
    append(data, std::uint32_t{sizeof(*original)});
    append(data, psxRegs.cycle);
    append(data, std::uint8_t{has_to_call_irq_dma[0]});
    append(data, std::uint8_t{has_to_call_irq_dma[1]});
    append(data, output_frames);
    append(data, output_batch);
    const auto bytes = reinterpret_cast<const std::uint8_t*>(original.get());
    data.insert(data.end(), bytes, bytes + sizeof(*original));
    append(data, refs);
    append(data, static_cast<std::uint32_t>(active_cache.size()));
    for (const auto& [index, entry] : active_cache) {
        append(data, index);
        append(data, static_cast<std::uint8_t>(entry.Validated));
        std::array<s16, pcm_DecodedSamplesPerBlock> samples;
        std::memcpy(samples.data(), entry.Sampledata, sizeof(entry.Sampledata));
        append(data, samples);
        append(data, entry.Prev1);
        append(data, entry.Prev2);
    }
    return data;
}
void load(std::span<const std::uint8_t> data) {
    const auto magic = take<std::uint32_t>(data);
    const auto version = take<std::uint32_t>(data);
    const auto size = take<std::uint32_t>(data);
    const auto clock = take<std::uint64_t>(data);
    const auto irq0 = take<std::uint8_t>(data), irq1 = take<std::uint8_t>(data);
    const auto pending_frames = take<std::uint32_t>(data);
    const auto pending_pcm = take<std::array<std::int16_t, 64>>(data);
    if (magic != 0x31555053 || version != 2 || size != sizeof(SPU2Savestate::DataBlock) ||
        data.size() < size || irq0 > 1 || irq1 > 1 || pending_frames >= 32)
        throw std::runtime_error("incompatible native SPU2 state");
    auto original = std::make_unique<SPU2Savestate::DataBlock>();
    std::memcpy(original.get(), data.data(), size);
    data = data.subspan(size);
    const auto refs = take<std::array<std::array<u32, 24>, 2>>(data);
    const auto cache_count = take<std::uint32_t>(data);
    if (cache_count > 48) throw std::runtime_error("too many active SPU2 cache lines");
    std::map<u32, PcmCacheEntry> active_cache;
    for (unsigned i = 0; i < cache_count; ++i) {
        const auto index = take<std::uint32_t>(data);
        const auto valid = take<std::uint8_t>(data);
        const auto samples = take<std::array<s16, pcm_DecodedSamplesPerBlock>>(data);
        const auto prev1 = take<s32>(data), prev2 = take<s32>(data);
        if (index >= pcm_BlockCount || valid > 1 || active_cache.contains(index))
            throw std::runtime_error("invalid active SPU2 cache entry");
        auto& entry = active_cache[index];
        entry.Validated = valid;
        std::memcpy(entry.Sampledata, samples.data(), sizeof(entry.Sampledata));
        entry.Prev1 = prev1;
        entry.Prev2 = prev2;
    }
    if (!data.empty()) throw std::runtime_error("unexpected native SPU2 state suffix");
    for (const auto& core : refs)
        for (const auto index : core)
            if (index != 0xffffffff && !active_cache.contains(index))
                throw std::runtime_error("SPU2 voice references an absent decoded block");
    if (original->spu2id != 0x1227521 || original->version != 0xe ||
        original->OutPos >= 512 || original->InputPos >= 512 || clock < original->lClocks)
        throw std::runtime_error("invalid original SPU2 state header");
    for (unsigned i = 0; i < 2; ++i) {
        const auto& c = original->Cores[i];
        const auto valid_pointer = [](const u16* p) {
            return p == reinterpret_cast<const u16*>(-1) ||
                   reinterpret_cast<std::uintptr_t>(p) <= 0x200000;
        };
        if (c.Index != i || !valid_pointer(c.DMAPtr) || !valid_pointer(c.DMARPtr))
            throw std::runtime_error("invalid original SPU2 DMA state");
        for (const auto& v : c.Voices)
            if (v.NextA >= 0x100000 || v.SBuffer)
                throw std::runtime_error("invalid original SPU2 voice state");
    }
    if (SPU2Savestate::ThawIt(*original) != 0)
        throw std::runtime_error("original SPU2 ThawIt failed");
    for (const auto& [index, entry] : active_cache) {
        pcm_cache_data[index].Validated = entry.Validated;
        std::memcpy(pcm_cache_data[index].Sampledata, entry.Sampledata, sizeof(entry.Sampledata));
        pcm_cache_data[index].Prev1 = entry.Prev1;
        pcm_cache_data[index].Prev2 = entry.Prev2;
    }
    for (unsigned c = 0; c < 2; ++c)
        for (unsigned v = 0; v < 24; ++v)
            Cores[c].Voices[v].SBuffer = refs[c][v] == 0xffffffff
                ? nullptr : pcm_cache_data[refs[c][v]].Sampledata;
    psxRegs.cycle = clock;
    has_to_call_irq_dma[0] = irq0;
    has_to_call_irq_dma[1] = irq1;
    output_frames = pending_frames;
    output_batch = pending_pcm;
}
void dump_voices() {
    for (const auto& c : Cores)
        for (unsigned i = 0; i < 24; ++i) {
            const auto& v = c.Voices[i];
            if (v.ADSR.Phase)
                std::fprintf(stderr, "[spu2-native] core %u voice %u ENVX=%d NextA=%05x\n",
                             c.Index, i, v.ADSR.Value, v.NextA);
        }
}
}
