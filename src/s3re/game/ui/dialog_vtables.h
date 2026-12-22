#pragma once

// What the compiler generates around the dialogs' and controls' shared
// CScreenElement: the vtables and displacement correction a constructor
// and destructor store.

#include "game/ui/screen_element_layout.h"

#include <cstddef>
#include "msvc6/virtual_class.h"

#include <cstdint>

namespace s3re::game::ui {

// Stores the vtables of `Object` (its CControl, CScreenGroup and
// CScreenElement parts) and the displacement correction in front of the
// element: 0 in a complete object, the difference when it is a base.
template <typename Object>
void StoreOwnVtables(Object* object, std::uint32_t vtable, std::uint32_t groupVtable, std::uint32_t elementVtable) {
    msvc6::StoreVtableWord(object, vtable);
    msvc6::StoreVtableWord(static_cast<CScreenGroup*>(object), groupVtable);
    CScreenElement* const element = object->Element();
    msvc6::StoreVtableWord(element, elementVtable);
    reinterpret_cast<std::int32_t*>(element)[-1] = VtordispOf(object);
}

}  // namespace s3re::game::ui
