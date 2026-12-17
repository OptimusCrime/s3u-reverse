#pragma once

// The Watcom vector classes (WCBareVectorBase<T> and the classes built on
// it: WCVectorBase, WCOrderedVectorBase, WCSortedVectorBase,
// WCValOrderedVector, WCPtrSortedVector, ...), as the game's many template
// instantiations compile them. Every instantiation has its own copy of the
// same code (own exception-unwind tables, so the linker didn't fold them);
// only the vtables and the element size differ. Layout:
//   +0x00 vtable
//   +0x04 0 after construction (not used by this code)
//   +0x08 data: the element block from the game's operator new
//   +0x0c capacity (elements allocated)
//   +0x10 filled: elements that hold a constructed value (signed)
//   +0x14 length (WCVectorBase and up; set to 0 by their constructors)
//   +0x18 grow: the growth step (WCVectorBase and up; a constructor argument)
// WCExcept (vtable 0x655438) is the root class; every destructor ends by
// storing its vtable. The library's error hooks are the empty function
// 0x59f200 (`ret`) in this build, and the destructors call it before
// freeing a block; we leave that call out.

#include "msvc6/game_heap.h"
#include "watcom/ptr_vector.h"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace s3re::game::lobby { struct StatusMessage; }

namespace s3re::watcom {

// The vectors' virtual functions, in the order of their vtables.
struct VectorVirtuals {
    virtual std::uint32_t DeletingDestructor(std::uint32_t flags) = 0;                        // +0x00
    virtual std::uint32_t LengthChanged(std::uint32_t length) = 0;                            // +0x04
    virtual std::uint32_t Equals(const void* a, const void* b) = 0;                           // +0x08
    virtual std::uint32_t Find(const void* value, std::uint32_t occurrence, void* index) = 0; // +0x0c
};

// The vector at an address, for calls through its vtable.
inline VectorVirtuals& VectorAt(std::uintptr_t vector) { return *reinterpret_cast<VectorVirtuals*>(vector); }

inline void PtrVector::LengthChanged() { Virtual().LengthChanged(0); }

struct VectorBase : PtrVector {
    std::uint32_t grow;

    // The library's find: for an ordered vector the first element equal to
    // *value from *index on; for a sorted one the mode says which
    // (sorted_find.cpp). Not 0: found, and its index is in *index.
    std::uint32_t Find(const void* value, std::uint32_t mode, void* index) {
        return Virtual().Find(value, mode, index);
    }
    std::uint32_t EqualElements(const void* a, const void* b) { return Virtual().Equals(a, b); }
    // The elements' ==, by their addresses.
    std::uint32_t EqualElements(std::uint32_t a, std::uint32_t b) {
        return Virtual().Equals(reinterpret_cast<const void*>(static_cast<std::uintptr_t>(a)),
                                reinterpret_cast<const void*>(static_cast<std::uintptr_t>(b)));
    }
};
static_assert(sizeof(VectorBase) == 0x1c, "must match the game's layout");

// A vector that knows its elements' class.
template <typename T>
struct ValueVector : VectorBase {
    using Element = T;
    T* Elements() const { return reinterpret_cast<T*>(static_cast<std::uintptr_t>(data)); }
    void SetElements(T* elements) { data = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(elements)); }
    // No check, unlike the library's operator[] (CheckedIndex).
    T& operator[](std::uint32_t index) const { return Elements()[index]; }
};

// Any of the vector structs (VectorBase, PtrVector) as the library's class.
template <typename Vector>
VectorVirtuals& VectorAt(const Vector& vector) {
    static_assert(!std::is_pointer_v<Vector>, "pass the vector, not a pointer to it");
    return *reinterpret_cast<VectorVirtuals*>(const_cast<Vector*>(&vector));
}

// WCBareVectorBase<T>(capacity): +4 = 0, the vtable, capacity, filled = 0,
// and a block of capacity * elementSize bytes (32-bit product; none for
// capacity 0; capacity = 0 when operator new returns null). The elements
// are not constructed (filled stays 0).
inline VectorBase* ConstructBareVector(VectorBase* self, std::uint32_t capacity, std::uint32_t elementSize,
                                       std::uint32_t vtable) {
    self->unk04 = 0;
    self->vtable = vtable;
    self->capacity = capacity;
    self->filled = 0;
    if (capacity == 0) {
        self->data = 0;
        return self;
    }
    self->data = reinterpret_cast<std::uintptr_t>(msvc6::GameOperatorNew(capacity * elementSize));
    if (self->data == 0) {
        self->capacity = 0;
    }
    return self;
}

