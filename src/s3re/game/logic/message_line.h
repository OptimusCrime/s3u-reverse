#pragma once

// One message line of the logic thread's message ring (re/logic_thread.md). The draw data holds a copy of the twenty
// lines (graphics/draw_data_layout.h), filled by PrepareDrawData and drawn by CDrawer::RenderMessageTexts.

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

struct MessageLine {
    std::u16string text;
    // ticks left (AgeMessages counts it down to 0); the text is drawn only when not 0
    std::int32_t lifetime;
    std::int32_t kind;
    std::uint8_t dirty;  // 1 = redraw the line (its rect is cleared)
    std::uint8_t pad19[3];
};

}  // namespace s3re::game
