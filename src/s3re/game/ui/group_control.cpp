// CGroupControl's construction and periodic tick (Dirk\dialog.cpp; layouts
// in re/ui_classes.md and screen_element_layout.h).
// All thiscall; the class derives virtually from CScreenElement: how its
// constructor and destructor get at it is in control_building.h.
//
// CGroupControl::CGroupControl (0x0041a5a0): (RECT by value, most derived)
//   ret 0x14: most derived: vbptrs +4 = 0x655e70 and +0x3c (the group
//   part's) = 0x655e68, CScreenElement(rect) on +0xb8. CControl(rect, 0),
//   CScreenGroup(&rect, 0) on +0x38; vtables 0x655e64 (+0), 0x655e58
//   (+0x38), 0x655dd4 (the element), vtordisp vbtable[1] - 0xb4. EAX =
//   this.
// CGroupControl::Tick (0x00429f10, this = the group part's element; the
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

// Purpose: Builds a control that is also a group of elements (list boxes,
// dropdowns, scroll bars).
s3re::game::ui::CGroupControl* __fastcall CGroupControl_Construct(ui::CGroupControl* control, void*, RECT rect, std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        control->CScreenGroup::vbptr =
            reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(vbtables::kCGroupControl_group));
        PlaceElement(control, vbtables::kCGroupControl)->ConstructRect(&rect);
    }
    framework::UndoOnUnwind(
        [&] {
            control->CControl::Construct(rect, 0);
            framework::UndoOnUnwind(
                [&] {
                    control->CScreenGroup::Construct(&rect, 0);
                },
                [&] { control->CControl::Destroy(); });  // state 1
        },
        [&] { DestroyBuiltElement(control, mostDerived); });  // state 0
    control->CScreenGroup::vtable = vtables::kCGroupControl_group;
    StoreVtables(control, vtables::kCGroupControl, vtables::kCGroupControl_element);
    return control;
}

// Purpose: The periodic tick of a control that is also a group (list boxes,
// dropdowns, scroll bars): the control's tick, then the group's slot 5.
std::uint32_t __fastcall CGroupControl_Tick(ui::ElementThis<ui::CGroupControl>* self, void*) {
    auto* const control = ui::ObjectFromElement<ui::CGroupControl>(self);
    control->CControl::OnTimer();
    S3RE_CALL(kElementSlot5, CScreenElement_AcceptsFocus)(control->Element(), nullptr);
    // Slot 5 only clears AL; the rest of EAX is the vbtable address the
    // original loaded last.
    return msvc6::ByteOverLeftover(control->vbptr, 0);
}

S3RE_HOOK(0x0041a5a0, CGroupControl_Construct, decltype(&CGroupControl_Construct), Original_CGroupControl_Construct,
          CGroupControl_Construct);
S3RE_HOOK(0x00429f10, CGroupControl_Tick, decltype(&CGroupControl_Tick), Original_CGroupControl_Tick, CGroupControl_Tick);

}  // namespace s3re::game
