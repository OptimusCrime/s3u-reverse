// CControl, the base of everything the mouse and keyboard act on: construction and its timer tick.

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/strings.h"
#include "registration.h"
#include "game/globals.h"
#include "system/clock.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kTooltipDelay = 600;  // ms without mouse movement

}  // namespace

// Builds a control: no tooltip yet, enabled, the movement clock started,
// placed at `place`. The mouse fields stay as they were.
ui::CControl::CControl(PixelRect place) : CScreenElement(&place) {
    timer_functor = nullptr;
    disabled = 0;
    Milliseconds();  // (called twice; the first result is unused)
    last_move_time = Milliseconds();
    SetRect(&place);
}

// (Closes the tooltip and frees its text.)
// 0x4180a0
ui::CControl::~CControl() noexcept(false) = default;

// A control's periodic tick: opens the tooltip once the mouse has rested on it for 600 ms, and runs its timer functor
// (animations, blinking cursors).
std::uint32_t ui::CControl::OnTimer() {
    if (Element()->mouse_inside != 0) {
        const auto offScreen = static_cast<std::uint8_t>(Element()->IsOffScreen());
        if (offScreen == 0 && tooltip == nullptr) {
            const std::uint32_t now = Milliseconds();
            if (static_cast<std::int32_t>(now - last_move_time) >= static_cast<std::int32_t>(kTooltipDelay)) {
                ShowTooltip();
            }
        }
    }
    if (timer_functor == nullptr) {
        return 0;
    }
    return (timer_functor->Invoke(Element()) & ~0xffu) | 1;
}

S3RE_METHOD(0x00417fe0, ui::CControl::CControl);
S3RE_METHOD(0x004183c0, ui::CControl::OnTimer);

}  // namespace s3re::game
