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
#include <type_traits>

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

// watcom/string_vector.cpp
std::uint32_t __fastcall StringVector_InsertAt(PtrVector* self, void*, std::int32_t index, const msvc6::String* value);
std::uint32_t __fastcall StringVector_Resize(PtrVector* self, void*, std::uint32_t n);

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
    // Inserts the dword at `value`; grows by `grow`.
    std::uint32_t InsertAt(std::uint32_t index, const void* value) {
        return S3RE_CALL(0x00428d10, WordVectorInsertAt)(this, nullptr, static_cast<std::int32_t>(index), value);
    }
    std::uint32_t Assign(const VectorBase* from) {
        return S3RE_CALL(0x00463ab0, DwordVector_Assign)(this, nullptr, from);
    }
};
static_assert(sizeof(IntVector) == sizeof(VectorBase));

// Any vector of dwords as that class; one of pointers stays a PointerVector.
inline IntVector* IntVectorOf(VectorBase* vector) { return static_cast<IntVector*>(vector); }
template <typename T>
PointerVector<T>* IntVectorOf(PointerVector<T>* vector) {
    return vector;
}
template <typename T>
auto IntVectorOf(WCVectorBase<T>* vector) {
    static_assert(std::is_pointer_v<T> || sizeof(T) == sizeof(std::uint32_t), "a vector of dwords or pointers");
    return IntVectorOf(vector->Plain());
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
