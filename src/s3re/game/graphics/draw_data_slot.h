#pragma once

#include "common/word_size.h"
#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"

#include <atomic>
#include <cstdint>

namespace s3re::game {

// Documented exception (standalone stage 4): InterlockedExchange declares its
// slot and values as numbers (LONG). The logic thread and the draw thread
// swap their draw data through one shared pointer with it.
// docs/reimplementation_notes.md ("Documented exceptions").

// Purpose: puts `next` into the shared slot in one step and returns the draw
// data that was there.
__forceinline DrawDataView* ExchangeDrawData(DrawDataView** slot, DrawDataView* next) noexcept {
    return std::atomic_ref<DrawDataView*>(*slot).exchange(next);
}

}  // namespace s3re::game
