// CButton's construction and destruction (Dirk\dialog.cpp; layouts in
// re/ui_classes.md and ui_control_fields.h). Its members: ui_button_scroll.cpp.
// All thiscall; a real C++ class with the virtual base CScreenElement
// (msvc6/virtual_base.h).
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

#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/vtables.h"
#include "hooks.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Builds a button: not pressed, no listeners.
CButton::CButton(RECT place, std::uint32_t isToggle)
    : CScreenElement(S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCButton)), CControl(place) {
    S3RE_PART_FUNCTION(CButton_ConstructPart, 32);
    S3RE_ORIGINAL_VTABLE(this, kCButton);
    S3RE_ORIGINAL_VTABLE(Element(), kCButton_element);
    click_functor = nullptr;
    press_functor = nullptr;
    state_functor = nullptr;
    command_id = 0;
    toggle = static_cast<std::uint8_t>(isToggle & 1);
    pressed = 0;
    checked = 0;
}

// Tells the state listener when the button is destroyed while pressed.
CButton::~CButton() noexcept(false) {
    S3RE_PART_FUNCTION(CButton_DestroyPart, 4);
    S3RE_ORIGINAL_VTABLE(this, kCButton);
    S3RE_ORIGINAL_VTABLE(Element(), kCButton_element);
    if (pressed != 0 && state_functor != nullptr) {
        state_functor->Invoke(Element());
    }
}

extern "C" CButton* __fastcall CButton_ConstructPart(CButton* self, S3RE_PART_EDX(void* edx) RECT place, std::uint32_t isToggle,
                                                     std::uint32_t mostDerived) noexcept(false);
extern "C" void __fastcall CButton_DestroyPart(ui::ElementThis<CButton>* self) noexcept(false);

// Purpose: Builds a push or toggle button (not pressed, no listeners).
s3re::game::CButton* __fastcall CButton_Construct(CButton* button, void*, RECT rect, std::uint32_t toggle,
                                            std::uint32_t mostDerived) {
    return CButton_ConstructPart(button, S3RE_PART_EDX(nullptr) rect, toggle, mostDerived);
}

// Purpose: Destroys a button; a button destroyed while pressed tells its
// state listener first.
void __fastcall CButton_Destroy(ui::ElementThis<CButton>* self, void*) {
    CButton_DestroyPart(self);
}

using ButtonConstructFn = decltype(&CButton_Construct);
S3RE_HOOK(0x0041a830, CButton_Construct, ButtonConstructFn, Original_CButton_Construct, CButton_Construct);
S3RE_HOOK(0x0041a900, CButton_Destroy, decltype(&CButton_Destroy), Original_CButton_Destroy, CButton_Destroy);

}  // namespace s3re::game
