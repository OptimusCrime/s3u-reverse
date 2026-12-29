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

using LongArithFn = std::uint64_t (*)(std::uint64_t a, std::uint64_t b);
using RegisterFn = void (*)();

namespace {

constexpr std::uint64_t kSignBit = 0x8000000000000000ull;
// What a `fistp qword` stores for a value it can't represent.
constexpr std::uint64_t kIntegerIndefinite = 0x8000000000000000ull;

}  // namespace

namespace {

}  // namespace

}  // namespace s3re::msvc6
