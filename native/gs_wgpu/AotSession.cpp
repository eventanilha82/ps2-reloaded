// SPDX-License-Identifier: GPL-3.0-or-later
#include "AotSession.h"
#ifdef PS2_RELOADED_GS_NATIVE
#include "NativeDevice.h"
#include "TargetState.h"
#include "PrimitiveState.h"
#else
#include "GSDeviceWGPU.h"
#endif
#include "GS/GSRegs.h"
#include "GS/GSXXH.h"
#include "GS/Renderers/HW/GSRendererHW.h"
#include "GS/Renderers/HW/GSTextureCache.h"
#include "GS/Renderers/HW/GSTextureReplacements.h"
#include "GS/Renderers/SW/GSVertexSW.h"
#include "cpuinfo.h"
#include "imgui.h"
#include <bit>
#include <cstring>
#include <limits>
#include <mutex>
#include <set>

namespace gswgpu {
namespace {
constexpr std::array<unsigned, 19> offsets{
    0, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x80, 0x90,
    0xa0, 0xb0, 0xc0, 0xd0, 0xe0, 0x1000, 0x1010, 0x1040, 0x1080};
#ifdef PS2_RELOADED_GS_NATIVE
#ifdef PS2_RELOADED_GS_METAL
constexpr std::array<std::uint8_t, 8> magic{'P', 'S', '2', 'M', 'T', 'L', '0', '1'};
#elif defined(PS2_RELOADED_GS_D3D12)
constexpr std::array<std::uint8_t, 8> magic{'P', 'S', '2', 'D', '1', '2', '0', '1'};
#else
constexpr std::array<std::uint8_t, 8> magic{'P', 'S', '2', 'V', 'U', 'L', '0', '1'};
#endif
#else
constexpr std::array<std::uint8_t, 8> magic{'P', 'S', '2', 'G', 'S', 'A', '0', '1'};
#endif
constexpr std::size_t headerBytes = 260, checksumBytes = 8, maxStateBytes = 16u << 20;
constexpr std::size_t maxTargetSizes = 65534, targetSizeBytes = 16;
using TargetSizeHistory = std::vector<GSTextureCache::TargetHeightElem>;
constexpr std::string_view sourceRevision = PS2_RELOADED_GS_UPSTREAM_REVISION;
constexpr std::uint32_t coreVersion = PS2_RELOADED_GS_STATE_VERSION;
static_assert(sourceRevision.size() == 40);
std::mutex frontendMutex;
const AotSession* activeSession = nullptr;

void put(std::vector<std::uint8_t>& output, std::uint64_t value, unsigned bytes)
{
    for (unsigned i = 0; i < bytes; ++i) output.push_back(std::uint8_t(value >> (i * 8)));
}
class Input {
public:
    explicit Input(std::span<const std::uint8_t> data) : data(data) {}
    std::uint64_t get(unsigned count) {
        const auto bytes = take(count); std::uint64_t value = 0;
        for (unsigned i = 0; i < count; ++i) value |= std::uint64_t(bytes[i]) << (i * 8);
        return value;
    }
    std::span<const std::uint8_t> take(std::size_t size) {
        if (size > data.size()) throw std::invalid_argument("GS state is truncated");
        auto result = data.first(size); data = data.subspan(size); return result;
    }
private:
    std::span<const std::uint8_t> data;
};
std::uint32_t qwords(std::size_t bytes)
{
    if (bytes % 16 || bytes / 16 > std::numeric_limits<std::uint32_t>::max())
        throw std::invalid_argument("GS transfer must contain whole 16-byte qwords");
    return std::uint32_t(bytes / 16);
}
void validateTransferBuffer(std::span<const std::uint8_t> raw)
{
    // Pinned Freeze v9 writes total/start/end/write immediately before VRAM,
    // four GIF tag/cursor pairs and Q. It does not write the FIFO cache itself.
    static_assert(coreVersion == 9 && sizeof(int) == 4 && sizeof(bool) == 1 && sizeof(float) == 4);
    static_assert(sizeof(GIFTag) == 16 && sizeof(decltype(GIFPath::reg)) == 4);
    static_assert(std::endian::native == std::endian::little);
    constexpr std::size_t suffix = GSLocalMemory::m_vmsize + 4 * (sizeof(GIFTag) + sizeof(decltype(GIFPath::reg))) + sizeof(float);
    constexpr std::size_t cursorBytes = 3 * sizeof(int) + sizeof(bool);
    if (raw.size() < suffix + cursorBytes) throw std::invalid_argument("GS state cursor layout mismatch");
    Input input(raw.subspan(raw.size() - suffix - cursorBytes, cursorBytes));
    const auto total = input.get(4), start = input.get(4), end = input.get(4), write = input.get(1);
    if (total > GSLocalMemory::m_vmsize || start > end || end > total || write > 1)
        throw std::invalid_argument("GS state transfer cursor is invalid");
    if (!write && end < total)
        throw std::invalid_argument("GS state has a pending FIFO cache omitted by Freeze v9");
}
void validateTargetSizes(const TargetSizeHistory& history)
{
    if (history.size() > maxTargetSizes) throw std::invalid_argument("GS target-size history exceeds its bound");
    std::set<std::uint32_t> keys;
    for (const auto& entry : history) {
        if ((entry.bits & 0xfc000000u) || entry.width < 0 || entry.width > 16384 ||
            entry.height < 0 || entry.height > 16384 || entry.age > 120 || !keys.insert(entry.bits).second)
            throw std::invalid_argument("GS target-size history is invalid");
    }
}
}

struct AotSession::Impl {
    mutable std::mutex mutex;
    std::thread::id owner = std::this_thread::get_id();
    ImGuiContext* imgui = ImGui::GetCurrentContext();
    Pcsx2Config::GSOptions oldConfig = GSConfig;
    alignas(16) GSPrivRegSet registers{};
    Statistics counts;
    unsigned scale;
    std::uint64_t lastFrame = 0;
    std::uint32_t field = 0;
    bool live = false, hasFrame = false;
    double priorPrimitives = 0;
    struct alignas(16) TransferWord { std::array<std::uint8_t, 16> bytes; };
    static_assert(sizeof(TransferWord) == 16 && alignof(TransferWord) == 16);
    std::vector<TransferWord> transferWords;

