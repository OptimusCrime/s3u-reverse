#pragma once

// The Watcom vectors of strings and of integers (WCValOrderedVector<String>,
// WCValSortedVector<int> ...) with the operations the menus use on them.
// They are VectorBase objects; which class a vector is shows only in its
// vtable.

#include "game/call.h"
#include "msvc6/string.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstdint>

namespace s3re::watcom {
struct IntVector;
struct StringVector;
}  // namespace s3re::watcom

namespace s3re::game {
// framework/framework_small.cpp, ui/ui_list_vectors.cpp
std::uint32_t __fastcall WCIntVector_Construct(watcom::IntVector* self, void*, std::uint32_t capacity, std::uint32_t b);
std::uint32_t __fastcall WCIntVector_Destroy(void* self, void*);
std::uint32_t __fastcall WCValOrderedVector_String_IndexCheck(watcom::VectorBase* self, void*, std::int32_t index);
}  // namespace s3re::game

namespace s3re::watcom {

// watcom/string_vector.cpp, watcom/vector_insert.cpp
std::uint32_t __fastcall StringVector_InsertAt(PtrVector* self, void*, std::int32_t index, const msvc6::String* value);
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void*, std::uint32_t n);
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, std::uint32_t value);
// watcom/vector_copies.cpp
std::uint32_t __fastcall DwordVector_Assign(VectorBase* self, void*, const VectorBase* from);

struct StringVector : VectorBase {
    // operator[]: an index out of range gives the first or last string.
    const msvc6::String* At(std::uint32_t index) {
        const std::uint32_t at = S3RE_CALL(0x00428c80, game::WCValOrderedVector_String_IndexCheck)(
            this, nullptr, static_cast<std::int32_t>(index));
        return Strings() + at;
    }
    std::uint32_t InsertAt(std::uint32_t index, const msvc6::String* value) {
        return S3RE_CALL(0x004148a0, StringVector_InsertAt)(AsPointers(), nullptr, static_cast<std::int32_t>(index),
                                                            value);
    }
    void Append(const msvc6::String* value) { InsertAt(length, value); }
    void Clear() {
        S3RE_CALL(0x0040a580, StringVector_Resize)(AsPointers(), nullptr, 0);
        length = 0;
    }
    msvc6::String* Strings() const { return reinterpret_cast<msvc6::String*>(static_cast<std::uintptr_t>(data)); }

private:
    PtrVector* AsPointers() { return this; }
};
static_assert(sizeof(StringVector) == sizeof(VectorBase));

struct IntVector : VectorBase {
    void Construct(std::uint32_t initialCapacity, std::uint32_t growBy) {
        S3RE_CALL(0x004376b0, game::WCIntVector_Construct)(this, nullptr, initialCapacity, growBy);
    }
    std::uint32_t Destroy() { return S3RE_CALL(0x00414590, game::WCIntVector_Destroy)(this, nullptr); }
    void Append(std::uint32_t value) { AppendFrom(&value); }
    // operator[]: an index out of range gives the first or last value.
    std::int32_t At(std::int32_t index) {
        const std::uint32_t at = this->Index(index);
        return reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(data))[at];
    }
    // The library takes the value's address.
    void AppendFrom(const std::uint32_t* value) { InsertAt(length, value); }
    // Inserts the dword at `value` (a number or a pointer); grows by `grow`.
    std::uint32_t InsertAt(std::uint32_t index, const void* value) {
        return S3RE_CALL(0x00428d10, WordVectorInsertAt)(this, nullptr, static_cast<std::int32_t>(index),
                                                         static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(value)));
    }
    std::uint32_t Assign(const VectorBase* from) {
        return S3RE_CALL(0x00463ab0, DwordVector_Assign)(this, nullptr, from);
    }
    std::uint32_t Assign(std::uintptr_t from) { return Assign(reinterpret_cast<const watcom::VectorBase*>(from)); }
};
static_assert(sizeof(IntVector) == sizeof(VectorBase));

// A vector of dwords that are pointers to T (a WCPtr...Vector<T>): the
// IntVector's operations, with the elements typed.
template <typename T>
struct PointerVector : IntVector {
    T** Elements() const { return reinterpret_cast<T**>(static_cast<std::uintptr_t>(data)); }
    // No check, unlike the library's operator[] (Index).
    T*& operator[](std::uint32_t index) const { return Elements()[index]; }
    // The library's find for the pointer itself (its address is passed).
    std::uint32_t Find(T* const* value, std::uint32_t mode, void* index) { return VectorBase::Find(value, mode, index); }
    std::uint32_t InsertAt(std::uint32_t index, T* const* value) { return IntVector::InsertAt(index, value); }
};
static_assert(sizeof(PointerVector<void>) == sizeof(VectorBase));

// Any vector of dwords (numbers or pointers) as that class.
inline IntVector* IntVectorOf(void* vector) { return static_cast<IntVector*>(vector); }
inline IntVector* IntVectorOf(IntVector* vector) { return vector; }

}  // namespace s3re::watcom
