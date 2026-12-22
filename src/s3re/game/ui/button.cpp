// CButton's construction and destruction (Dirk\dialog.cpp; layouts in
// re/ui_classes.md and ui_control_fields.h). Its members: ui_button_scroll.cpp.
// All thiscall; the class derives virtually from CScreenElement: how its
// constructor and destructor get at it is in control_building.h.
//
// CButton::CButton (0x0041a830): (RECT by value, toggle, most derived) ret
//   0x18: most derived: vbptr = 0x655f04 and CScreenElement() 0x415610 on
//   +0x50. CControl(rect, 0); +0x38..+0x44 = 0 (click functor, the state
//   functor +0x40, command id +0x44), toggle (+0x48) = the argument's bit 0,
//   pressed (+0x49) and checked (+0x4a) = 0; vtables 0x655f00 / 0x655e7c,
//   vtordisp vbtable[1] - 0x4c. EAX = this.
// CButton::~CButton (0x0041a900, this = +0x50): vtables and vtordisp as
//   above; a pressed button with a state functor calls its slot 0 with the
//   element (0 for a null button); then ~CControl (this - 0x14). EAX = its.
//
// Unwinding (b2-part4): when a callee throws, the original's EH frames
// destroy what was built, newest first, and the virtual base (~CScreenElement
// 0x4156b0) only when this constructor built it (most derived). Here: only
// the base.

#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/vtables.h"
#include "hooks.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/control.cpp
void __fastcall CControl_Destroy(ui::ElementThis<ui::CControl>* self, void*);

namespace {

constexpr std::uintptr_t kControlDestroy = 0x004180a0;        // CControl::~CControl (ours)

}  // namespace

// Purpose: Builds a push or toggle button (not pressed, no listeners).
s3re::game::CButton* __fastcall CButton_Construct(CButton* button, void*, RECT rect, std::uint32_t toggle,
                                            std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        PlaceElement(button, vbtables::kCButton)->Construct();
    }
    framework::UndoOnUnwind([&] { button->CControl::Construct(rect, 0); },
                            [&] { DestroyBuiltElement(button, mostDerived); });
    button->click_functor = 0;
    button->press_functor = 0;
    button->state_functor = 0;
    button->command_id = 0;
    button->toggle = static_cast<std::uint8_t>(toggle & 1);
    button->pressed = 0;
    button->checked = 0;
    StoreVtables(button, vtables::kCButton, vtables::kCButton_element);
    return button;
}

// Purpose: Destroys a button; a button destroyed while pressed tells its
// state listener first.
void __fastcall CButton_Destroy(ui::ElementThis<CButton>* self, void*) {
    auto* const button = ui::ObjectFromElement<CButton>(self);
    StoreVtables(button, vtables::kCButton, vtables::kCButton_element);
    if (button->pressed != 0 && button->state_functor != 0) {
        button->state_functor->Invoke(button->Element());
    }
    S3RE_CALL(kControlDestroy, CControl_Destroy)(ui::ElementPlace<ui::CControl>(button), nullptr);
}

using ButtonConstructFn = decltype(&CButton_Construct);
S3RE_HOOK(0x0041a830, CButton_Construct, ButtonConstructFn, Original_CButton_Construct, CButton_Construct);
S3RE_HOOK(0x0041a900, CButton_Destroy, decltype(&CButton_Destroy), Original_CButton_Destroy, CButton_Destroy);

}  // namespace s3re::game
