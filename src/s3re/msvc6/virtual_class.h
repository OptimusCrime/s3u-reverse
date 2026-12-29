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

// The vtable word at the start of an object (its vptr, or a subobject's):
// what the original's memory holds there. For the injected build and tests
// (a test's fake vtable); ordinary code never touches it.
// Raw memory like game/raw.h's RawAt (any class, also a test's byte buffer).
inline std::uint32_t VtableWord(const void* memory) {
    std::uint32_t word;
    std::memcpy(&word, memory, sizeof(word));
    return word;
}
inline void StoreVtableWord(void* memory, std::uint32_t vtable) {
    std::memcpy(memory, &vtable, sizeof(vtable));
}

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

// A hooked constructor whose original stores the vtable after its last call
// that can throw: `construct` (the placement new) runs, and when it throws
// the vtable word gets back the value it had before, as in the original's
// memory (a C++ constructor stores the vptr first). Injected-build
// machinery like S3RE_ORIGINAL_VTABLE (docs/virtual_classes_plan.md, batch
// vc6); the direct build just constructs.
template <typename Construct>
void ConstructKeepingVtableWordOnThrow(void* memory, Construct construct) {
    static_cast<void>(memory);
    construct();
}

// Runs `body` in a destructor. MSVC 6's frames destroy the bases for every
// exception that unwinds through them, a Windows one (an access violation)
// included; our compiler's (/EHsc) only for C++ exceptions. So when anything
// but a C++ exception leaves `body`, `destroyBase` runs on the way out (for a
// C++ exception the compiler's own frame destroys the base).
template <typename Body, typename DestroyBase>
void DestroyingBaseOnFault(Body body, [[maybe_unused]] DestroyBase destroyBase) {
    body();
}

}  // namespace s3re::msvc6

#define S3RE_GAME_HEAP_OPERATORS                                                              \
    static void* operator new(std::size_t size) noexcept {                                    \
        return ::s3re::msvc6::GameOperatorNew(static_cast<std::uint32_t>(size));              \
    }                                                                                         \
    static void operator delete(void* block) noexcept { ::s3re::msvc6::GameOperatorDelete(block); }

