#pragma once

// Real C++ classes with virtual bases (standalone stage 4, sweep 10,
// docs/virtual_bases_plan.md), on top of msvc6/virtual_class.h.
//
// MSVC 6 and today's compiler lay such classes out alike and give their
// constructors the same hidden last argument, "most derived": not 0 builds
// the whole object (the vbptrs, the virtual bases, then the class's own
// part), 0 builds only the class's own part inside a derived object, whose
// constructor has already set the vbptrs and built the virtual bases. Their
// destructors destroy the own part only; the compiler makes another
// function that also destroys the virtual bases. C++ has no way to write a
// call of a constructor with 0, or of the destructor alone. Two helpers:
//
// - S3RE_PART_FUNCTION(X_ConstructPart, 16) inside the body of a
//   constructor or destructor gives that very function a second name for
//   the linker, which is declared as an ordinary function:
//       S3RE_CONSTRUCT_PART(X, X_ConstructPart, int argument, std::uint32_t mostDerived);
//       S3RE_DESTROY_PART(X, X_DestroyPart);
//   (the X or whatever its `self` points at, the name, the arguments after EDX).
//   Their `noexcept(false)` is needed: we build with /EHsc, where the compiler takes
//   an extern "C" function to throw nothing and, with /O2, drops the cleanup
//   and the catch blocks of everything that calls it (the program dies when a
//   constructor throws). tools/typed_access_lint.py checks that no part is
//   declared any other way.
//   The number is the bytes of the declared function's arguments, ECX and
//   EDX included, part of its 32-bit decorated name. A wrong one fails
//   to link, and so does a body inline in the class that nobody calls (it is
//   never compiled). The hooked constructor passes its arguments on, the flag too.
//   S3RE_PART_EDX(void* edx), in the declaration and as S3RE_PART_EDX(nullptr)
//   in a call, is the unused EDX between ECX and the stack arguments. A 64-bit
//   constructor has no such place: its first argument is in RDX, and the
//   macro leaves the parameter out. (Hooked functions keep a plain `edx`:
//   they are functions of their own, called with the same parameters.)
//   A destructor's `self` is where the compiler puts it: the start of the
//   virtual base whose virtual destructor it overrides, or the object when
//   no virtual base has one.
// - S3RE_ORIGINAL_VBTABLE(this, offset, kX) as the argument of the virtual
//   base's initializer: in the injected build the vbptr at `offset` then
//   holds S3.EXE's table (vbtables::kX). That initializer runs only when the
//   class is the most derived one, after the compiler's own vbptr stores and
//   before the virtual base's constructor: where the original stores its
//   vbptrs. In the constructor's body it would be wrong: that also runs
//   with flag 0 and would replace the derived class's table. In the direct
//   build it stores nothing.
//
//       COldStream::COldStream(Buffer* buffer)
//           : CIos(S3RE_ORIGINAL_VBTABLE(this, 0, kOldOstream)) {
//           S3RE_PART_FUNCTION(COldStream_ConstructPart, 16);
//           S3RE_ORIGINAL_VTABLE(static_cast<CIos*>(this), kOldOstream);
//           ...
//
//   A class with several vbptrs uses the comma operator:
//       CIos((S3RE_ORIGINAL_VBTABLE(this, 0, kA), S3RE_ORIGINAL_VBTABLE(this, 0xc, kA_part)))

#include "common/word_size.h"
#include "game/vtables.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <new>
#include <tuple>
#include <type_traits>
#include <utility>

namespace s3re::msvc6 {

// What S3RE_ORIGINAL_VBTABLE gives: the first parameter of a virtual base's
// constructors, so that every most derived class has a place for it.
struct FromMostDerived {};

template <typename Class>
FromMostDerived StoreVbtableWord(Class* object, std::size_t vbptrOffset, std::uint32_t vbtable) {
    StoreVtableWord(reinterpret_cast<std::uint8_t*>(object) + vbptrOffset, vbtable);
    return {};
}

}  // namespace s3re::msvc6

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS
#define S3RE_ORIGINAL_VBTABLE(object, vbptrOffset, constant) ::s3re::msvc6::FromMostDerived{}
#else
#define S3RE_ORIGINAL_VBTABLE(object, vbptrOffset, constant) \
    ::s3re::msvc6::StoreVbtableWord(object, vbptrOffset, ::s3re::game::vbtables::constant)
#endif

#if S3RE_64BIT()
// The 64-bit build runs none of the original's constructors, so every call
// builds a whole object, which `new` does, and nothing destroys an own part
// alone: OwnPartDestroyed ends the program, and is not in the linked one as
// long as nothing used calls it (the linker leaves it out; see s3re.map).
// (S3RE_PART_FUNCTION is an option of Microsoft's linker.)
namespace s3re::msvc6 {

[[noreturn]] void BuiltAsPartOfAnotherObject(const char* part);  // msvc6/virtual_base.cpp
[[noreturn]] void OwnPartDestroyed(const char* part);

template <typename Class>
struct WholeConstruction {
    const char* name;

    // The arguments and, last, the "most derived" flag.
    template <typename... Args>
    Class* operator()(Class* self, Args&&... args) const {
        auto all = std::forward_as_tuple(std::forward<Args>(args)...);
        constexpr std::size_t kFlag = sizeof...(Args) - 1;
        if (std::get<kFlag>(all) == 0) {
            BuiltAsPartOfAnotherObject(name);
        }
        if constexpr (std::is_abstract_v<Class>) {
            BuiltAsPartOfAnotherObject(name);  // (its whole object is another class: CGameAppDraw)
        } else if constexpr (std::is_same_v<std::tuple<std::decay_t<Args>...>, std::tuple<const Class*, std::uint32_t>>) {
            return ::new (static_cast<void*>(self)) Class(*std::get<0>(all));  // a copy
        } else {
            return [&]<std::size_t... Index>(std::index_sequence<Index...>) {
                return ::new (static_cast<void*>(self)) Class(std::get<Index>(std::move(all))...);
            }(std::make_index_sequence<kFlag>{});
        }
    }
};

struct PartDestruction {
    const char* name;
    void operator()(const void*) const { OwnPartDestroyed(name); }
};

}  // namespace s3re::msvc6

#define S3RE_PART_FUNCTION(name, argumentBytes) static_assert(true)
#define S3RE_PART_EDX(edx)
#define S3RE_CONSTRUCT_PART(Class, name, ...) \
    [[maybe_unused]] static constexpr ::s3re::msvc6::WholeConstruction<Class> name{#name}
#define S3RE_DESTROY_PART(This, name) [[maybe_unused]] static constexpr ::s3re::msvc6::PartDestruction name{#name}
#else
#define S3RE_PART_FUNCTION(name, argumentBytes) \
    __pragma(comment(linker, "/alternatename:@" #name "@" #argumentBytes "=" __FUNCDNAME__))
#define S3RE_PART_EDX(edx) edx,
#define S3RE_CONSTRUCT_PART(Class, name, ...) \
    extern "C" Class* __fastcall name(Class* self, void* edx, __VA_ARGS__) noexcept(false)
#define S3RE_DESTROY_PART(This, name) extern "C" void __fastcall name(This* self) noexcept(false)
#endif
