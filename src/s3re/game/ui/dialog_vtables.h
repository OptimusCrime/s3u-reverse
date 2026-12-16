#pragma once

// What the compiler generates around the dialogs' and controls' shared
// CScreenElement: the vtables and displacement correction a constructor
// and destructor store, and the "this" a destructor gets.

#include "game/ui/screen_element_layout.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::ui {

// Stores the vtables of `Object` (its CControl, CScreenGroup and
// CScreenElement parts) and the displacement correction in front of the
// element: 0 in a complete object, the difference when it is a base.
template <typename Object>
void StoreOwnVtables(Object* object, std::uint32_t vtable, std::uint32_t groupVtable, std::uint32_t elementVtable) {
    object->vtable = vtable;
    object->CScreenGroup::vtable = groupVtable;
    object->Element()->vtable = elementVtable;
    CScreenElement* const element = object->Element();
    const auto displacement = static_cast<std::int32_t>(reinterpret_cast<std::uintptr_t>(element) -
                                                        reinterpret_cast<std::uintptr_t>(&object->vbptr));
    reinterpret_cast<std::int32_t*>(element)[-1] = displacement - static_cast<std::int32_t>(sizeof(Object));
}

// MSVC passes a destructor not the object but the place where its virtual
// base (the CScreenElement) lies in a complete object of that class: after
// the object and the displacement correction.
template <typename Object>
std::uintptr_t DestructorThis(Object* object) {
    return reinterpret_cast<std::uintptr_t>(object) + sizeof(Object) + sizeof(std::int32_t);
}
template <typename Object>
Object* ObjectOfDestructor(std::uintptr_t self) {
    return reinterpret_cast<Object*>(self - sizeof(std::int32_t) - sizeof(Object));
}

}  // namespace s3re::game::ui
