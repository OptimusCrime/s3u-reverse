// The MSVC 6.0 C runtime's compiler helpers for 64-bit integers and
// float-to-integer conversion. The compiler calls them for `__int64`
// arithmetic and for every (int) cast of a floating-point value:
//
// _alldiv  (0x006226f0): signed 64-bit a / b. Arguments a (low, high), b
//   (low, high) on the stack, callee pops 16 bytes, result in EDX:EAX.
// _allmul  (0x00622a60): 64-bit a * b (the low 64 bits; the same for signed
//   and unsigned), same convention.
// _aulldiv (0x00627fa0): unsigned 64-bit a / b, same convention.
// _aullrem (0x00628010): unsigned 64-bit a % b, same convention.
// _allshl  (0x0062c190): EDX:EAX << CL; registers only. A count of 64 or
//   more gives 0; 32..63 shift the low word into the high one (and leave
//   CL & 31 in CL).
// _ftol    (0x0061fe98): pops ST(0) and converts it with truncation toward
//   zero (the original switches the x87 control word to "chop" around a
//   `fistp qword`); result in EDX:EAX, every other register (ECX too) kept.
//   Out of range, infinities and NaN give the x87 "integer indefinite"
//   0x8000000000000000.
//
// The divisions by zero raise #DE in the original as in ours (C++ division);
// no caller in the game divides by zero (not tested).

#include "common/word_size.h"
#include "hooks.h"
#include "msvc6/not_in_64bit.h"

#include <cstdint>
#include <cstring>
#include <limits>

namespace s3re::msvc6 {

using LongArithFn = std::uint64_t(__stdcall*)(std::uint64_t a, std::uint64_t b);
using RegisterFn = void(__cdecl*)();

std::uint64_t __stdcall Crt_alldiv(std::uint64_t a, std::uint64_t b);
std::uint64_t __stdcall Crt_allmul(std::uint64_t a, std::uint64_t b);
std::uint64_t __stdcall Crt_aulldiv(std::uint64_t a, std::uint64_t b);
std::uint64_t __stdcall Crt_aullrem(std::uint64_t a, std::uint64_t b);
void __cdecl Crt_allshl();
void __cdecl Crt_ftol();

S3RE_HOOK(0x006226f0, Crt_alldiv, decltype(&Crt_alldiv), Original_Crt_alldiv, Crt_alldiv);
S3RE_HOOK(0x00622a60, Crt_allmul, decltype(&Crt_allmul), Original_Crt_allmul, Crt_allmul);
S3RE_HOOK(0x00627fa0, Crt_aulldiv, decltype(&Crt_aulldiv), Original_Crt_aulldiv, Crt_aulldiv);
S3RE_HOOK(0x00628010, Crt_aullrem, decltype(&Crt_aullrem), Original_Crt_aullrem, Crt_aullrem);
S3RE_HOOK_NAKED(0x0062c190, Crt_allshl, RegisterFn, Original_Crt_allshl, Crt_allshl);
S3RE_HOOK_NAKED(0x0061fe98, Crt_ftol, RegisterFn, Original_Crt_ftol, Crt_ftol);

namespace {

constexpr std::uint64_t kSignBit = 0x8000000000000000ull;
// What a `fistp qword` stores for a value it can't represent.
constexpr std::uint64_t kIntegerIndefinite = 0x8000000000000000ull;

std::uint64_t Magnitude(std::uint64_t value) {
    return (value & kSignBit) != 0 ? 0 - value : value;
}

}  // namespace

// Purpose: Signed 64-bit division for compiled `__int64` code (truncates
// toward zero). Done on the magnitudes like the original, so the one
// overflowing case (minimum / -1) gives the minimum again, as there.
std::uint64_t __stdcall Crt_alldiv(std::uint64_t a, std::uint64_t b) {
    const bool negative = ((a ^ b) & kSignBit) != 0;
    const std::uint64_t quotient = Magnitude(a) / Magnitude(b);
    return negative ? 0 - quotient : quotient;
}

// Purpose: 64-bit multiplication for compiled `__int64` code.
std::uint64_t __stdcall Crt_allmul(std::uint64_t a, std::uint64_t b) {
    return a * b;
}

// Purpose: Unsigned 64-bit division for compiled code.
std::uint64_t __stdcall Crt_aulldiv(std::uint64_t a, std::uint64_t b) {
    return a / b;
}

// Purpose: Unsigned 64-bit remainder for compiled code.
std::uint64_t __stdcall Crt_aullrem(std::uint64_t a, std::uint64_t b) {
    return a % b;
}

namespace {

}  // namespace

// Purpose: Shifts a 64-bit value left for compiled code (EDX:EAX << CL).
// The thunk passes the registers to ShiftLeft and takes the CL it computes.
void __cdecl Crt_allshl() {
    NotIn64Bit("Crt_allshl");
}

// Purpose: Converts a floating-point value to an integer for compiled
// code (every (int) cast; truncation toward zero). The thunk pops ST(0)
// exactly and keeps every register but EDX:EAX, like the original.
// (Compiled code uses SSE2 conversions in 64 bits, whose result out of range
// is the same integer indefinite; png_gamma.cpp has the only call by name.)
void __cdecl Crt_ftol() {
    NotIn64Bit("Crt_ftol");
}

}  // namespace s3re::msvc6
