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

#include "common/word_size.h"
#include "game/call.h"
#include "msvc6/destructor_virtuals.h"
#include "msvc6/game_heap.h"
#include "watcom/ptr_vector.h"
#include "watcom/same_container.h"

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace s3re::game::lobby { struct StatusMessage; }

namespace s3re::watcom {

// The vectors' virtual functions, in the order of their vtables.
struct VectorVirtuals : msvc6::DestructorVirtuals {                                            // +0x00
    virtual std::uint32_t LengthChanged(std::uint32_t length) = 0;                            // +0x04
    virtual std::uint32_t Equals(const void* a, const void* b) = 0;                           // +0x08
    virtual std::uint32_t Find(const void* value, std::uint32_t occurrence, void* index) = 0; // +0x0c
};

inline void PtrVector::LengthChanged() { Virtual().LengthChanged(0); }

struct alignas(sizeof(void*) == 8 ? 8 : 0) VectorBase : PtrVector {
    std::uint32_t grow;

    // The library's find: for an ordered vector the first element equal to
    // *value from *index on; for a sorted one the mode says which
    // (sorted_find.cpp). Not 0: found, and its index is in *index.
    std::uint32_t Find(const void* value, std::uint32_t mode, void* index) {
        return Virtual().Find(value, mode, index);
    }
    // The elements' ==, by their addresses.
    std::uint32_t EqualElements(const void* a, const void* b) { return Virtual().Equals(a, b); }
};
static_assert(sizeof(void*) != 4 || sizeof(VectorBase) == 0x1c, "must match the game's layout");

// watcom/vector_insert.cpp, watcom/vector_copies.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, const void* value);
std::uint32_t __fastcall DwordVector_Assign(VectorBase* self, void*, const VectorBase* from);
void __fastcall VectorBaseCopy_4732f0(VectorBase* self, void* edx, const VectorBase* from);  // watcom/skiplist_nodes2.cpp

#if S3RE_64BIT()
// What the original does with the functions of a vector of dwords, for
// elements of a pointer's size (watcom/vector_insert.cpp, vector_copies.cpp).
std::uint32_t __fastcall ResizePointers(PtrVector* self, void*, std::uint32_t n);
std::uint32_t InsertPointerAt(VectorBase* self, std::int32_t index, const void* value);
std::uint32_t AssignPointers(VectorBase* self, const VectorBase* from);
void CopyPointers(VectorBase* self, const VectorBase* from);
std::uint32_t PointerIndex(VectorBase* self, std::int32_t index);
#endif

// The bare resize of a vector of pointers, for code that takes it as a
// function.
inline PtrVectorResizeFn PointerVectorResize() {
#if S3RE_64BIT()
    return &ResizePointers;
#else
    return S3RE_CALL(0x00429a00, PtrVector_Resize);
#endif
}

// A vector of pointers to T (WCVal...Vector<T*>, WCPtr...Vector<T>). Its
// functions hide VectorBase's, which are those of a vector of dwords: in
// 32 bits they are the same.
template <typename T>
struct PointerVector : VectorBase {
    T** Elements() const { return static_cast<T**>(data); }
    // No check, unlike the library's operator[] (Index).
    T*& operator[](std::uint32_t index) const { return Elements()[index]; }
    // The library's find for the pointer itself (its address is passed).
    std::uint32_t Find(const T* const* value, std::uint32_t mode, void* index) {
        return VectorBase::Find(value, mode, index);
    }
    void Words() const = delete;  // (Elements)

#if S3RE_64BIT()
    std::uint32_t Resize(std::uint32_t n) { return ResizePointers(this, nullptr, n); }
    std::uint32_t ResizeClampLength(std::uint32_t n) {
        const std::uint32_t done = ResizePointers(this, nullptr, n);
        if (done != 0 && length > n) {
            length = n;
        }
        return done;
    }
    std::uint32_t Index(std::int32_t index) { return PointerIndex(this, index); }
    std::uint32_t OwnIndex(std::int32_t index) { return PointerIndex(this, index); }
    template <typename U>
    std::uint32_t InsertAt(std::uint32_t index, U* const* value) {
        static_assert(std::is_same_v<U, T> || std::is_void_v<T>);  // (a WCPtr...Vector's elements are void*)
        return InsertPointerAt(this, static_cast<std::int32_t>(index), value);
    }
    std::uint32_t Assign(const PointerVector* from) { return AssignPointers(this, from); }
    void CopyPart(const PointerVector* from) { CopyPointers(this, from); }
#else
    std::uint32_t Resize(std::uint32_t n) { return VectorBase::Resize(n); }
    std::uint32_t ResizeClampLength(std::uint32_t n) { return VectorBase::ResizeClampLength(n); }
    std::uint32_t Index(std::int32_t index) { return VectorBase::Index(index); }
    // Index through our own function also in the injected build, where the
    // original has the check inlined.
    std::uint32_t OwnIndex(std::int32_t index) { return PtrVector_Index(this, nullptr, index); }
    template <typename U>
    std::uint32_t InsertAt(std::uint32_t index, U* const* value) {
        static_assert(std::is_same_v<U, T> || std::is_void_v<T>);  // (a WCPtr...Vector's elements are void*)
        return S3RE_CALL(0x00428d10, WordVectorInsertAt)(this, nullptr, static_cast<std::int32_t>(index), value);
    }
    std::uint32_t Assign(const PointerVector* from) {
        return S3RE_CALL(0x00463ab0, DwordVector_Assign)(this, nullptr, from);
    }
    // Assign without the length and the growth step.
    void CopyPart(const PointerVector* from) { S3RE_CALL(0x004732f0, VectorBaseCopy_4732f0)(this, nullptr, from); }
#endif
};
static_assert(sizeof(PointerVector<void>) == sizeof(VectorBase));

// The plain struct of a vector of T.
template <typename T>
struct PlainVectorOf {
    using Type = VectorBase;
};
template <typename T>
struct PlainVectorOf<T*> {
    using Type = PointerVector<T>;
};

// A vector that knows its elements' class.
template <typename T>
struct ValueVector : PlainVectorOf<T>::Type {
    using Element = T;
    T* Elements() const { return static_cast<T*>(this->data); }
    void SetElements(T* elements) { this->data = elements; }
    // No check, unlike the library's operator[] (CheckedIndex).
    T& operator[](std::uint32_t index) const { return Elements()[index]; }
};

// Any of the vector structs (VectorBase, PtrVector) as the library's class.
template <typename Vector>
VectorVirtuals& VectorAt(const Vector& vector) {
    static_assert(!std::is_pointer_v<Vector>, "pass the vector, not a pointer to it");
    static_assert(std::is_base_of_v<PtrVector, Vector>, "a Watcom vector struct, not an address");
    return *SameContainer<VectorVirtuals>(const_cast<Vector*>(&vector));
}

// The copy constructors (WCValOrderedVector(const&) and the like): every
// field from `from`, a new block of capacity * elementSize bytes when the
// capacity is positive (signed; operator new failing: filled = capacity =
// 0), the `filled` elements copied by copyElement(index, void* to, const void* from) (filled
// re-read, each destination null-checked), length = from's when there is
// a block, else 0. The original first zeroes the fields; all of them are
// overwritten. EAX = self.
template <typename CopyElement>
VectorBase* CopyVector(VectorBase* self, const VectorBase* from, std::uintptr_t vtable, std::uint32_t elementSize,
                       CopyElement copyElement) {
    self->vtable = vtable;
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(from->capacity) > 0) {
        self->data = msvc6::GameOperatorNew(from->capacity * elementSize);
        if (self->data == nullptr) {
            self->filled = 0;
            self->capacity = 0;  // (then the library's empty error hook 0x59f200)
        } else {
            for (std::int32_t i = 0; i < self->filled; ++i) {
                void* const to = self->BytesAt(static_cast<std::uint32_t>(i), elementSize);
                if (to != nullptr) {
                    copyElement(i, to, static_cast<const void*>(from->BytesAt(static_cast<std::uint32_t>(i), elementSize)));
                }
            }
        }
    } else {
        self->data = nullptr;
    }
    self->grow = from->grow;
    self->length = self->data != nullptr ? from->length : 0;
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
