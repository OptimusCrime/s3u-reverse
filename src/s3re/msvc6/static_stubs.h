// The compiler-generated static-initializer stubs (stubs-r5).
//
// MSVC 6 turns every global with a dynamic initializer into small
// functions and puts one of them per global into the CRT initializer
// table __xc_a..__xc_z (0x692000..0x695970), which _initterm (0x61f075)
// runs at start-up, before WinMain. For a global with a destructor there
// are four, each padded to 16 bytes:
//
//   entry   call init; jmp reg          (the table entry)
//   init    the constructor call or the initializer expression
//   reg     push dtor; call atexit; pop ecx; ret
//   dtor    mov ecx, global; jmp ~Class (run by exit() at shutdown)
//
// A global without a destructor has `jmp init` as its entry.
//
// The static_stub_*.cpp files hold one function per stub, a call of one of the helpers below with the operands of
// the original's bytes. Of the original's 3,675 objects 3,493 have no reader (constants of headers, repeated in
// every source file): their stubs are deleted (re/dropped_functions.txt).

#pragma once

#include "game/call.h"
#include <cstddef>
#include <cstdint>

namespace s3re::msvc6 {

// A stub as the hooks see it: cdecl, no arguments.
using StubFn = std::uint32_t(__cdecl*)();
using VoidStubFn = void(__cdecl*)();

S3RE_CODE_CONSTANT std::uintptr_t kStringFromChars = S3RE_CODE(0x00401a10, String_FromChars);   // std::string(const char*, n), thiscall
S3RE_CODE_CONSTANT std::uintptr_t kStringDestructor = S3RE_CODE(0x00401b60, String_Destroy);  // std::string::~string, thiscall
constexpr std::uint32_t kNpos = 0xFFFFFFFF;               // the -1 the string stubs push as n

// entry: `call init; jmp reg`. Runs the initializer, then (tail call) the
// atexit registration; returns what the registration returns.
std::uint32_t CallThenJump(std::uintptr_t init, std::uintptr_t reg);

// reg: `push function; call atexit; pop ecx; ret`. Returns atexit's result.
std::uint32_t RegisterAtexit(std::uintptr_t function);

// dtor (and a few inits): `mov ecx, self; jmp function`, a tail call of a
// thiscall function without arguments.
std::uint32_t JumpWithThis(std::uintptr_t function, std::uintptr_t self);

// init: `push args (last first); mov ecx, self; call function; ret`, a
// constructor call with constant arguments; returns the constructor's EAX.
std::uint32_t CallWithThis(std::uintptr_t function, std::uintptr_t self);
std::uint32_t CallWithThis(std::uintptr_t function, std::uintptr_t self, std::uintptr_t a1, std::uint32_t a2);

// init: `static std::string g = "text";` (the push -1; push text; mov ecx,
// g; call string(const char*, n) stub).
std::uint32_t StringFromChars(std::uintptr_t self, std::uintptr_t text);

// entry of a function-local static with an empty destructor: sets bit 0
// of the guard byte (the byte is stored only when the bit was clear),
// then tail-calls the registration.
std::uint32_t GuardThenJump(std::uintptr_t guard, std::uintptr_t reg);

// entry of a global without a destructor: `jmp init`, a tail call of the
// initializer; returns the initializer's EAX.
std::uint32_t JumpTo(std::uintptr_t init);

// One unsigned 8- or 16-bit load of a float ratio initializer.
struct RatioLoad {
    std::uintptr_t address;
    std::uint32_t size;  // 1 or 2 bytes
};

// init: `static const float g = float(a1 - a0) / float(b1 - b0);` as x87
// code: fild of the int difference a1 - a0, fidiv by the int difference
// b1 - b0, fstp to the float. Done in double (CLAUDE.md "Floating point":
// x87 at 53 bits, then rounded to float on the store).
void FloatRatio(std::uintptr_t destination, RatioLoad a1, RatioLoad a0, RatioLoad b1, RatioLoad b0);

// init: `static std::string g = left + "text";` (static_string_inits.cpp).
void ConcatInit(std::uintptr_t destination, std::uintptr_t left, std::uintptr_t text);

// The C++ initializer table __xc_a..__xc_z as our functions, in its order
// (generated: static_init_table.cpp; the host runs it instead of the table
// in S3.EXE's data, standalone stage 3 step 2).
void ForEachCppInitializer(void (*visit)(std::uintptr_t function));

}  // namespace s3re::msvc6
