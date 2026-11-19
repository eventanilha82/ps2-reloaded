// SPDX-License-Identifier: GPL-3.0-or-later
#include "PrimitiveState.h"
#include "GS/Renderers/HW/GSRendererHW.h"
#include <cstring>
#include <stdexcept>
namespace gswgpu::primitive_state {
namespace {
void validate(std::size_t count, std::uint32_t head, std::uint32_t next, std::uint32_t flags) {
    if (count > max_vertices || head > count || next > max_vertices || flags > 1)
        throw std::invalid_argument("GS primitive cursor exceeds its bound");
}
void put(std::vector<std::uint8_t>& out, std::uint64_t value, unsigned bytes = 4) {
    for (unsigned i = 0; i < bytes; ++i) out.push_back(std::uint8_t(value >> (8 * i)));
}
class Input {
    std::span<const std::uint8_t> bytes;
public:
    explicit Input(std::span<const std::uint8_t> bytes) : bytes(bytes) {}
    std::uint64_t get(unsigned count = 4) {
        if (bytes.size() < count) throw std::invalid_argument("GS primitive state is truncated");
        std::uint64_t value = 0; for (unsigned i = 0; i < count; ++i) value |= std::uint64_t(bytes[i]) << (8 * i);
        bytes = bytes.subspan(count); return value;
    }
};
}
State capture() {
    GSState::SnapshotVertices raw;
    if (!g_gs_renderer->GetSnapshotVertices(raw, max_vertices))
        throw std::runtime_error("GS primitive snapshot requires one flushed bounded buffer");
    State state; state.head = raw.head; state.next = raw.next; state.xy_tail = raw.xy_tail;
    state.flags = raw.recent_buffer_switch; state.prim = raw.prim;
    validate(raw.vertices.size(), state.head, state.next, state.flags);
    for (unsigned i = 0; i < 4; ++i) std::memcpy(state.xy[i].data(), &raw.xy[i], 16);
    std::memcpy(state.xy[4].data(), &raw.xyhead, 16);
    state.vertices.resize(raw.vertices.size());
    static_assert(sizeof(GSVertex) == 32 && sizeof(state.vertices[0]) == 32);
    if (!raw.vertices.empty()) std::memcpy(state.vertices.data(), raw.vertices.data(), raw.vertices.size() * 32);
    return state;
}
std::vector<std::uint8_t> encode(const State& state) {
    validate(state.vertices.size(), state.head, state.next, state.flags);
    std::vector<std::uint8_t> out; out.reserve(108 + state.vertices.size() * 32);
    put(out, state.vertices.size()); put(out, state.head); put(out, state.next); put(out, state.xy_tail); put(out, state.flags); put(out, state.prim, 8);
    for (const auto& row : state.xy) for (auto value : row) put(out, value);
    for (const auto& row : state.vertices) for (auto value : row) put(out, value);
    return out;
}
State decode(std::span<const std::uint8_t> bytes) {
    if (bytes.size() < 108 || bytes.size() > max_bytes)
        throw std::invalid_argument("GS primitive length exceeds its bound");
    Input input(bytes); const auto count = input.get(); State state;
    state.head = input.get(); state.next = input.get(); state.xy_tail = input.get(); state.flags = input.get(); state.prim = input.get(8);
    validate(count, state.head, state.next, state.flags);
    if (bytes.size() != 108 + count * 32) throw std::invalid_argument("GS primitive vertex length mismatch");
    for (auto& row : state.xy) for (auto& value : row) value = input.get();
    state.vertices.resize(count);
    for (auto& row : state.vertices) for (auto& value : row) value = input.get();
    return state;
}
void validate_frontend(const State& state, std::span<const std::uint8_t> raw) {
    validate(state.vertices.size(), state.head, state.next, state.flags);
    if (raw.size() < 12) throw std::invalid_argument("GS primitive frontend is truncated");
    Input input(raw); (void)input.get();
    if (state.prim != input.get(8)) throw std::invalid_argument("GS primitive differs from frontend PRIM");
}
void restore(const State& state) {
    validate(state.vertices.size(), state.head, state.next, state.flags);
    GSState::SnapshotVertices raw; raw.head = state.head; raw.next = state.next; raw.xy_tail = state.xy_tail;
    raw.prim = state.prim; raw.recent_buffer_switch = state.flags != 0;
    for (unsigned i = 0; i < 4; ++i) std::memcpy(&raw.xy[i], state.xy[i].data(), 16);
    std::memcpy(&raw.xyhead, state.xy[4].data(), 16);
    raw.vertices.resize(state.vertices.size());
    if (!raw.vertices.empty()) std::memcpy(raw.vertices.data(), state.vertices.data(), raw.vertices.size() * 32);
    if (!g_gs_renderer->SetSnapshotVertices(raw, max_vertices)) throw std::logic_error("GS primitive restore requires matching Defrost state");
}
}