    explicit Impl(unsigned scale) : scale(scale) {}
    void requireOwner() const {
        if (!live || owner != std::this_thread::get_id())
            throw std::logic_error("GS session accessed outside its owner thread");
        if (ImGui::GetCurrentContext() != imgui)
            throw std::logic_error("GS session host ImGui context changed");
    }
    void deviceFlush() {
#ifdef PS2_RELOADED_GS_NATIVE
        native_device::flush();
#else
        static_cast<GSDeviceWGPU*>(g_gs_device.get())->Flush();
#endif
    }
    void deviceWait() {
#ifdef PS2_RELOADED_GS_NATIVE
        native_device::wait();
#else
        static_cast<GSDeviceWGPU*>(g_gs_device.get())->Wait();
#endif
    }
    void countPrimitives() {
        const double now = g_perfmon.GetCounter(GSPerfMon::Prim);
        counts.primitives += std::uint64_t(now >= priorPrimitives ? now - priorPrimitives : now);
        priorPrimitives = now;
    }
    void wait() { g_gs_renderer->Flush(GSState::SAVESTATE); countPrimitives(); deviceWait(); }
    void copyRegisters(const std::array<std::uint64_t, 19>& values) {
        auto* base = reinterpret_cast<std::uint8_t*>(&registers);
        for (unsigned i = 0; i < offsets.size(); ++i) std::memcpy(base + offsets[i], &values[i], 8);
    }
    std::array<std::uint64_t, 19> registerValues() const {
        std::array<std::uint64_t, 19> values{};
        const auto* base = reinterpret_cast<const std::uint8_t*>(&registers);
        for (unsigned i = 0; i < offsets.size(); ++i) std::memcpy(&values[i], base + offsets[i], 8);
        return values;
    }
    void destroy() {
        if (g_gs_renderer) { GSTextureReplacements::Shutdown(); g_gs_renderer->Destroy(); g_gs_renderer.reset(); }
        if (g_gs_device) { g_gs_device->Destroy(); g_gs_device.reset(); }
        GSConfig = oldConfig; live = false;
    }
};

AotSession::AotSession(Context* context, RenderAPI native_api, unsigned scale)
{
    // Claim before reading any GS/ImGui global or constructing the GS device.
    const std::lock_guard frontend(frontendMutex);
    if (scale < 1 || scale > 8) throw std::invalid_argument("GS session scale must be 1..8");
    if (activeSession || g_gs_device || g_gs_renderer) throw std::logic_error("A GS frontend is already active");
    GSRendererType renderer;
#ifdef PS2_RELOADED_GS_NATIVE
    if (context || native_api != gswgpu::native_api)
        throw std::invalid_argument("Native GS requires its selected API and no WebGPU context");
    renderer = native_renderer;
#else
    if (!context) throw std::invalid_argument("GS/wgpu requires its host context");
    switch (native_api) {
    case RenderAPI::Metal: renderer = GSRendererType::Metal; break;
    case RenderAPI::Vulkan: renderer = GSRendererType::VK; break;
    default: throw std::invalid_argument("GS session requires a Metal or Vulkan API convention");
    }
#endif
    impl = std::make_unique<Impl>(scale);
    if (!impl->imgui) throw std::logic_error("GS session requires the host ImGui context");
    if (!cpuinfo_initialize()) throw std::runtime_error("GS cpuinfo initialization failed");
    GSConfig.Renderer = renderer;
    GSConfig.UpscaleMultiplier = float(scale);
    GSConfig.UserHacks_DisableRenderFixes = true; GSConfig.HWAA1 = true; GSConfig.SWExtraThreads = 0;
    GSConfig.EnableAudioCapture = false; GSConfig.EnableVideoCapture = false;
    activeSession = this;
    try {
#ifdef PS2_RELOADED_GS_NATIVE
        g_gs_device = native_device::create();
#else
        g_gs_device = std::make_unique<GSDeviceWGPU>(*context, native_api);
#endif
        if (!g_gs_device->Create(GSVSyncMode::Disabled, false)) throw std::runtime_error("GS session device creation failed");
        GSVertexSW::InitStatic(); g_gs_renderer = std::make_unique<GSRendererHW>();
        g_gs_renderer->SetRegsMem(reinterpret_cast<u8*>(&impl->registers));
        g_gs_renderer->ResetPCRTC(); g_gs_renderer->UpdateRenderFixes(); g_perfmon.Reset(); impl->live = true;
    } catch (...) { impl->destroy(); activeSession = nullptr; throw; }
}
AotSession::~AotSession()
{
    try { close(); }
    catch (...) { std::fputs("EXPLICIT_STOP: GS session destroyed outside its owner/lifetime contract\n", stderr); std::terminate(); }
}
void AotSession::close()
{
    const std::lock_guard lock(impl->mutex);
    if (!impl->live) return;
    impl->requireOwner();
    const std::lock_guard frontend(frontendMutex);
    if (activeSession != this) throw std::logic_error("GS session lost its global reservation");
    impl->wait(); impl->destroy(); activeSession = nullptr;
}
void AotSession::transfer(unsigned path, std::span<const std::uint8_t> bytes)
{
    const std::lock_guard lock(impl->mutex); impl->requireOwner();
    if (path < 1 || path > 3 || (!bytes.empty() && !bytes.data())) throw std::invalid_argument("Invalid GS GIF path/data");
    const auto count = qwords(bytes.size()); if (!count) return;
    const auto* data = bytes.data();
    // VIF DIRECT payloads may start at a 32-bit word. The original GS uses
    // aligned SIMD loads, so stage only pointers that violate its contract.
    if (reinterpret_cast<std::uintptr_t>(data) % 16) {
        if (impl->transferWords.size() < count) impl->transferWords.resize(count);
        auto* aligned = reinterpret_cast<std::uint8_t*>(impl->transferWords.data());
        std::memcpy(aligned, data, bytes.size());
        data = aligned;
    }
    switch (path) {
    case 1: g_gs_renderer->Transfer<3>(data, count); break;
    case 2: g_gs_renderer->Transfer<1>(data, count); break;
    case 3: g_gs_renderer->Transfer<2>(data, count); break;
    }
    impl->counts.qwords += count; impl->countPrimitives();
}
void AotSession::readFifo(std::span<std::uint8_t> bytes)
{
    const std::lock_guard lock(impl->mutex); impl->requireOwner();
    if (!bytes.empty() && !bytes.data()) throw std::invalid_argument("Invalid GS FIFO destination");
    const auto count = qwords(bytes.size()); if (!count) return;
    if (count > std::numeric_limits<int>::max() / 16u) throw std::invalid_argument("GS FIFO request exceeds its native int byte range");
    g_gs_renderer->InitReadFIFO(bytes.data(), count); g_gs_renderer->ReadFIFO(bytes.data(), count); impl->countPrimitives();
}
void AotSession::reset(bool hard)
{
    const std::lock_guard lock(impl->mutex); impl->requireOwner();
    g_gs_renderer->Reset(hard);
    if (hard) std::memset(g_gs_renderer->m_mem.m_vm8, 0, GSLocalMemory::m_vmsize);
    impl->hasFrame = false; impl->countPrimitives();
}
void AotSession::resetGif()
{
    const std::lock_guard lock(impl->mutex); impl->requireOwner(); g_gs_renderer->SoftReset(7);
}
bool AotSession::frame(const Frame& frame)
{
    const std::lock_guard lock(impl->mutex); impl->requireOwner();
    if (frame.field > 1) throw std::invalid_argument("Invalid GS field");
    if (impl->hasFrame && impl->lastFrame == frame.number) return false;
    impl->copyRegisters(frame.registers); GSvsync(frame.field, true); impl->countPrimitives(); impl->deviceFlush();
    impl->field = frame.field; impl->lastFrame = frame.number; impl->hasFrame = true; ++impl->counts.frames; return true;
}
bool AotSession::download(std::vector<std::uint32_t>& pixels, std::uint32_t& width, std::uint32_t& height)
{
    const std::lock_guard lock(impl->mutex); impl->requireOwner();
    return g_gs_renderer->SaveSnapshotToMemory(0, 0, false, true, &width, &height, &pixels);
}
void AotSession::wait() { const std::lock_guard lock(impl->mutex); impl->requireOwner(); impl->wait(); }
void AotSession::releaseOwner()
{
    const std::lock_guard lock(impl->mutex); impl->requireOwner(); impl->wait(); impl->owner = {};
}
void AotSession::claimOwner()
{
    const std::lock_guard lock(impl->mutex);
    if (!impl->live || (impl->owner != std::thread::id{} && impl->owner != std::this_thread::get_id()))
        throw std::logic_error("GS session owner was not released");
    impl->owner = std::this_thread::get_id(); impl->requireOwner();
}
AotSession::Statistics AotSession::statistics() const
{
    const std::lock_guard lock(impl->mutex); impl->requireOwner(); return impl->counts;
}

std::vector<std::uint8_t> AotSession::save()
{
    const std::lock_guard lock(impl->mutex); impl->requireOwner(); impl->wait();
    g_gs_renderer->ReadbackTextureCache(); impl->deviceWait();
    freezeData state{};
    if (g_gs_renderer->Freeze(&state, true) != 0 || state.size < 4 || std::size_t(state.size) > maxStateBytes)
        throw std::runtime_error("GS frontend returned an invalid state size");
    std::vector<std::uint8_t> raw(state.size); state.data = raw.data();
    if (g_gs_renderer->Freeze(&state, false) != 0) throw std::runtime_error("GS frontend Freeze failed");
    Input version(raw); if (version.get(4) != coreVersion) throw std::runtime_error("GS frontend state version differs from its pin");
    validateTransferBuffer(raw);
    const auto sizes = g_texture_cache->GetTargetSizeHistory(); validateTargetSizes(sizes);
    std::vector<std::uint8_t> output(magic.begin(), magic.end());
#ifdef PS2_RELOADED_GS_NATIVE
    put(output, 5, 4);
#else
    put(output, 2, 4);
#endif
    put(output, coreVersion, 4);
    output.insert(output.end(), sourceRevision.begin(), sourceRevision.end());
    put(output, impl->scale, 4); put(output, impl->field, 4); put(output, impl->lastFrame, 8);
    put(output, impl->hasFrame, 4);
#ifdef PS2_RELOADED_GS_VULKAN
    put(output, vulkan::snapshot_flags(), 4);
#else
    put(output, 0, 4);
#endif
    put(output, impl->counts.frames, 8); put(output, impl->counts.qwords, 8); put(output, impl->counts.primitives, 8);
    for (const auto value : impl->registerValues()) put(output, value, 8);
    put(output, raw.size(), 4);
    if (output.size() != headerBytes) throw std::logic_error("GS state header layout changed");
    output.insert(output.end(), raw.begin(), raw.end()); put(output, sizes.size(), 4);
    for (const auto& entry : sizes) {
        put(output, entry.bits, 4); put(output, std::uint32_t(entry.width), 4);
        put(output, std::uint32_t(entry.height), 4); put(output, entry.age, 4);
    }
#ifdef PS2_RELOADED_GS_NATIVE
    const auto primitive = primitive_state::encode(primitive_state::capture());
    put(output, primitive.size(), 4); output.insert(output.end(), primitive.begin(), primitive.end());
    const auto history = g_gs_renderer->GetSnapshotFrameHistory();
    put(output, history.last_draw, 8); put(output, history.last_transfer, 8);
    target_state::append(output, target_state::capture());
#endif
    if (output.size() > maxSnapshotBytes - checksumBytes) throw std::runtime_error("GS snapshot exceeds its bound");
    put(output, XXH3_64bits(output.data(), output.size()), 8); return output;
}
void AotSession::load(std::span<const std::uint8_t> snapshot)
{
    const std::lock_guard lock(impl->mutex); impl->requireOwner();
    if (snapshot.size() < headerBytes + checksumBytes || snapshot.size() > maxSnapshotBytes)
        throw std::invalid_argument("GS state length is invalid");
    Input hash(snapshot.last(checksumBytes));
    if (hash.get(8) != XXH3_64bits(snapshot.data(), snapshot.size() - checksumBytes)) throw std::invalid_argument("GS state checksum mismatch");
    Input input(snapshot.first(snapshot.size() - checksumBytes));
    const auto tag = input.take(magic.size()); const auto format = input.get(4);
#ifdef PS2_RELOADED_GS_NATIVE
    constexpr unsigned maxFormat = 5;
#else
    constexpr unsigned maxFormat = 2;
#endif
#ifdef PS2_RELOADED_GS_D3D12
    constexpr unsigned minFormat = 5; // Only complete D3D12 envelopes exist.
#elif defined(PS2_RELOADED_GS_VULKAN)
    constexpr unsigned minFormat = 4; // No legacy Vulkan envelopes exist.
#else
    constexpr unsigned minFormat = 1;
#endif
    if (!std::equal(tag.begin(), tag.end(), magic.begin()) || format < minFormat || format > maxFormat || input.get(4) != coreVersion)
        throw std::invalid_argument("State from another GS backend or version");
    const auto revision = input.take(sourceRevision.size());
    if (!std::equal(revision.begin(), revision.end(), sourceRevision.begin()) || input.get(4) != impl->scale)
        throw std::invalid_argument("GS state source revision or scale mismatch");
    const auto field = input.get(4), lastFrame = input.get(8), hasFrame = input.get(4), flags = input.get(4);
#ifdef PS2_RELOADED_GS_VULKAN
    const auto expectedFlags = vulkan::snapshot_flags();
#else
    constexpr unsigned expectedFlags = 0;
#endif
    if (field > 1 || hasFrame > 1 || flags != expectedFlags) throw std::invalid_argument("GS state fields or native layout are invalid");
    const Statistics counts{input.get(8), input.get(8), input.get(8)};
    std::array<std::uint64_t, 19> registers{}; for (auto& value : registers) value = input.get(8);
    const auto size = input.get(4); freezeData expected{};
    if (size < 4 || size > maxStateBytes || g_gs_renderer->Freeze(&expected, true) != 0 || size != std::uint64_t(expected.size))
        throw std::invalid_argument("GS frontend state length mismatch");
    const auto raw = input.take(size); Input version(raw);
    if (version.get(4) != coreVersion) throw std::invalid_argument("GS frontend state version mismatch");
    validateTransferBuffer(raw);
    TargetSizeHistory sizes; std::size_t end = headerBytes + size;
    if (format >= 2) {
        const auto count = input.get(4);
        if (count > maxTargetSizes) throw std::invalid_argument("GS target-size history count mismatch");
        end += 4 + count * targetSizeBytes;
        if (end > snapshot.size() - checksumBytes) throw std::invalid_argument("GS target-size history length mismatch");
        sizes.reserve(count);
        for (std::uint64_t i = 0; i < count; ++i) {
            GSTextureCache::TargetHeightElem entry{}; entry.bits = std::uint32_t(input.get(4));
            entry.width = std::bit_cast<std::int32_t>(std::uint32_t(input.get(4)));
            entry.height = std::bit_cast<std::int32_t>(std::uint32_t(input.get(4)));
            entry.age = std::uint32_t(input.get(4)); sizes.push_back(entry);
        }
        validateTargetSizes(sizes);
    }
#ifdef PS2_RELOADED_GS_NATIVE
    target_state::State targets;
    primitive_state::State primitive;
    GSRenderer::SnapshotFrameHistory history;
    if (format >= 4) {
        const auto bytes = input.get(4);
        primitive = primitive_state::decode(input.take(bytes));
        primitive_state::validate_frontend(primitive, raw);
        end += 4 + bytes;
    }
    if (format >= 5) {
        history.last_draw = input.get(8); history.last_transfer = input.get(8);
        end += 16;
    }
    if (format >= 3) {
        targets = target_state::decode(snapshot.subspan(end, snapshot.size() - checksumBytes - end));
        target_state::validate_paths(targets, raw);
#ifdef PS2_RELOADED_GS_VULKAN
        for (const auto& target : targets.targets)
            if (target.type) vulkan::validate_depth_planes(target.pixels, target.physical_width, target.physical_height);
#endif
    }
    else
#endif
    if (end + checksumBytes != snapshot.size()) throw std::invalid_argument("GS state has trailing data");
    // All codec, metadata, compressed lengths and pixel checks precede mutation.
    std::vector<std::uint8_t> storage(raw.begin(), raw.end()); freezeData state{int(storage.size()), storage.data()};
    impl->wait(); impl->copyRegisters(registers); g_gs_device->ClearCurrent();
    if (g_gs_renderer->Defrost(&state) != 0) throw std::runtime_error("GS frontend Defrost failed");
    g_texture_cache->SetTargetSizeHistory(sizes);
#ifdef PS2_RELOADED_GS_NATIVE
    if (format >= 3) target_state::restore(targets);
    if (format >= 4) primitive_state::restore(primitive);
    if (format >= 5) g_gs_renderer->SetSnapshotFrameHistory(history);
#endif
    impl->deviceWait(); impl->field = std::uint32_t(field); impl->lastFrame = lastFrame; impl->hasFrame = hasFrame != 0;
    impl->counts = counts; g_perfmon.Reset(); impl->priorPrimitives = 0;
}
}
