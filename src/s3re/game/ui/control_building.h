#pragma once

// What the constructors and destructors of the controls with the virtual
// base CScreenElement share (control.cpp, button.cpp, screen_group.cpp ...),
// as long as those classes are not real C++ classes. A constructor gets the
// object's start and a "most derived" flag (only the most derived class
// builds the virtual base and sets the vbtable pointer); destructors and
// virtual members get the CScreenElement part ("this" = object + the class's
// size).

#include "game/ui/screen_element_layout.h"
#include "msvc6/virtual_class.h"

#include <cstdint>

namespace s3re::game {

// Stores a class's vtables: its own at the object's start, the element's in
// the virtual base, and the displacement correction just before the base
// (how far the base lies from its place in a plain object of this class).
template <typename Object>
void StoreVtables(Object* object, std::uint32_t own, std::uint32_t element) {
    object->vtable = own;
    msvc6::StoreVtableWord(object->Element(), element);
    reinterpret_cast<std::int32_t*>(object->Element())[-1] =
        object->vbptr[1] - static_cast<std::int32_t>(sizeof(Object));
}

// The virtual base of a most derived object, which its constructor builds
// first: the vbtable pointer and the place of the element.
template <typename Object>
ui::CScreenElement* PlaceElement(Object* object, std::uint32_t vbtable) {
    object->vbptr = reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(vbtable));
    return reinterpret_cast<ui::CScreenElement*>(ui::ElementPlace(object));
}

// The virtual base destroyed while unwinding, when this constructor built it
// (the original's EH state 0 tests the "built" flag).
template <typename Object>
void DestroyBuiltElement(Object* object, std::uint32_t mostDerived) {
    if (mostDerived != 0) {
        reinterpret_cast<ui::CScreenElement*>(ui::ElementPlace(object))->Destroy();
    }
}

}  // namespace s3re::game
