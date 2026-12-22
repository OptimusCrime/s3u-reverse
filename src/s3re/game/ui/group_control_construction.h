#pragma once

// What the constructors of the controls derived from CGroupControl (dialogs,
// lists, scroll bars, ...) share: the virtual base a most derived object
// builds first, the vtables stored at the end, and the unwinding of both
// when a later step throws.

#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "msvc6/virtual_class.h"

#include <cstdint>

namespace s3re::game::ui {

// The vbtable pointers of the control and of its CScreenGroup part, then the
// element itself.
template <typename Control>
void BuildVirtualBase(Control* control, std::uint32_t vbtable, std::uint32_t groupVbtable) {
    control->vbptr = reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(vbtable));
    static_cast<CScreenGroup*>(control)->vbptr =
        reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(groupVbtable));
    reinterpret_cast<CScreenElement*>(ElementPlace(control))->Construct();
}

// The element's vtable and the displacement correction before it (0 in a
// complete object).
template <typename Control>
void StoreElementVtable(Control* control, std::uint32_t element) {
    msvc6::StoreVtableWord(control->Element(), element);
    reinterpret_cast<std::int32_t*>(control->Element())[-1] =
        control->vbptr[1] - static_cast<std::int32_t>(sizeof(Control));
}

template <typename Control>
void StoreVtables(Control* control, std::uint32_t own, std::uint32_t group, std::uint32_t element) {
    control->vtable = own;
    static_cast<CScreenGroup*>(control)->vtable = group;
    StoreElementVtable(control, element);
}

// Unwinding: the CGroupControl part from state 1 on, the virtual base from
// state 0 on if this constructor built it.
template <typename Control>
void UnwindGroupControl(Control* control, int state, bool builtBase) {
    if (state >= 1) {
        control->CGroupControl::Destroy();
    }
    if (state >= 0 && builtBase) {
        reinterpret_cast<CScreenElement*>(ElementPlace(control))->Destroy();
    }
}

}  // namespace s3re::game::ui
