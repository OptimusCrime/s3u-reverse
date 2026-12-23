#pragma once

// The Watcom vectors of strings and of integers (WCValOrderedVector<String>,
// WCValSortedVector<int> ...) with the operations the menus use on them.
// They are VectorBase objects; which class a vector is shows only in its
// vtable.

#include "game/call.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "watcom/ptr_vector.h"
#include "watcom/value_vector.h"
#include "watcom/vector_base.h"

#include <cstdint>

namespace s3re::watcom {
struct IntVector;
struct StringVector;
}  // namespace s3re::watcom

namespace s3re::game {
// framework/framework_small.cpp, ui/ui_list_vectors.cpp
watcom::IntVector* __fastcall WCIntVector_Construct(watcom::IntVector* self, void*, std::uint32_t capacity, std::uint32_t b);
std::uint32_t __fastcall WCIntVector_Destroy(watcom::VectorBase* self, void*);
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
    msvc6::String* Strings() const { return static_cast<msvc6::String*>(data); }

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
        return static_cast<const std::int32_t*>(data)[at];
    }
    // The library takes the value's address.
    void AppendFrom(const std::uint32_t* value) { InsertAt(length, value); }
    void AppendFrom(const std::int32_t* value) { InsertAt(length, value); }  // WCValOrderedVector<long>
    // Inserts the dword at `value` (a number or a pointer); grows by `grow`.
    std::uint32_t InsertAt(std::uint32_t index, const void* value) {
        return S3RE_CALL(0x00428d10, WordVectorInsertAt)(this, nullptr, static_cast<std::int32_t>(index),
                                                         static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(value)));
    }
    std::uint32_t Assign(const VectorBase* from) {
        return S3RE_CALL(0x00463ab0, DwordVector_Assign)(this, nullptr, from);
    }
};
static_assert(sizeof(IntVector) == sizeof(VectorBase));

// A vector of dwords that are pointers to T (a WCPtr...Vector<T>): the
// IntVector's operations, with the elements typed.
template <typename T>
struct PointerVector : IntVector {
    T** Elements() const { return static_cast<T**>(data); }
    // No check, unlike the library's operator[] (Index).
    T*& operator[](std::uint32_t index) const { return Elements()[index]; }
    // The library's find for the pointer itself (its address is passed).
    std::uint32_t Find(const T* const* value, std::uint32_t mode, void* index) {
        return VectorBase::Find(value, mode, index);
    }
    std::uint32_t InsertAt(std::uint32_t index, T* const* value) { return IntVector::InsertAt(index, value); }
};
static_assert(sizeof(PointerVector<void>) == sizeof(VectorBase));

// Any vector of dwords (numbers or pointers) as that class.
inline IntVector* IntVectorOf(void* vector) { return static_cast<IntVector*>(vector); }
inline IntVector* IntVectorOf(IntVector* vector) { return vector; }
template <typename T>
IntVector* IntVectorOf(WCVectorBase<T>* vector) {
    static_assert(sizeof(T) == sizeof(std::uint32_t), "a vector of dwords");
    return static_cast<IntVector*>(vector->Plain());
}

// A vector of strings as that class.
inline StringVector* StringVectorOf(WCVectorBase<msvc6::String>* vector) {
    return static_cast<StringVector*>(vector->Plain());
}

// operator= of a vector of dwords, which the original inlines: nothing for
// the vector itself, else its clear() (resize(0), and the length 0 if that
// worked) and the copy. Two versions of the resize exist:
template <typename T>
void AssignDwords(WCVectorBase<T>* to, const WCVectorBase<T>* from) {  // resize 0x429a00
    if (to == from) {
        return;
    }
    if (to->Plain()->Resize(0) != 0 && to->length != 0) {
        to->length = 0;
    }
    IntVectorOf(to)->Assign(from->Plain());
}
template <typename T>
void AssignDwordsClamped(WCVectorBase<T>* to, const WCVectorBase<T>* from) {  // resize 0x437fe0, which sets the length
    if (to != from) {
        to->Plain()->ResizeClampLength(0);
        IntVectorOf(to)->Assign(from->Plain());
    }
}

// The vector a function returns by value: `build(memory)` calls it (the
// callee constructs its result in the caller's memory and returns the
// address), the end of the scope destroys it.
template <typename Vector>
class ReturnedVector {
public:
    template <typename Build>
    explicit ReturnedVector(Build build) : vector_(build(storage_.get())) {}
    ~ReturnedVector() noexcept(false) { DestroyInPlace(storage_.get()); }
    ReturnedVector(const ReturnedVector&) = delete;
    ReturnedVector& operator=(const ReturnedVector&) = delete;

    Vector* get() const { return vector_; }
    Vector* operator->() const { return vector_; }

private:
    msvc6::ObjectBytes<Vector> storage_;
    Vector* vector_;
};

}  // namespace s3re::watcom
