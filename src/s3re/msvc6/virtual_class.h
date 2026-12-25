#pragma once

// Real C++ virtual classes (standalone stage 4, docs/virtual_classes_plan.md):
// the class declares its virtual functions in the original's slot order and
// has a real constructor and destructor; the compiler makes the vtable.
//
// - The hooked constructor (X_Construct(self)) is `return ::new (self) X();`
//   (the `::` because the class's own operator new hides placement new);
//   the hooked destructor (X_Destroy) is `self->X::~X()` and the hooked
//   deleting destructor calls it, then the game's operator delete for bit 0
//   of the flags, as the original. Qualified calls, never virtual ones: in
//   the injected build a virtual call reaches the original's slot, which is
//   hooked back to the same function.
// - S3RE_GAME_HEAP_OPERATORS inside the class: `new X` / `delete x` and the
//   compiler's deleting destructor (vtable slot 0) use the game's operator
//   new/delete (0x61efb9/0x61e4ef), as the original.
// - S3RE_ORIGINAL_VTABLE(this, kX) first in every constructor and
//   destructor: in the injected build the object then holds S3.EXE's vtable
//   (game/vtables.h), whose slots are the original addresses (hooked to our
//   functions), whose RTTI the original's dynamic_cast reads and which the
//   tests and emulator specs compare. The compiler drops its own vptr store
//   then. In the direct build it is nothing: the object holds the
//   compiler's vtable. Machinery of the injected build like S3RE_CALL, not
//   counted by tools/idiomatic.py.
// - Destructors are noexcept(false): the original (MSVC 6) lets an
//   exception through a destructor; a noexcept one would get a terminate
//   frame (an SEH registration at fs:0) the original doesn't have.

#include "common/word_size.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/try_finally.h"

#if !S3RE_64BIT()
#include <excpt.h>
#endif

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
#if S3RE_64BIT()
    alignas(alignof(T) > 4 ? alignof(T) : 4) std::uint8_t bytes[sizeof(T)];
#else
    alignas(4) std::uint8_t bytes[sizeof(T)];
#endif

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
#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
    static_cast<void>(memory);
    construct();
#else
    const std::uint32_t word = VtableWord(memory);
    S3RE_TRY {
        construct();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            StoreVtableWord(memory, word);
        }
    } S3RE_END;
#endif
}

// The same for a constructor whose original stores the vtable in the middle
// of its body and calls something that can throw after that too. The body has
// S3RE_ORIGINAL_VTABLE at the original's place, not first; a throw before it
// finds another word than `original` there (the compiler's vptr, or the old
// word) and puts the old one back, a throw after it leaves the original's.
// Used through S3RE_CONSTRUCT_UNTIL_VTABLE_STORED.
template <typename Construct>
void ConstructKeepingVtableWordUntilStored(void* memory, std::uint32_t original, Construct construct) {
    const std::uint32_t word = VtableWord(memory);
    S3RE_TRY {
        construct();
    } S3RE_FINALLY {
        if (S3RE_UNWINDING && VtableWord(memory) != original) {
            StoreVtableWord(memory, word);
        }
    } S3RE_END;
}

// Runs `body` in a destructor. MSVC 6's frames destroy the bases for every
// exception that unwinds through them, a Windows one (an access violation)
// included; our compiler's (/EHsc) only for C++ exceptions. So when anything
// but a C++ exception leaves `body`, `destroyBase` runs on the way out (for a
// C++ exception the compiler's own frame destroys the base).
template <typename Body, typename DestroyBase>
void DestroyingBaseOnFault(Body body, [[maybe_unused]] DestroyBase destroyBase) {
#if S3RE_64BIT()  // standard C++: an access violation ends the program without unwinding
    body();
#else
    constexpr std::uint32_t kCppException = 0xe06d7363;  // MSVC's exception code, the same in both compilers
    bool fault = false;
    S3RE_TRY {
        __try {
            body();
        } __except (fault = GetExceptionCode() != kCppException, kNotCaught) {
        }
    } S3RE_FINALLY {
        if (S3RE_UNWINDING && fault) {
            destroyBase();
        }
    } S3RE_END;
#endif
}

// The vtable of a class template's instance in S3.EXE: each instance has its
// own, so its constructor stores S3RE_ORIGINAL_INSTANCE_VTABLE(this), found
// through S3RE_INSTANCE_VTABLE(constant, Class<...>) (in this namespace; an
// instance without one doesn't compile in the injected build).
template <typename Instance>
struct InstanceVtable;

}  // namespace s3re::msvc6

#define S3RE_GAME_HEAP_OPERATORS                                                              \
    static void* operator new(std::size_t size) noexcept {                                    \
        return ::s3re::msvc6::GameOperatorNew(static_cast<std::uint32_t>(size));              \
    }                                                                                         \
    static void operator delete(void* block) noexcept { ::s3re::msvc6::GameOperatorDelete(block); }

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
#define S3RE_ORIGINAL_VTABLE(object, constant) static_cast<void>(object)
#define S3RE_CONSTRUCT_UNTIL_VTABLE_STORED(object, constant, construct) static_cast<void>(construct)
#define S3RE_INSTANCE_VTABLE(constant, ...) static_assert(true)
#define S3RE_ORIGINAL_INSTANCE_VTABLE(object) static_cast<void>(object)
#else
#define S3RE_ORIGINAL_VTABLE(object, constant) ::s3re::msvc6::StoreVtableWord(object, ::s3re::game::vtables::constant)
// `construct`: the placement new of `object`, whose constructor stores
// S3RE_ORIGINAL_VTABLE(this, constant) where the original does.
#define S3RE_CONSTRUCT_UNTIL_VTABLE_STORED(object, constant, construct)                                   \
    ::s3re::msvc6::ConstructKeepingVtableWordUntilStored(object, ::s3re::game::vtables::constant, \
                                                         [&] { static_cast<void>(construct); })
#define S3RE_INSTANCE_VTABLE(constant, ...)                                      \
    template <>                                                                  \
    struct InstanceVtable<__VA_ARGS__> {                                         \
        static std::uint32_t Address() { return ::s3re::game::vtables::constant; } \
    }
#define S3RE_ORIGINAL_INSTANCE_VTABLE(object) \
    ::s3re::msvc6::StoreVtableWord(object,    \
                                   ::s3re::msvc6::InstanceVtable<std::remove_pointer_t<decltype(object)>>::Address())
#endif
