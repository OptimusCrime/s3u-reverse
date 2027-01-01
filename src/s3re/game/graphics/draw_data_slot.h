#pragma once

#include "game/graphics/draw_data_layout.h"

#include <atomic>
#include <memory>

namespace s3re::game {

// The place where the logic thread and the draw thread swap their draw data: one pointer, exchanged in one step
// (the original: InterlockedExchange on CConsoleThread +0x60). What is in it belongs to it.
class DrawDataSlot {
public:
    DrawDataSlot() = default;
    DrawDataSlot(const DrawDataSlot&) = delete;
    DrawDataSlot& operator=(const DrawDataSlot&) = delete;
    ~DrawDataSlot() { Exchange(nullptr); }

    // Purpose: puts `next` into the slot and returns the draw data that was there.
    std::unique_ptr<DrawDataView> Exchange(std::unique_ptr<DrawDataView> next) noexcept {
        return std::unique_ptr<DrawDataView>(data_.exchange(next.release()));
    }

    // What is in the slot now (only to compare it: the other thread may take it at any time).
    const DrawDataView* Peek() const noexcept { return data_.load(); }

private:
    std::atomic<DrawDataView*> data_ = nullptr;
};

}  // namespace s3re::game
