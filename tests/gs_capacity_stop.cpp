// Synthetic failures on the staged renderer, runtime and SDL host.
#include "gs/gpu/gpu.cpp"
#include "gs/queue.hpp"
#include "iop/sio2.hpp"
#include "ps2/generated.hpp"
#include "ps2/state.hpp"
#include "ps2/state_request.hpp"

#define SDL_MAIN_HANDLED
#include "window.cpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string_view>
#include <thread>

namespace gs = ps2::gs;
namespace gpu = gs::gpu;
namespace queue = gs::queue;
namespace sio = ps2::iop::sio2;
namespace fs = std::filesystem;
using namespace std::chrono_literals;

namespace ps2::gs {
extern std::atomic<std::uint32_t> g_presented, g_downloads, g_state_done, g_stats_done;
}

namespace {
constexpr std::uint32_t kEntry = 0x00100000;
constexpr std::size_t kCardBytes = 528 * 0x4000;
constexpr unsigned kTailFrames = 576;
unsigned state_callbacks = 0;
std::array<std::uint8_t, 16> guest_download;
bool guest_read_completed = false;

void require(bool passed, const char *message) {
    if (passed) return;
    std::fprintf(stderr, "[gs-stop] FAIL: %s\n", message);
    std::exit(3);
}

void force_raster_limit() {
    gpu::g_scale = 1;
    gpu::g_tiles_per_row = 128;
    gpu::g_tile_count.assign(128 * 128, 0);
    gpu::g_tile_fill.assign(128 * 128, 0);
    gpu::g_mode = gpu::Mode::primary;
    gpu::g_storage_buffer_limit = 74 * 4; // One word short of this 75-word batch.
    gs::State state{};
    state.prmodecont = state.colclamp = 1;
    state.prim = 6; // Untextured sprite in one bin.
    state.ctx[0].frame = 1ull << 16;
    state.ctx[0].zbuf = 1ull << 32;
    state.ctx[0].scissor = (15ull << 16) | (15ull << 48);
    std::array<gs::Vertex, 2> vertices{};
    vertices[1].x = vertices[1].y = 16 * 16;
    vertices[1].a = 128;
    ++gs::g_setup_generation;
    gpu::draw(state, vertices.data(), 2);
    require(!gpu::g_batch.prims.empty(), "sprite reached pending raster batch");
}

void consume_budget(ps2::Cpu &cpu, std::uint32_t, std::uint32_t) {
    cpu.budget = 0;
    ps2::preempt(cpu); // Same budget boundary used by generated code.
}

void read_guest_fifo(ps2::Cpu &cpu, std::uint32_t entry, std::uint32_t depth) {
    gs::read_image(guest_download.data(), 1);
    guest_read_completed = true;
    consume_budget(cpu, entry, depth);
}

void start_guest(ps2::UnitFn function = consume_budget) {
    static const std::uint16_t entries[] = {1};
    const ps2::UnitInfo unit{kEntry, 4, function, entries};
    ps2::register_units(&unit, 1);
    ps2::boot(kEntry, {});
}

void card_packet(const std::vector<std::uint8_t> &request, unsigned reply_size) {
    sio::write(0x1F808268, 0xC);
    sio::write(0x1F808200, 2u | (static_cast<unsigned>(request.size()) << 8) | (reply_size << 18));
    for (const auto byte : request) sio::write(0x1F808260, byte);
    for (unsigned i = 0; i < reply_size - 2; ++i) (void)sio::read(0x1F808264);
    require(sio::read(0x1F808264) == 0x2B && sio::read(0x1F808264) == 0x55, "card write acknowledged");
}

void dirty_card() {
    card_packet({0x81, 0x22, 7, 0, 0, 0, 0}, 9);
    std::vector<std::uint8_t> request{0x81, 0x42, 128};
    request.insert(request.end(), 128, 0x3C);
    request.push_back(0);
    card_packet(request, 134);
}

void queue_case(bool mtvu) {
    require(!ps2::halted() && !ps2::preempt(ps2::g_cpu), "healthy EE continues at the AOT budget boundary");
    queue::render().start(256);
    if (mtvu) {
        queue::vu().start(256);
        std::thread(ps2::run_vu_thread).detach();
    }
    gs::DisplayRegs regs{};
    std::array<std::uint8_t, 16> bytes;
    bytes.fill(0xA5);
    const auto prior = bytes;
    auto download = reinterpret_cast<std::uintptr_t>(bytes.data());
    ps2::state::Writer state;
    auto snapshot = reinterpret_cast<std::uintptr_t>(&state);
    std::atomic<bool> pressure{false}, posted{false};
    std::thread producer([&] {
        queue::post(queue::kVblank, 0, 0, nullptr, 0);
        queue::post(queue::kPresent, 0, 0, &regs, sizeof regs);
        queue::post(queue::kDownload, 1, 0, &download, sizeof download);
        queue::post(queue::kState, 0, 0, &snapshot, sizeof snapshot);
        const std::array<std::uint8_t, 112> padding{};
        pressure.store(true, std::memory_order_release);
        // Fill the render ring and, when present, its forwarding ring.
        for (unsigned i = 0; i < 8; ++i)
            queue::post(queue::kGifReset, 0, 0, padding.data(), padding.size());
        queue::post(queue::kStats, 0, 0, nullptr, 0);
        posted.store(true, std::memory_order_release);
    });
    while (!pressure.load(std::memory_order_acquire)) std::this_thread::yield();
    std::this_thread::sleep_for(25ms);
    require(!posted.load(std::memory_order_acquire), "producer reached queue backpressure");
    const auto pump = [] {
        require(gs::render_pending([](const gs::DisplayRegs &) {
            require(false, "a canceled frame reached presentation");
        }, 20.0) != ps2::Rendered::presented, "canceled frame signaled presentation");
    };
    std::thread consumer([&] {
        do {
            pump();
            queue::render().wait_for_work(2);
        } while (!posted.load(std::memory_order_acquire) || gs::g_stats_done.load() == 0);
    });
    producer.join();
    consumer.join();
    require(gs::render_failed() && gs::g_presented.load() == 1 && gs::g_downloads.load() == 1 &&
            gs::g_state_done.load() == 1 && gs::g_stats_done.load() == 1, "one acknowledgement per waiting command");
    require(bytes == prior && state.out.empty(), "canceled queues left borrowed outputs intact");
    require(queue::waited_ms(queue::Role::Emulation) > 0.0, "producer wait recorded");
    require(!ps2::halted() && ps2::preempt(ps2::g_cpu), "renderer failure requests AOT unwind before halt");
    std::fputs("[gs-stop] EE preempt observed renderer failure before halt\n", stderr);
    std::fprintf(stderr, "[gs-stop] queued checks passed: mtvu=%u, four acknowledgements, outputs untouched\n", unsigned(mtvu));
}

void runtime_case(std::string_view mode, const fs::path &directory) {
    const bool queued = mode != "headless";
    if (queued) gs::start_thread();
    const bool download = mode == "download";
    start_guest(download ? read_guest_fifo : consume_budget);
    if (download) {
        guest_download.fill(0xA5);
        // Retire the boot reset before admitting the guest's first FIFO read.
        gs::render_pending({}, 8.0);
        queue::role() = queue::Role::Emulation;
    }
    std::atomic<bool> closed{false};
    std::thread consumer;
    if (queued) consumer = std::thread([&] {
        while (!closed.load(std::memory_order_acquire)) {
            queue::Header request;
            const std::uint8_t *payload = nullptr;
            if (download && !gs::render_failed()) {
                if (!queue::render().peek(request, payload)) {
                    queue::render().wait_for_work(4);
                    continue;
                }
                require(request.type == queue::kDownload, "guest FIFO read reached the consumer");
                gs::fail_rendering(gs::RenderError("synthetic renderer failure during pending FIFO read"));
            }
            if (gs::render_pending([](const gs::DisplayRegs &) {}, 8.0) == ps2::Rendered::idle)
                queue::render().wait_for_work(4);
        }
    });
    ps2::g_options.max_frames = 2;
    if (mode == "state") {
        const auto path = directory / "existing.state";
        std::ofstream(path) << "existing snapshot";
        require(ps2::request_state_operation(false, path.string().c_str(), [](bool loading, bool success) {
            require(!loading && !success, "pending snapshot refused");
            ++state_callbacks;
        }), "snapshot request accepted");
    } else if (mode == "stats") {
        const auto dump = "0,1,0,1,1," + (directory / "vram.ppm").string();
        SDL_setenv("PS2_DUMP_VRAM", dump.c_str(), 1);
        ps2::halt("frame limit reached"); // Fault is produced by the final stats request.
    }
    const int result = ps2::run();
    closed.store(true, std::memory_order_release);
    if (consumer.joinable()) {
        queue::render().wake();
        consumer.join();
    }
    require(result == 1 && ps2::halt_reason() == gs::kRenderFailure, "renderer fault reached runtime result");
    if (download) {
        require(gs::g_downloads.load() == 1 && !guest_read_completed &&
                std::all_of(guest_download.begin(), guest_download.end(), [](auto value) { return value == 0xA5; }),
                "pending public FIFO read unwound without changing the destination");
    }
    if (mode == "state") {
        std::ifstream snapshot(directory / "existing.state");
        std::string text(std::istreambuf_iterator<char>{snapshot}, {});
        require(state_callbacks == 1 && text == "existing snapshot", "failed state retained original file");
        require(!ps2::request_state_operation(false, "unused", nullptr), "state requests closed at exit");
    }
    if (mode == "stats") require(!fs::exists(directory / "vram.ppm"), "no diagnostic read after failure");
    std::fprintf(stderr, "[gs-stop] runtime %.*s passed\n", int(mode.size()), mode.data());
}

int host_case(const fs::path &directory) {
    const auto card = directory / "synthetic.ps2";
    const std::string initial(kCardBytes, '\xA5');
    std::ofstream output(card, std::ios::binary);
    output.write(initial.data(), initial.size());
    output.close();
    require(bool(output), "create the original synthetic card");
    ps2::g_options.memcard_path = card.string();
    ps2::g_options.on_memcard_saved = [] { std::fputs("[gs-stop] card committed\n", stderr); };
    ps2::g_options.max_frames = 1;
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
    require(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) == 0, "initialize SDL dummy drivers");
    g_window = SDL_CreateWindow("synthetic graphics shutdown", 0, 0, 64, 64, 0);
    SDL_AudioSpec audio{}, have{};
    audio.freq = 48000;
    audio.format = AUDIO_S16SYS;
    audio.channels = 2;
    audio.samples = 256;
    audio.callback = audio_callback;
    audio.userdata = &g_audio_output;
    g_audio = SDL_OpenAudioDevice(nullptr, 0, &audio, &have, 0);
    require(g_window && g_audio, "open SDL dummy window/audio");
    return run_window([] {
        start_guest();
        ps2::set_audio_sink({}); // Provide an exact, prefill-short host PCM tail.
        std::array<std::int16_t, kTailFrames * 2> block{};
        block.fill(500);
        queue_audio(block.data(), kTailFrames);
        require(g_audio_output.queued() == kTailFrames && !g_audio_started, "PCM still pending before shutdown");
        dirty_card();
        return ps2::run();
    });
}
}

int main(int argc, char **argv) {
    if (argc != 3) return 2;
    const std::string_view mode = argv[1];
    const fs::path directory = argv[2];
    require(fs::create_directory(directory), "fresh fixture directory");
    SDL_setenv("PS2_GS", "off", 1);
    gs::init();
    if (mode != "host-ok" && mode != "download") force_raster_limit();
    if (mode == "host" || mode == "host-ok") return host_case(directory);
    if (mode == "queue" || mode == "queue-vu") queue_case(mode == "queue-vu");
    else if (mode == "state" || mode == "stats" || mode == "headless" || mode == "download")
        runtime_case(mode, directory);
    else return 2;
    std::fflush(nullptr);
    std::_Exit(0); // The original MTVU worker stays detached until process exit.
}
