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
//       extern "C" X* __fastcall X_ConstructPart(X* self, S3RE_PART_EDX(void* edx) int argument, std::uint32_t mostDerived) noexcept(false);
//       extern "C" void __fastcall X_DestroyPart(void* self) noexcept(false);
//   `noexcept(false)` is needed: we build with /EHsc, where the compiler takes
//   an extern "C" function to throw nothing and, with /O2, drops the cleanup
//   and the catch blocks of everything that calls it (the program dies when a
//   constructor throws). tools/typed_access_lint.py checks it.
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

#include "game/vtables.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>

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

#ifdef _WIN64
#define S3RE_PART_FUNCTION(name, argumentBytes) \
    __pragma(comment(linker, "/alternatename:" #name "=" __FUNCDNAME__))
#define S3RE_PART_EDX(edx)
#else
#define S3RE_PART_FUNCTION(name, argumentBytes) \
    __pragma(comment(linker, "/alternatename:@" #name "@" #argumentBytes "=" __FUNCDNAME__))
#define S3RE_PART_EDX(edx) edx,
#endif
