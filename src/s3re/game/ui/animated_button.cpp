#include "game/ui/screen_element.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "registration.h"
#include "game/graphics/gfx_layout.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr int kNoFrame = -1;

}  // namespace

// Shows the first sequence's last frame.
ui::CAnimatedButton::CAnimatedButton(const PixelRect& place, int isToggle, int a, int b, int c, int d)
    : CButton(place, isToggle) {
    state = 0;
    frame = 0;
    sequences[0] = a;
    sequences[1] = b;
    sequences[2] = d;  // (swapped in the original)
    sequences[3] = c;
    const int sequence = sequences[state];
    if (sequence == kNoFrame) {
        frame = kNoFrame;
        return;
    }
    auto* const graphics = Dialog_GraphicsData();
    frame = graphics->SequenceFrameCount(sequence) - 1;
}

S3RE_METHOD(0x0041b0a0, ui::CAnimatedButton::CAnimatedButton);

}  // namespace s3re::game
