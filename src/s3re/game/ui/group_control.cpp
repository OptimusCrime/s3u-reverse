// CGroupControl's construction and periodic tick (Dirk\dialog.cpp; layouts
// in re/ui_classes.md and screen_element_layout.h).
// All thiscall; a real C++ class with the virtual base CScreenElement
// (msvc6/virtual_base.h).
//
// CGroupControl::CGroupControl (0x0041a5a0): (RECT by value, most derived)
//   ret 0x14: most derived: vbptrs +4 = 0x655e70 and +0x3c (the group
//   part's) = 0x655e68, CScreenElement(rect) on +0xb8. CControl(rect, 0),
//   CScreenGroup(&rect, 0) on +0x38; vtables 0x655e64 (+0), 0x655e58
//   (+0x38), 0x655dd4 (the element), vtordisp vbtable[1] - 0xb4. EAX =
//   this.
// CGroupControl::OnTimer (0x00429f10, this = the group part's element; the
//   control's at this - 0x7c, the group's vbptr at this - 0xb4): OnTimer on
//   the control, then the group's slot 5 (0x416180, `xor al, al`) on its
//   virtual base; EAX = the group's vbtable address with AL = 0.
//
// Unwinding (b2-part4): when a callee throws, the original's EH frames
// destroy what was built, newest first, and the virtual base (~CScreenElement
// 0x4156b0) only when this constructor built it (most derived). Here: the
// CControl part (~CControl) around CScreenGroup's constructor.

#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/call.h"
#include "game/framework/exception_strings.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/leftover_register.h"
#include "msvc6/virtual_class.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/ui_constant_slots.cpp
std::uint32_t __fastcall CScreenElement_AcceptsFocus(ui::CScreenElement* self, void* edx);

namespace {

constexpr std::uintptr_t kElementSlot5 = 0x00416180;          // CScreenElement::AcceptsFocus (`xor al, al`)

}  // namespace

// Builds a control that is also a group.
ui::CGroupControl::CGroupControl(RECT place)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), kVbptrOffset, kCGroupControl_group),
                      S3RE_ORIGINAL_VBTABLE(this, kVbptrOffset, kCGroupControl)),
                     &place),
      CControl(place),
      CScreenGroup(&place) {
    S3RE_PART_FUNCTION(CGroupControl_ConstructPart, 28);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCGroupControl_group);
    S3RE_ORIGINAL_VTABLE(static_cast<CControl*>(this), kCGroupControl);
    S3RE_ORIGINAL_VTABLE(Element(), kCGroupControl_element);
}

extern "C" ui::CGroupControl* __fastcall CGroupControl_ConstructPart(ui::CGroupControl* self, S3RE_PART_EDX(void* edx) RECT place,
                                                                     std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds a control that is also a group of elements (list boxes,
// dropdowns, scroll bars).
s3re::game::ui::CGroupControl* __fastcall CGroupControl_Construct(ui::CGroupControl* control, void*, RECT rect, std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(control, mostDerived, KeptWords::kGroupVtable, [&] {
        return CGroupControl_ConstructPart(control, S3RE_PART_EDX(nullptr) rect, mostDerived);
    });
}

// Purpose: The periodic tick of a control that is also a group (list boxes,
// dropdowns, scroll bars): the control's tick, then the group's slot 5.
std::uint32_t __fastcall CGroupControl_OnTimer(ui::ElementThis<ui::CGroupControl>* self, void*) {
    auto* const control = ui::ObjectFromElement<ui::CGroupControl>(self);
    control->CControl::OnTimer();
    S3RE_CALL(kElementSlot5, CScreenElement_AcceptsFocus)(control->Element(), nullptr);
    // Slot 5 only clears AL; the rest of EAX is the vbtable address the
    // original loaded last.
    return msvc6::ByteOverLeftover(ui::Vbtable(control), 0);
}

S3RE_HOOK(0x0041a5a0, CGroupControl_Construct, decltype(&CGroupControl_Construct), Original_CGroupControl_Construct,
          CGroupControl_Construct);
S3RE_HOOK(0x00429f10, CGroupControl_OnTimer, decltype(&CGroupControl_OnTimer), Original_CGroupControl_OnTimer, CGroupControl_OnTimer);

}  // namespace s3re::game
