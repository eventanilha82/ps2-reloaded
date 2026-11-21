// SPDX-License-Identifier: GPL-3.0-or-later
#include "TargetState.h"
#include "NativeDevice.h"
#include "GS/Renderers/HW/GSRendererHW.h"
#include "GS/Renderers/HW/GSTextureCache.h"
#include "GS/Renderers/Common/GSDevice.h"
#include <bit>
#include <cmath>
#include <cstring>
#include <limits>
#include <set>
#include <stdexcept>
#include <zstd.h>

namespace gswgpu::target_state {
namespace {
void put(std::vector<std::uint8_t>& out, std::uint64_t value, unsigned bytes = 4) {
    for (unsigned i = 0; i < bytes; ++i) out.push_back(std::uint8_t(value >> (i * 8)));
}
class Input {
    std::span<const std::uint8_t> data;
public:
    explicit Input(std::span<const std::uint8_t> data) : data(data) {}
    auto take(std::size_t n) {
        if (n > data.size()) throw std::invalid_argument("GS target state is truncated");
        auto result = data.first(n); data = data.subspan(n); return result;
    }
    std::uint64_t get(unsigned n = 4) {
        const auto bytes = take(n); std::uint64_t value = 0;
        for (unsigned i = 0; i < n; ++i) value |= std::uint64_t(bytes[i]) << (i * 8);
        return value;
    }
    std::int32_t integer() { return std::bit_cast<std::int32_t>(std::uint32_t(get())); }
    float real() { return std::bit_cast<float>(std::uint32_t(get())); }
    bool empty() const { return data.empty(); }
};
bool valid_psm(unsigned psm) {
    switch (psm) {
    case PSMCT32: case PSMCT24: case PSMCT16: case PSMCT16S:
    case PSMT8: case PSMT4: case PSMT8H: case PSMT4HL: case PSMT4HH:
    case PSMZ32: case PSMZ24: case PSMZ16: case PSMZ16S: return true;
    default: return false;
    }
}
void geometry(const std::array<std::int32_t, 4>& rect) {
    // GS 12-bit transfer coordinates, format/block conversion and target
    // offsets fit this signed range. Validate before the core's signed muls.
    for (auto v : rect) if (v < -32768 || v > 32768)
        throw std::invalid_argument("GS target rectangle exceeds its bound");
}
std::size_t pixel_size(const Target& t) {
    if (t.type > 1 || t.width <= 0 || t.height <= 0 || t.width > 16384 || t.height > 16384 ||
        !std::isfinite(t.scale) || t.scale <= 0 || t.scale > 8 || !std::isfinite(t.offset) ||
        t.physical_width != std::uint32_t(std::ceil(float(t.width) * t.scale)) ||
        t.physical_height != std::uint32_t(std::ceil(float(t.height) * t.scale)) ||
        !t.physical_width || !t.physical_height || t.physical_width > 16384 || t.physical_height > 16384 ||
        t.age < 0 || t.age > 60 || t.readbacks < 0 || t.flags & ~0x3ffu)
        throw std::invalid_argument("GS target state metadata is invalid");
    GIFRegTEX0 tex{}; tex.U64 = t.tex0;
    if (!valid_psm(tex.PSM) || t.end_block > 0x3fff || std::abs(t.offset) > 32768.f ||
        t.readbacks > (1 << 24) || t.alpha_min < -32768 || t.alpha_min > 32768 || t.alpha_max < -32768 || t.alpha_max > 32768)
        throw std::invalid_argument("GS target register metadata is invalid");
    geometry(t.valid); geometry(t.drawn);
    const std::uint64_t size = std::uint64_t(t.physical_width) * t.physical_height * (t.type ? 5 : 4);
    if (size > max_pixel_bytes) throw std::invalid_argument("GS target pixels exceed their bound");
    for (const auto& d : t.dirty) {
        geometry(d.rect);
        if (!valid_psm(d.psm) || d.bw > 64 || d.rgba > 15 || d.linear > 1)
            throw std::invalid_argument("GS target dirty metadata is invalid");
    }
    return std::size_t(size);
}
void budget(const Target& t, std::size_t& bytes, std::size_t& dirty) {
    const auto size = pixel_size(t);
    if (size > max_pixel_bytes - bytes || t.dirty.size() > max_dirty - dirty)
        throw std::invalid_argument("GS target history exceeds its bound");
    bytes += size; dirty += t.dirty.size();
}
void validate(const State& state, bool pixels = true) {
    const auto& targets = state.targets;
    for (const auto& p : state.paths) {
        if (p.loops > 32767u * 4 || p.nreg > 16 || p.reg > 16 || p.type > GIFPath::TYPE_STQRGBAXYZ2 ||
            (p.loops && (!p.nreg || p.reg >= p.nreg)))
            throw std::invalid_argument("GS expanded GIF cursor is invalid");
        for (auto reg : p.regs) if (reg > 15) throw std::invalid_argument("GS expanded GIF register is invalid");
        if (p.loops && p.type == GIFPath::TYPE_ADONLY)
            for (unsigned i = 0; i < p.nreg; ++i) if (p.regs[i] != GIF_REG_A_D)
                throw std::invalid_argument("GS expanded AD-only GIF state is inconsistent");
        if (p.loops && (p.type == GIFPath::TYPE_STQRGBAXYZF2 || p.type == GIFPath::TYPE_STQRGBAXYZ2) &&
            (p.nreg != 3 || p.regs[0] != GIF_REG_STQ || p.regs[1] != GIF_REG_RGBA ||
                p.regs[2] != (p.type == GIFPath::TYPE_STQRGBAXYZF2 ? GIF_REG_XYZF2 : GIF_REG_XYZ2)))
            throw std::invalid_argument("GS expanded packed GIF state is inconsistent");
    }
    if (state.transfers.size() > max_dirty) throw std::invalid_argument("Too many GS draw transfers");
    for (const auto& t : state.transfers) {
        geometry(t.rect); GIFRegBITBLTBUF blit{}; blit.U64 = t.blit;
        if (t.type > GSState::Clear ||
            ((t.type == GSState::EE_to_GS || t.type == GSState::GS_to_GS || t.type == GSState::Clear) && !valid_psm(blit.DPSM)) ||
            ((t.type == GSState::GS_to_GS || t.type == GSState::GS_to_EE) && !valid_psm(blit.SPSM)))
            throw std::invalid_argument("GS draw transfer metadata is invalid");
    }
    if (targets.size() > max_targets) throw std::invalid_argument("Too many GS targets in state");
    std::size_t bytes = 0, dirty = 0;
    unsigned prior_type = 0;
    for (const auto& t : targets) {
        if (t.type < prior_type) throw std::invalid_argument("GS targets are not in per-type order");
        prior_type = t.type;
        budget(t, bytes, dirty);
        if (pixels && t.pixels.size() != pixel_size(t)) throw std::invalid_argument("GS target pixel length mismatch");
    }
}
std::uint32_t flags(const GSTextureCache::Target& t) {
    return std::uint32_t(t.m_32_bits_fmt) | (std::uint32_t(t.m_was_dst_matched) << 1) |
        (std::uint32_t(t.m_alpha_range) << 2) | (std::uint32_t(t.m_valid_alpha_low) << 3) |
        (std::uint32_t(t.m_valid_alpha_high) << 4) | (std::uint32_t(t.m_valid_rgb) << 5) |
        (std::uint32_t(t.m_rt_alpha_scale) << 6) | (std::uint32_t(t.m_downscaled) << 7) |
        (std::uint32_t(t.m_is_frame) << 8) | (std::uint32_t(t.m_used) << 9);
}
}
State capture() {
    State state; state.draw_epoch = GSState::s_n; state.last_transfer_draw = GSState::s_last_transfer_draw_n;
    state.transfer_epoch = GSState::s_transfer_n;
    for (unsigned i = 0; i < state.paths.size(); ++i) {
        const auto& path = g_gs_renderer->m_path[i]; auto& p = state.paths[i];
        p.loops = path.nloop; p.nreg = path.nreg; p.reg = path.reg; p.type = path.type;
        std::copy_n(path.regs.U8, 16, p.regs.begin());
    }
    if (g_gs_renderer->m_draw_transfers.size() > max_dirty) throw std::runtime_error("Too many live GS draw transfers");
    for (const auto& transfer : g_gs_renderer->m_draw_transfers) {
        Transfer record; record.blit = transfer.blit.U64; record.draw = transfer.draw; record.type = transfer.transfer_type;
        for (unsigned i = 0; i < 4; ++i) record.rect[i] = transfer.rect.v[i];
        state.transfers.push_back(record);
    }
    const auto current = g_texture_cache->GetSnapshotTargets();
    if (current.size() > max_targets) throw std::runtime_error("Too many live GS targets for state");
    auto& targets = state.targets; targets.reserve(current.size()); std::set<const GSTexture*> unique;
    std::size_t bytes = 0, dirty = 0;
    // Validate all descriptors/budgets before issuing readbacks.
    for (const auto* t : current) {
        if (!t->m_texture || t->m_shared_texture || !unique.insert(t->m_texture).second ||
            t->m_texture->GetFormat() != (t->m_type ? GSTexture::Format::DepthStencil : GSTexture::Format::Color))
            throw std::runtime_error("GS target representation differs from its snapshot contract");
        Target v; v.type = t->m_type; v.tex0 = t->m_TEX0.U64; v.texa = t->m_TEXA.U64; v.last_draw = t->m_last_draw;
        v.width = t->m_unscaled_size.x; v.height = t->m_unscaled_size.y; v.scale = t->m_scale;
        v.age = t->m_age; v.end_block = t->m_end_block; v.alpha_min = t->m_alpha_min; v.alpha_max = t->m_alpha_max;
        v.offset = t->OffsetHack_modxy; v.readbacks = t->readbacks_since_draw; v.flags = flags(*t);
        v.physical_width = t->m_texture->GetWidth(); v.physical_height = t->m_texture->GetHeight();
        for (unsigned i = 0; i < 4; ++i) { v.valid[i] = t->m_valid.v[i]; v.drawn[i] = t->m_drawn_since_read.v[i]; }
        if (t->m_dirty.size() > max_dirty - dirty) throw std::runtime_error("Too many live GS dirty records");
        for (const auto& d : t->m_dirty) {
            Dirty record; for (unsigned i = 0; i < 4; ++i) record.rect[i] = d.r.v[i];
            record.psm = d.psm; record.bw = d.bw; record.rgba = d.rgba._u32; record.linear = d.req_linear;
            v.dirty.push_back(record);
        }
        budget(v, bytes, dirty); targets.push_back(std::move(v));
    }
    validate(state, false);
    for (std::size_t i = 0; i < targets.size(); ++i) {
        auto& v = targets[i]; auto& texture = *current[i]->m_texture;
        if (v.type) v.pixels = native_device::read_depth(texture);
        else {
            auto download = g_gs_device->CreateDownloadTexture(v.physical_width, v.physical_height, texture.GetFormat());
            if (!download) throw std::runtime_error("GS target download allocation failed");
            const GSVector4i rect(0, 0, v.physical_width, v.physical_height);
            download->CopyFromTexture(rect, &texture, rect, 0, true); download->Flush();
            v.pixels.resize(pixel_size(v));
            if (!download->ReadTexels(rect, v.pixels.data(), v.physical_width * 4))
                throw std::runtime_error("GS target download failed");
        }
    }
    validate(state); return state;
}
void append(std::vector<std::uint8_t>& output, const State& state) {
    validate(state); put(output, state.draw_epoch, 8); put(output, state.last_transfer_draw, 8); put(output, state.transfer_epoch, 8);
    for (const auto& path : state.paths) {
        put(output, path.loops); put(output, path.nreg); put(output, path.reg); put(output, path.type);
        output.insert(output.end(), path.regs.begin(), path.regs.end());
    }
    put(output, state.transfers.size());
    for (const auto& transfer : state.transfers) {
        put(output, transfer.blit, 8); put(output, transfer.draw, 8);
        for (auto v : transfer.rect) put(output, std::uint32_t(v));
        put(output, transfer.type);
    }
    const auto& targets = state.targets; put(output, targets.size());
    for (const auto& t : targets) {
        put(output, t.type); put(output, t.tex0, 8); put(output, t.texa, 8); put(output, t.last_draw, 8);
        put(output, std::uint32_t(t.width)); put(output, std::uint32_t(t.height)); put(output, std::bit_cast<std::uint32_t>(t.scale));
        put(output, std::uint32_t(t.age)); put(output, t.end_block); put(output, std::uint32_t(t.alpha_min)); put(output, std::uint32_t(t.alpha_max));
        put(output, std::bit_cast<std::uint32_t>(t.offset)); put(output, std::uint32_t(t.readbacks)); put(output, t.flags);
        for (const auto& rect : {t.valid, t.drawn}) for (auto v : rect) put(output, std::uint32_t(v));
        put(output, t.dirty.size());
        for (const auto& d : t.dirty) {
            for (auto v : d.rect) put(output, std::uint32_t(v));
            put(output, d.psm); put(output, d.bw); put(output, d.rgba); put(output, d.linear);
        }
        put(output, t.physical_width); put(output, t.physical_height); put(output, t.pixels.size());
        std::vector<std::uint8_t> compressed(ZSTD_compressBound(t.pixels.size()));
        const auto size = ZSTD_compress(compressed.data(), compressed.size(), t.pixels.data(), t.pixels.size(), 1);
        if (ZSTD_isError(size)) throw std::runtime_error("GS target compression failed");
        put(output, size); output.insert(output.end(), compressed.begin(), compressed.begin() + size);
    }
}
State decode(std::span<const std::uint8_t> data) {
    Input input(data); State state; state.draw_epoch = input.get(8); state.last_transfer_draw = input.get(8); state.transfer_epoch = input.get(8);
    for (auto& path : state.paths) {
        path.loops = input.get(); path.nreg = input.get(); path.reg = input.get(); path.type = input.get();
        const auto regs = input.take(path.regs.size()); std::copy(regs.begin(), regs.end(), path.regs.begin());
    }
    const auto transfers = input.get(); if (transfers > max_dirty) throw std::invalid_argument("Too many GS draw transfers");
    state.transfers.reserve(transfers);
    for (std::uint64_t i = 0; i < transfers; ++i) {
        Transfer record; record.blit = input.get(8); record.draw = input.get(8);
        for (auto& v : record.rect) v = input.integer();
        record.type = input.get(); state.transfers.push_back(record);
    }
    const auto count = input.get();
    if (count > max_targets) throw std::invalid_argument("Too many GS targets in state");
    auto& targets = state.targets; targets.reserve(count); std::size_t bytes = 0, dirty = 0;
    for (std::uint64_t index = 0; index < count; ++index) {
        Target t; t.type = input.get(); t.tex0 = input.get(8); t.texa = input.get(8); t.last_draw = input.get(8);
        t.width = input.integer(); t.height = input.integer(); t.scale = input.real(); t.age = input.integer(); t.end_block = input.get();
        t.alpha_min = input.integer(); t.alpha_max = input.integer(); t.offset = input.real(); t.readbacks = input.integer(); t.flags = input.get();
        for (auto* rect : {&t.valid, &t.drawn}) for (auto& v : *rect) v = input.integer();
        const auto records = input.get();
        if (records > max_dirty - dirty) throw std::invalid_argument("Too many GS target dirty records");
        t.dirty.reserve(records);
        for (std::uint64_t i = 0; i < records; ++i) {
            Dirty d; for (auto& v : d.rect) v = input.integer();
            d.psm = input.get(); d.bw = input.get(); d.rgba = input.get(); d.linear = input.get(); t.dirty.push_back(d);
        }
        t.physical_width = input.get(); t.physical_height = input.get(); budget(t, bytes, dirty);
        const auto raw = input.get(), packed = input.get(); const auto expected = pixel_size(t);
        if (raw != expected || packed > ZSTD_compressBound(expected))
            throw std::invalid_argument("GS target compressed length mismatch");
        const auto compressed = input.take(packed);
        if (ZSTD_getFrameContentSize(compressed.data(), compressed.size()) != raw ||
            ZSTD_findFrameCompressedSize(compressed.data(), compressed.size()) != packed ||
            ZSTD_getDictID_fromFrame(compressed.data(), compressed.size()) != 0)
            throw std::invalid_argument("GS target compression frame mismatch");
        t.pixels.resize(raw);
        const auto size = ZSTD_decompress(t.pixels.data(), t.pixels.size(), compressed.data(), compressed.size());
        if (ZSTD_isError(size) || size != raw) throw std::invalid_argument("GS target decompression failed");
        targets.push_back(std::move(t));
    }
    if (!input.empty()) throw std::invalid_argument("GS target state has trailing data");
    validate(state); return state;
}
void validate_paths(const State& state, std::span<const std::uint8_t> frontend) {
    // Freeze v9 ends with four tag/reg pairs and Q. It rewrites tags from
    // expanded cursors, but Defrost's SetTag returns early for an idle path.
    // Bind the supplemental fields to those already in the pinned payload.
    constexpr std::size_t tail = 4 * 20 + 4;
    if (frontend.size() < tail) throw std::invalid_argument("GS GIF trailer is truncated");
    Input input(frontend.subspan(frontend.size() - tail));
    for (const auto& path : state.paths) {
        const auto low = input.get(8), regs = input.get(8), reg = input.get();
        std::uint64_t expanded = 0;
        for (unsigned i = 0; i < 16; ++i) expanded |= std::uint64_t(path.regs[i]) << (4 * i);
        if ((low & 0x7fffu) != (path.loops & 0x7fffu) || (low >> 60) != (path.nreg & 15u) || reg != path.reg || regs != expanded)
            throw std::invalid_argument("GS expanded GIF state differs from frontend payload");
    }
}
void restore(const State& state) {
    validate(state); const auto& targets = state.targets;
    if (!g_texture_cache->GetSnapshotTargets().empty()) throw std::logic_error("GS targets must follow Defrost");
    GSState::s_n = state.draw_epoch; GSState::s_last_transfer_draw_n = state.last_transfer_draw; GSState::s_transfer_n = state.transfer_epoch;
    for (unsigned i = 0; i < state.paths.size(); ++i) {
        const auto& p = state.paths[i]; auto& path = g_gs_renderer->m_path[i];
        path.nloop = p.loops; path.nreg = p.nreg; path.reg = p.reg; path.type = p.type;
        std::copy(p.regs.begin(), p.regs.end(), path.regs.U8);
    }
    g_gs_renderer->m_draw_transfers.clear();
    for (const auto& record : state.transfers) {
        GSState::GSUploadQueue t{}; t.blit.U64 = record.blit; t.draw = record.draw;
        for (unsigned i = 0; i < 4; ++i) t.rect.v[i] = record.rect[i];
        t.transfer_type = static_cast<GSState::EEGS_TransferType>(record.type); g_gs_renderer->m_draw_transfers.push_back(t);
    }
    // Original Create prepends to each list; reverse preserves each type's MRU.
    for (auto it = targets.rbegin(); it != targets.rend(); ++it) {
        const auto& v = *it; GIFRegTEX0 tex{}; tex.U64 = v.tex0;
        auto* t = GSTextureCache::Target::Create(tex, v.width, v.height, v.scale, v.type, false);
        if (!t) throw std::runtime_error("GS target restore allocation failed");
        if (t->m_texture->GetWidth() != int(v.physical_width) || t->m_texture->GetHeight() != int(v.physical_height))
            throw std::runtime_error("GS target restore size differs");
        t->m_TEXA.U64 = v.texa; t->m_last_draw = v.last_draw; t->m_age = v.age; t->m_end_block = v.end_block;
        t->m_alpha_min = v.alpha_min; t->m_alpha_max = v.alpha_max; t->OffsetHack_modxy = v.offset; t->readbacks_since_draw = v.readbacks;
        t->m_32_bits_fmt = v.flags & 1; t->m_was_dst_matched = (v.flags >> 1) & 1; t->m_alpha_range = (v.flags >> 2) & 1;
        t->m_valid_alpha_low = (v.flags >> 3) & 1; t->m_valid_alpha_high = (v.flags >> 4) & 1; t->m_valid_rgb = (v.flags >> 5) & 1;
        t->m_rt_alpha_scale = (v.flags >> 6) & 1; t->m_downscaled = (v.flags >> 7) & 1; t->m_is_frame = (v.flags >> 8) & 1; t->m_used = (v.flags >> 9) & 1;
        for (unsigned i = 0; i < 4; ++i) { t->m_valid.v[i] = v.valid[i]; t->m_drawn_since_read.v[i] = v.drawn[i]; }
        for (const auto& d : v.dirty) {
            GSDirtyRect record; for (unsigned i = 0; i < 4; ++i) record.r.v[i] = d.rect[i];
            record.psm = d.psm; record.bw = d.bw; record.rgba._u32 = d.rgba; record.req_linear = d.linear != 0; t->m_dirty.push_back(record);
        }
        if (v.type) native_device::write_depth(*t->m_texture, v.pixels);
        else {
            if (!t->m_texture->Update(GSVector4i(0, 0, v.physical_width, v.physical_height), v.pixels.data(), v.physical_width * 4))
                throw std::runtime_error("GS target restore upload failed");
            // Create(false) yields Invalidated. A successful upload is content
            // which the next partial render pass must load, not discard.
            t->m_texture->SetState(GSTexture::State::Dirty);
        }
    }
}
}