// WCVectorBase<T>(capacity, grow) and the classes above it: the bare vector,
// then length = 0, grow, and the class's own vtable.
inline VectorBase* ConstructVector(VectorBase* self, std::uint32_t capacity, std::uint32_t grow,
                                   std::uint32_t elementSize, std::uint32_t bareVtable, std::uint32_t vtable) {
    ConstructBareVector(self, capacity, elementSize, bareVtable);
    self->length = 0;
    self->grow = grow;
    self->vtable = vtable;
    return self;
}

// ~WCBareVectorBase<T>: the vtable, then, if there is a block, each of the
// `filled` elements destroyed by `destroyElement(address)` (filled and the
// block re-read per element, as the original does) and the block freed;
// then the root vtable. EAX: operator delete's, or 0 without a block.
template <typename DestroyElement>
std::uint32_t DestroyVector(VectorBase* self, std::uint32_t vtable, std::uint32_t rootVtable,
                            std::uint32_t elementSize, DestroyElement destroyElement) {
    self->vtable = vtable;
    std::uint32_t result = self->data;
    if (result != 0) {
        for (std::int32_t i = 0; i < self->filled; ++i) {
            destroyElement(self->data + static_cast<std::uint32_t>(i) * elementSize);
        }
        result = msvc6::GameOperatorDelete(reinterpret_cast<void*>(self->data));
    }
    self->vtable = rootVtable;
    return result;
}

// The copy constructors (WCValOrderedVector(const&) and the like): every
// field from `from`, a new block of capacity * elementSize bytes when the
// capacity is positive (signed; operator new failing: filled = capacity =
// 0), the `filled` elements copied by copyElement(index, to, from) (filled
// re-read, each destination null-checked), length = from's when there is
// a block, else 0. The original first zeroes the fields; all of them are
// overwritten. EAX = self.
template <typename CopyElement>
VectorBase* CopyVector(VectorBase* self, const VectorBase* from, std::uint32_t vtable, std::uint32_t elementSize,
                       CopyElement copyElement) {
    self->vtable = vtable;
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(from->capacity) > 0) {
        self->data = reinterpret_cast<std::uintptr_t>(msvc6::GameOperatorNew(from->capacity * elementSize));
        if (self->data == 0) {
            self->filled = 0;
            self->capacity = 0;  // (then the library's empty error hook 0x59f200)
        } else {
            for (std::int32_t i = 0; i < self->filled; ++i) {
                const std::uint32_t to = self->data + static_cast<std::uint32_t>(i) * elementSize;
                if (to != 0) {
                    copyElement(i, to, from->data + static_cast<std::uint32_t>(i) * elementSize);
                }
            }
        }
    } else {
        self->data = 0;
    }
    self->grow = from->grow;
    self->length = self->data != 0 ? from->length : 0;
    return self;
}

// The checked operator[]'s index (IndexCheck, (index) ret 4, in each
// WCValOrderedVector instantiation): in range (0 <= index <= length - 1,
// signed): index. A non-empty vector: 0 for a negative index, else length -
// 1. An empty one: with capacity 0 the bare vector's resize(1)
// (`resizeOne()`; EAX 0 at once when it fails, else a length above 1
// (unsigned) clamped to 1), then the vector's slot 1 (offset 4) with 0,
// length = 1, EAX 0. The library's error-hook calls (the empty 0x59f200)
// are left out.
template <typename ResizeOne>
std::uint32_t CheckedIndex(VectorBase* self, std::int32_t index, ResizeOne resizeOne) {
    const auto last = static_cast<std::int32_t>(self->length - 1);
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (self->length != 0) {
        return index < 0 ? 0u : static_cast<std::uint32_t>(last);
    }
    if (self->capacity == 0) {
        if (resizeOne() == 0) {
            return 0;
        }
        if (self->length > 1) {
            self->length = 1;
        }
    }
    self->LengthChanged();
    self->length = 1;
    return 0;
}

}  // namespace s3re::watcom
