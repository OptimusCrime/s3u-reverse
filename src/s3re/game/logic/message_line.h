#pragma once

// One message line of the logic thread's message ring (0x1c bytes;
// re/logic_thread.md). The draw data holds a copy of the twenty lines
// (graphics/draw_data_layout.h), filled by PrepareDrawData 0x51f110 with
// MessageLine::Assign 0x523330 and drawn by CDrawer::RenderMessageTexts
// 0x4d82b0.

#include "msvc6/wstring.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

#pragma pack(push, 1)
struct MessageLine {
    msvc6::WString text;       // +0x00
    std::int32_t lifetime;     // +0x10 ticks left (AgeMessages counts it down to 0); the text is drawn only when not 0
    std::int32_t kind;         // +0x14
    std::uint8_t dirty;        // +0x18 1 = redraw the line (its rect is cleared)
    std::uint8_t pad19[3];
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || sizeof(MessageLine) == 0x1c);
static_assert(sizeof(void*) != 4 || offsetof(MessageLine, lifetime) == 0x10);
static_assert(sizeof(void*) != 4 || offsetof(MessageLine, dirty) == 0x18);

}  // namespace s3re::game
