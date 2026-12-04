// Test the actual IPU section codec, using deterministic input and no host DMA.
#include "ipu/ipu.hpp"
#include "ps2/state.hpp"
#include "state_format.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using Qword = std::array<std::uint8_t, 16>;
using Bytes = std::vector<std::uint8_t>;
constexpr std::uint32_t cmd = 0x10002000, busy = cmd + 4, ctrl = cmd + 0x10;
constexpr std::uint32_t bp = cmd + 0x20, top = cmd + 0x30, fdec = 0x40000000;
constexpr Qword first{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0xb7};
constexpr Qword next{0x12, 0x34, 0x56, 0x78};
std::optional<Qword> input;
unsigned pull_calls = 0;

class Memory final : public ps2::state::Stream {
public:
    Memory(Bytes &data, bool saving, std::uint32_t version) : Stream(saving), data_(data) {
        set_version(version);
    }

    void bytes(void *data, std::size_t n) override {
        if (!n) return;
        auto *p = static_cast<std::uint8_t *>(data);
        if (saving()) {
            data_.insert(data_.end(), p, p + n);
        } else if (n > data_.size() - position_) {
            throw std::runtime_error("truncated test IPU state");
        } else {
            std::memcpy(p, data_.data() + position_, n);
        }
        position_ += n;
    }

    bool complete() const { return position_ == data_.size(); }

private:
    Bytes &data_;
    std::size_t position_ = 0;
};

Bytes snapshot(std::uint32_t version) {
    Bytes data;
    Memory stream(data, true, version);
    ps2::ipu::state(stream);
    return data;
}

void restore(Bytes &data, std::uint32_t version) {
    Memory stream(data, false, version);
    const auto calls = pull_calls;
    ps2::ipu::state(stream);
    assert(stream.complete() && pull_calls == calls);
}

void begin_pending(unsigned offset, unsigned skip) {
    using namespace ps2::ipu;
    reset();
    write32(cmd, offset);
    write_fifo(first.data());
    if (skip) {
        write32(cmd, fdec);
        assert(read32(cmd) == 0x1b7);
    }
    write32(cmd, fdec | skip);
    assert(read32(busy) == 0x80000000);
}

void finish_pending(std::uint32_t data, std::uint32_t pointer) {
    using namespace ps2::ipu;
    input = next;
    dma_started(4);
    assert(!input && read32(busy) == 0 && read32(ctrl) == 0);
    assert(read32(cmd) == data && read32(top) == data && read32(bp) == pointer);
}

} // namespace

namespace ps2::dmac {
bool ipu_pull(std::uint8_t *out) {
    ++pull_calls;
    if (!input) return false;
    std::memcpy(out, input->data(), input->size());
    input.reset();
    return true;
}
bool ipu_push(const std::uint8_t *) { return false; }
} // namespace ps2::dmac

namespace ps2::hw {
void intc_raise(unsigned irq) { assert(irq == 8); }
} // namespace ps2::hw

int main(int argc, char **argv) {
    using namespace ps2::ipu;
    constexpr auto current = ps2::state::kCurrentFormat;
    constexpr auto legacy = ps2::state::kVblankPhaseFormat;
    if (argc == 3 && std::string_view(argv[1]) == "--write-legacy") {
        begin_pending(96, 32);
        const auto sample = snapshot(legacy);
        std::ofstream file(argv[2], std::ios::binary);
        file.write(reinterpret_cast<const char *>(sample.data()), sample.size());
        file.close();
        return file ? 0 : 1;
    }
    assert(argc == 2);

    begin_pending(96, 32);
    assert(read32(bp) == 0);
    auto crossed = snapshot(current);
    reset();
    restore(crossed, current);
    assert(read32(busy) == 0x80000000 && read32(bp) == 0);
    finish_pending(0x12345678, 0x10000);

    begin_pending(113, 0);
    assert(read32(bp) == 0x10071);
    auto partial = snapshot(current);
    reset();
    restore(partial, current);
    assert(read32(busy) == 0x80000000 && read32(bp) == 0x10071);
    finish_pending(0x036e2468, 0x20071);

    reset();
    std::ifstream file(argv[1], std::ios::binary);
    assert(file);
    Bytes old((std::istreambuf_iterator<char>(file)), {});
    restore(old, legacy);
    assert(read32(busy) == 0x80000000 && read32(cmd) == 0x1b7);
    finish_pending(0x12345678, 0x10000);

    // Tag, vector length and its contents, then the 64-bit bit cursor.
    const auto prefetch_offset = 8 + 4 + first.size() + 8;
    assert(prefetch_offset < partial.size());
    partial[prefetch_offset] = 3;
    try {
        restore(partial, current);
        throw std::logic_error("accepted a prefetch count outside the buffer");
    } catch (const std::runtime_error &error) {
        assert(std::string_view(error.what()) == "invalid IPU prefetch window in snapshot");
    }

    reset();
    write32(cmd, 0);
    write_fifo(next.data());
    assert(read32(cmd) == 0x12345678 && read32(bp) == 0x10000);
    write32(cmd, 0);
    assert(read32(bp) == 0);
    auto latched = snapshot(current);
    reset();
    assert(read32(cmd) == 0);
    restore(latched, current);
    assert(read32(cmd) == 0x12345678 && read32(ctrl) == 0 && read32(bp) == 0);
    std::puts(R"({"pending_boundary_roundtrip":true,"partial_roundtrip":true,"legacy_pending_restore":true,"invalid_prefetch_rejected":true,"command_latch_roundtrip":true})");
}
