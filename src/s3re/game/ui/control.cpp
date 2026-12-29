// CControl's construction, destruction and timer tick (Dirk\dialog.cpp;
// layouts in re/ui_classes.md and screen_element_layout.h).
// All thiscall; a real C++ class with the virtual base CScreenElement
// (msvc6/virtual_base.h).
//
// CControl::CControl (0x00417fe0): (RECT by value, most derived) ret 0x14:
//   most derived: vbptr (+4) = 0x655d2c and CScreenElement(rect) 0x415660 on
//   +0x3c. Timer functor (+8) = 0, disabled (+0xc) = 0, the tooltip text
//   (+0x10) empty (its allocator byte = the low byte of the "most derived"
//   argument: the compiler let the allocator share that stack slot), the
//   tooltip (+0x20) = 0; timeGetTime() called twice, the second result is
//   the last movement time (+0x24). Then the vtables (own 0x655d28, the
//   element's 0x655ca4), the vtordisp before the virtual base (vbtable[1] -
//   0x38) and CScreenElement::SetRect 0x4156e0(rect). EAX = this. The mouse
//   fields (+0x28..+0x34) stay uninitialized.
// CControl::~CControl (0x004180a0): vtables and vtordisp as above; the
//   tooltip deleted through its slot 0 (flags 1); the tooltip text's
//   ~string inlined (as 0x401b60). EAX: callers don't use it.
// CControl::OnTimer (0x004183c0, vtable slot 21, the periodic tick): when
//   the mouse is inside (element +0x1d), the element is on a screen
//   (IsOffScreen 0x415840 false), no tooltip is open and the mouse hasn't
//   moved for 600 ms: ShowTooltip 0x418550 (this = the control). Then, with
//   a timer functor (+8): its slot 0 with the element (0 for a null
//   control) and AL = 1, else AL = 0 (only AL is defined).
//
// Unwinding (b2-part4): when a callee throws, the original's EH frames
// destroy what was built, newest first, and the virtual base (~CScreenElement
// 0x4156b0) only when this constructor built it (most derived). Here: the
// tooltip text (~string) around SetRect (FuncInfo 0x66ca60).

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/vtables.h"
#include "registration.h"
#include "game/globals.h"
#include "msvc6/string.h"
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
    tooltip_text.allocator = 0;  // (see CControl::Construct)
    tooltip_text.ptr = nullptr;
    tooltip_text.len = 0;
    tooltip_text.res = 0;
    tooltip = nullptr;
    Milliseconds();  // (called twice; the first result is unused)
    last_move_time = Milliseconds();
    framework::UndoOnUnwind([&] { SetRect(&place); },
                            [&] { tooltip_text.Destroy(); });  // state 1
}

// Closes the tooltip and frees its text.
ui::CControl::~CControl() noexcept(false) {
    if (tooltip != nullptr) {
        delete tooltip;  // its scalar deleting destructor
    }
    tooltip_text.Destroy();
}

// Purpose: Builds a control (the base of buttons, edit fields and dialogs):
// no tooltip yet, enabled, the movement clock started, placed at `rect`.
s3re::game::ui::CControl* ui::CControl::Construct(PixelRect rect) {
    return ::new (static_cast<void*>(this)) ui::CControl(rect);
}

// Purpose: A control's periodic tick: opens the tooltip once the mouse has
// rested on it for 600 ms, and runs its timer functor (animations, blinking
// cursors). Only AL is defined: 1 when a functor ran.
std::uint32_t ui::CControl::OnTimer() {
    if (Element()->mouse_inside != 0) {
        const auto offScreen = static_cast<std::uint8_t>(Element()->IsOffScreen());
        if (offScreen == 0 && tooltip == 0) {
            const std::uint32_t now = Milliseconds();
            if (static_cast<std::int32_t>(now - last_move_time) >= static_cast<std::int32_t>(kTooltipDelay)) {
                ShowTooltip();
            }
        }
    }
    if (timer_functor == 0) {
        return 0;
    }
    return (timer_functor->Invoke(Element()) & ~0xffu) | 1;
}

S3RE_METHOD(0x00417fe0, ui::CControl::Construct);
S3RE_METHOD(0x004183c0, ui::CControl::OnTimer);

}  // namespace s3re::game
