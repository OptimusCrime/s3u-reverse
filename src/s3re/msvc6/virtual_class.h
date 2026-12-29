#pragma once

// The game's virtual classes are real C++ classes: each declares its virtual functions in the original's slot order
// and has a real constructor and destructor.
//
// - X_Construct(self) is `return ::new (self) X();` (the `::` because the class's own operator new hides placement
//   new); X_Destroy is `self->X::~X()`, and the deleting destructor calls it, then the game's operator delete for
//   bit 0 of the flags, as the original.
// - S3RE_GAME_HEAP_OPERATORS inside the class: `new X` / `delete x` use the game's operator new/delete.
// - Destructors are noexcept(false): the original (MSVC 6) lets an exception through a destructor.

#include "common/word_size.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

namespace s3re::msvc6 {

// Room for an object of class T without T's constructor and destructor:
// for code that builds and destroys it explicitly through the hooked
// functions where the original does (a frame's locals whose unwinding is
// mirrored by hand), and for tests that fill it with random bytes, copy it
// or compare it as plain data (a T there would run T's constructor and
// destructor itself; docs/virtual_classes_plan.md, "Tests and
// devirtualization").
// The bytes are 4-aligned as the original's; in 64 bits more when T needs it
// (CStructuredException holds a CONTEXT, which is copied in 16-byte steps).
template <typename T>
struct ObjectBytes {
    alignas(alignof(T) > 4 ? alignof(T) : 4) std::uint8_t bytes[sizeof(T)];

    T* get() { return reinterpret_cast<T*>(bytes); }
    const T* get() const { return reinterpret_cast<const T*>(bytes); }
    T* operator->() { return get(); }
    const T* operator->() const { return get(); }
    T& operator*() { return *get(); }
    const T& operator*() const { return *get(); }

    // The storage a T built in it lies in.
    static ObjectBytes& Of(T& object) { return reinterpret_cast<ObjectBytes&>(object); }
};

// The bytes of an existing object, its vtable word included (a C++ copy would
// make a new object with the vtable of its static type).
template <typename T>
ObjectBytes<T> BytesOf(const T& object) {
    ObjectBytes<T> copy;
    std::memcpy(copy.bytes, &object, sizeof(T));
    return copy;
}

}  // namespace s3re::msvc6

#define S3RE_GAME_HEAP_OPERATORS                                                              \
    static void* operator new(std::size_t size) noexcept {                                    \
        return ::s3re::msvc6::GameOperatorNew(static_cast<std::uint32_t>(size));              \
    }                                                                                         \
    static void operator delete(void* block) noexcept { ::s3re::msvc6::GameOperatorDelete(block); }

