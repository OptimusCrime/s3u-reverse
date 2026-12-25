// The compiler-generated this-adjusting thunks (compiler-stubs round s2).
//
// MSVC 6 enters a virtual function through a base-class part of an object
// with a small thunk that moves `this` (ECX) to the object the function
// expects and jumps on:
//
//   vtordisp   sub ecx,[ecx-4]; [add|sub ecx,IMM;] jmp T
//              (a virtual base of a class whose constructor or destructor
//              calls virtual functions: the vtordisp field just before the
//              virtual base holds the extra displacement)
//   adjustor   add|sub ecx,IMM; jmp T   (a base at a fixed offset)
//   jump       jmp T                    (a forwarder the linker kept)
//
// T takes its arguments on the stack (thiscall, callee pops) and may be
// any virtual function, so a replacement can't be a C++ function with a
// signature: each is a naked function that does the same register
// arithmetic and jumps to T through a pointer, so the hook on T (our
// replacement of it, if any) runs, and ECX/EDX, the stack arguments and
// the return address reach it exactly as the original thunk leaves them.
// The same instructions also leave the same flags.
//
// tools/thunks.py reads each thunk's shape and operands from S3.EXE's
// bytes and generates thunks_vtordisp.cpp and thunks_adjustor.cpp (one
// macro line and one hook per thunk, and a table for the tests) and the
// emulator spec table in tools/emutest/specs/msvc6.py. Every thunk body
// fills at least 5 bytes of its 16-byte slot, so Detours can hook it
// (it copies a relative jmp into the trampoline with its target fixed).
// The in-process tests are in thunks.cpp.

#pragma once

#include "common/word_size.h"
#include "msvc6/not_in_64bit.h"

#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {

// A thunk as the hook sees it (its real interface is the target's).
using ThunkFn = void(__cdecl*)();

// A generated thunk, for the in-process tests.
struct ThunkEntry {
    const char* name;
    std::uintptr_t address;
    const ThunkFn* original;      // the Original_ pointer (the trampoline once installed)
    ThunkFn ours;
    std::uint32_t vtordispOffset;  // K of `sub ecx,[ecx-K]`, 0 for none
    std::uint32_t adjustment;      // added to ECX afterwards (mod 2^32; `sub` as its negative)
    std::uintptr_t target;
};

struct ThunkTable {
    const ThunkEntry* entries;
    std::size_t count;
};

extern const ThunkTable kVtordispThunks;  // thunks_vtordisp.cpp
extern const ThunkTable kAdjustorThunks;  // thunks_adjustor.cpp (adjustors and bare jumps)

}  // namespace s3re::msvc6

#if S3RE_64BIT()
// 64-bit objects are the compiler's own: their vtables hold the compiler's
// adjustments, and nothing reaches these thunks (msvc6/not_in_64bit.h).
#define S3RE_DETAIL_THUNK_NOT_IN_64BIT(name) \
    void __cdecl name() { ::s3re::msvc6::NotIn64Bit(#name); }
#define S3RE_THUNK_VTORDISP(name, offset, target) S3RE_DETAIL_THUNK_NOT_IN_64BIT(name)
#define S3RE_THUNK_VTORDISP_ADJUST(name, offset, op, imm, target) S3RE_DETAIL_THUNK_NOT_IN_64BIT(name)
#define S3RE_THUNK_ADJUST(name, op, imm, target) S3RE_DETAIL_THUNK_NOT_IN_64BIT(name)
#define S3RE_THUNK_JUMP(name, target) S3RE_DETAIL_THUNK_NOT_IN_64BIT(name)
#else
// One thunk: a pointer to its target (read by the jump, so the jump goes
// to the target's address, where a Detours hook of the target applies) and
// the naked function. `op` is add or sub, as in the original.
#define S3RE_DETAIL_THUNK_TARGET(name, target) \
    extern "C" const std::uintptr_t name##_Target = target;

#define S3RE_THUNK_VTORDISP(name, offset, target)                                     \
    S3RE_DETAIL_THUNK_TARGET(name, target)                                           \
    __declspec(naked) void __cdecl name() {                                          \
        __asm { __asm sub ecx, dword ptr [ecx - offset] __asm jmp dword ptr [name##_Target] } \
    }

#define S3RE_THUNK_VTORDISP_ADJUST(name, offset, op, imm, target)                     \
    S3RE_DETAIL_THUNK_TARGET(name, target)                                           \
    __declspec(naked) void __cdecl name() {                                          \
        __asm { __asm sub ecx, dword ptr [ecx - offset] __asm op ecx, imm            \
                __asm jmp dword ptr [name##_Target] }                                \
    }

#define S3RE_THUNK_ADJUST(name, op, imm, target)                                      \
    S3RE_DETAIL_THUNK_TARGET(name, target)                                           \
    __declspec(naked) void __cdecl name() {                                          \
        __asm { __asm op ecx, imm __asm jmp dword ptr [name##_Target] }              \
    }

#define S3RE_THUNK_JUMP(name, target)                                                 \
    S3RE_DETAIL_THUNK_TARGET(name, target)                                           \
    __declspec(naked) void __cdecl name() {                                          \
        __asm { __asm jmp dword ptr [name##_Target] }                                \
    }
#endif  // S3RE_64BIT()
