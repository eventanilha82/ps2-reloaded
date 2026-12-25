// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "common/MRCHelpers.h"
#include <QuartzCore/CAMetalLayer.h>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <dispatch/dispatch.h>
#include <memory>
#include <mutex>
#include <utility>

namespace Host {
bool IsPresentationAvailable();
std::uint64_t PresentationEpoch();
}

namespace ps2::gs {
// Called by the GS owner. One request can be pending per surface. The worker
// retains the layer and its slot, never the renderer or the AppKit window.
class MetalDrawableHandoff {
public:
    void request(CAMetalLayer* layer) {
        const auto epoch = Host::PresentationEpoch();
        if (!layer || !epoch) return;
        if (!slot_) slot_ = std::make_shared<Slot>();
        auto slot = slot_;
        std::lock_guard lock(slot->mutex);
        if (slot->ready_epoch != epoch) slot->ready = nullptr;
        if (slot->pending_epoch || slot->ready) return;
        const auto generation = slot->generation;
        slot->pending_epoch = epoch;
        slot->pending_generation = generation;
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INTERACTIVE, 0), ^{
            @autoreleasepool {
                MRCOwned<id<CAMetalDrawable>> drawable;
                bool current;
                {
                    std::lock_guard lock(slot->mutex);
                    current = generation == slot->generation && epoch == Host::PresentationEpoch();
                }
                if (current) drawable = MRCRetain([layer nextDrawable]);
                {
                    std::lock_guard lock(slot->mutex);
                    if (drawable && generation == slot->generation && epoch == Host::PresentationEpoch()) {
                        slot->ready = std::move(drawable);
                        slot->ready_epoch = epoch;
                    }
                    slot->pending_epoch = 0;
                }
                slot->wake.notify_one();
            }
        });
    }

    MRCOwned<id<CAMetalDrawable>> take(CAMetalLayer* layer) {
        request(layer);
        if (!slot_) return {};
        auto& slot = *slot_;
        std::unique_lock lock(slot.mutex);
        const auto current_request = [&slot] {
            return slot.pending_epoch && slot.pending_epoch == Host::PresentationEpoch() &&
                slot.pending_generation == slot.generation;
        };
        // Keep one acquisition in flight per layer. An invalidated request can
        // still be blocked in nextDrawable and cannot produce a usable drawable.
        if (current_request())
            slot.wake.wait_for(lock, std::chrono::milliseconds(8), [&] { return !current_request(); });
        if (slot.ready_epoch != Host::PresentationEpoch()) slot.ready = nullptr;
        return std::move(slot.ready);
    }

    void invalidate() {
        if (!slot_) return;
        std::lock_guard lock(slot_->mutex);
        ++slot_->generation;
        slot_->ready = nullptr;
    }

    void detach() {
        invalidate();
        slot_.reset();
    }

private:
    struct Slot {
        std::mutex mutex;
        std::condition_variable wake;
        MRCOwned<id<CAMetalDrawable>> ready;
        std::uint64_t generation = 0, ready_epoch = 0;
        std::uint64_t pending_epoch = 0, pending_generation = 0;
    };

    std::shared_ptr<Slot> slot_;
};
} // namespace ps2::gs
