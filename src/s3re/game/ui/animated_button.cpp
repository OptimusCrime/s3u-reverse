#include "game/ui/screen_element.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "registration.h"
#include "game/graphics/gfx_layout.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kNoFrame = 0xffffffffu;

}  // namespace

// Shows the first sequence's last frame.
ui::CAnimatedButton::CAnimatedButton(const PixelRect* place, std::uint32_t isToggle, std::uint32_t a, std::uint32_t b,
                                     std::uint32_t c, std::uint32_t d)
    : CButton(*place, isToggle) {
    state = 0;
    frame = 0;
    sequences[0] = a;
    sequences[1] = b;
    sequences[2] = d;  // (swapped in the original)
    sequences[3] = c;
    const std::uint32_t sequence = sequences[state];
    if (sequence == kNoFrame) {
        frame = kNoFrame;
        return;
    }
    auto* const graphics = Dialog_GraphicsData();
    frame = graphics->SequenceFrameCount(sequence) - 1;
}

S3RE_METHOD(0x0041b0a0, ui::CAnimatedButton::CAnimatedButton);

}  // namespace s3re::game
