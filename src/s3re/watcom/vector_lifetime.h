#pragma once

// What the constructors and destructors of the game's Watcom vectors do, one
// file per family of element types (watcom/vectors_*.cpp). Each address is
// its own copy of the template code; only the vtables, the element size and
// the way an element is destroyed differ, so every hook there is a short
// wrapper around the helpers here and in watcom/vector_base.h (the layout).
//
// Destructors (thiscall, no arguments): vtable = WCBareVectorBase<T>; if
// data: the empty error hook 0x59f200, each of the `filled` elements
// destroyed (filled and data re-read per element; nothing for trivially
// destructible elements), operator delete(data); vtable = WCExcept 0x655438.
// EAX = operator delete's, or 0 without a block. (The derived classes' own
// vtables are not stored: the first store is the bare base's.)
//
// (capacity, grow) constructors, ret 8, EAX = this: +4 = 0, vtable =
// WCBareVectorBase<T>, capacity, filled = 0, data = operator
// new(capacity * size) (none for 0; capacity = 0 if it returns null),
// length = 0, +0x18 = grow, then the class's own vtable.
// (capacity) constructors, ret 4, EAX = this: the bare part only.
//
// Copy constructors (from) ret 4, EAX = this: CopyVector in vector_base.h.

#include "game/framework/virtuals.h"
#include "game/vtables.h"
#include "msvc6/string.h"
#include "watcom/value_vector.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <new>

namespace s3re::watcom {

// The hooked constructors and destructors of a converted vector class: the
// class's own, in place. (EAX of the destructors: operator delete's, which no
// caller reads; 0 as without a block.)
template <typename Vector, typename... Arguments>
VectorBase* ConstructVectorOf(VectorBase* self, Arguments... arguments) {
    return (::new (static_cast<void*>(self)) Vector(arguments...))->Plain();
}
// A (capacity) constructor: the abstract WCBareVectorBase<T>'s alone, which
// leaves its own vtable (novtable: this class stores none) and touches
// nothing above it.
template <typename T>
struct __declspec(novtable) BareVectorPart : WCBareVectorBase<T> {
    explicit BareVectorPart(std::uint32_t capacity) : WCBareVectorBase<T>(capacity) {}
    ~BareVectorPart() noexcept(false) override {}
};
template <typename T>
VectorBase* ConstructBareVectorOf(VectorBase* self, std::uint32_t capacity) {
    ::new (static_cast<void*>(self)) BareVectorPart<T>(capacity);
    return self;
}
template <typename Vector>
std::uint32_t DestroyVectorOf(VectorBase* self) {
    DestroyInPlace(VectorOf<Vector>(self));
    return 0;
}

// The same for the vectors not converted yet, by their vtable constants.
// Elements without a destructor.
inline std::uint32_t DestroyTrivialVector(VectorBase* self, std::uint32_t vtable) {
    return DestroyVector(self, vtable, game::vtables::kWCExcept, 0, [](void*) {});
}

// Each element through its own vtable's slot 0 (the scalar deleting
// destructor), flags 0: destroy, don't free.
inline std::uint32_t DestroyVirtualElementVector(VectorBase* self, std::uint32_t vtable, std::uint32_t elementSize) {
    return DestroyVector(self, vtable, game::vtables::kWCExcept, elementSize, [](void* element) {
        game::framework::DestructorOf(element).DeletingDestructor(0);
    });
}

// Each element destroyed by its own class's destructor: CListView's
// columns (~CColumn 0x4275e0) and lines (~CLine 0x4277d0).
template <typename Element>
std::uint32_t DestroyDirectElementVector(VectorBase* self, std::uint32_t vtable) {
    return DestroyVector(self, vtable, game::vtables::kWCExcept, sizeof(Element),
                         [](void* element) { static_cast<Element*>(element)->Destroy(); });
}

// Each element's string members destroyed in the given order.
template <typename Element, msvc6::String Element::*... Strings>
std::uint32_t DestroyStringElementVector(VectorBase* self, std::uint32_t vtable) {
    return DestroyVector(self, vtable, game::vtables::kWCExcept, sizeof(Element), [](void* element) {
        (msvc6::String_Destroy(&(static_cast<Element*>(element)->*Strings), nullptr), ...);
    });
}

}  // namespace s3re::watcom
