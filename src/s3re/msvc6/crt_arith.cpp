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
#include "test/difftest.h"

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

#if !S3RE_64BIT()
// _allshl's work: `value` << the count's low byte; `count` gets the CL the
// original leaves behind (count & 31 when it shifted by 32..63).
std::uint64_t __stdcall ShiftLeft(std::uint64_t value, std::uint32_t* count) {
    const std::uint32_t shift = *count & 0xFF;
    if (shift >= 64) {
        return 0;
    }
    if (shift >= 32) {
        *count = (*count & ~0xFFu) | (shift & 31);
    }
    return value << shift;
}

// _ftol's work on the 80-bit value it popped (stored with `fstp tbyte`,
// exact): truncation toward zero, as `fistp` with the rounding control set
// to chop. Exponent 0x7fff (infinity, NaN), unnormals (a non-zero exponent
// without the explicit integer bit, invalid operands since the 80387) and
// values outside the int64 range give the integer indefinite.
std::uint64_t __cdecl TruncateExtended(const std::uint8_t* extended) {
    std::uint64_t mantissa;
    std::memcpy(&mantissa, extended, sizeof(mantissa));
    const std::uint16_t signAndExponent = static_cast<std::uint16_t>(extended[8] | extended[9] << 8);
    const bool negative = (signAndExponent & 0x8000) != 0;
    const int exponent = signAndExponent & 0x7FFF;
    constexpr int kBias = 16383;
    constexpr int kMaxExponent = 0x7FFF;
    if (exponent == kMaxExponent || (exponent != 0 && (mantissa & kSignBit) == 0)) {
        return kIntegerIndefinite;
    }
    const int power = exponent - kBias;  // value = mantissa * 2^(power - 63)
    if (power < 0) {
        return 0;  // |value| < 1, zeros and denormals
    }
    if (power > 63) {
        return kIntegerIndefinite;
    }
    const std::uint64_t magnitude = mantissa >> (63 - power);
    if (magnitude > (negative ? kSignBit : kSignBit - 1)) {
        return kIntegerIndefinite;
    }
    return negative ? 0 - magnitude : magnitude;
}
#endif

}  // namespace

// Purpose: Shifts a 64-bit value left for compiled code (EDX:EAX << CL).
// The thunk passes the registers to ShiftLeft and takes the CL it computes.
#if S3RE_64BIT()
void __cdecl Crt_allshl() {
    NotIn64Bit("Crt_allshl");
}
#else
__declspec(naked) void __cdecl Crt_allshl() {
    __asm {
        push ecx            // the count, ShiftLeft's in/out slot
        mov ecx, esp
        push ecx
        push edx
        push eax
        call ShiftLeft      // stdcall: pops value and the slot's address
        pop ecx
        ret
    }
}
#endif

// Purpose: Converts a floating-point value to an integer for compiled
// code (every (int) cast; truncation toward zero). The thunk pops ST(0)
// exactly and keeps every register but EDX:EAX, like the original.
#if S3RE_64BIT()
// (Compiled code uses SSE2 conversions in 64 bits, whose result out of range
// is the same integer indefinite; png_gamma.cpp has the only call by name.)
void __cdecl Crt_ftol() {
    NotIn64Bit("Crt_ftol");
}
#else
__declspec(naked) void __cdecl Crt_ftol() {
    __asm {
        push ecx
        sub esp, 12
        fstp tbyte ptr [esp]
        push esp
        call TruncateExtended
        add esp, 16
        pop ecx
        ret
    }
}
#endif

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: random 64-bit operands (often small, signs mixed, edge values:
// 0, 1, -1, the minimum, the maximum, powers of two, divisors with a
// non-zero highWord word); the shift on every count 0..255 and random upper
// ECX bits; _ftol on doubles near integers and the int64 limits, the
// rounding edges of 0.5, infinities, NaN and raw 80-bit patterns
// (denormals, pseudo-denormals, unnormals). Compared: EDX:EAX, ECX
// (for _allshl and _ftol) and that _ftol popped exactly one value.

namespace {

std::uint64_t EdgeValue(test::Rng& rng) {
    const std::uint64_t edges[] = {0, 1, 0xFFFFFFFFFFFFFFFFull, kSignBit, kSignBit - 1, 0xFFFFFFFFull,
                                   0x100000000ull, 2, 3, 10, 0x7FFFFFFFull, 0x80000000ull};
    if (rng.Chance(1, 4)) {
        return edges[rng.Below(12)];
    }
    if (rng.Chance(1, 4)) {
        return 1ull << rng.Below(64);
    }
    std::uint64_t value = rng.Next64() >> rng.Below(64);
    return rng.Chance(1, 2) ? 0 - value : value;
}

struct ArithOps {
    LongArithFn alldiv, allmul, aulldiv, aullrem;
};

void CompareArithmetic(test::Context& ctx, const ArithOps& candidate, int cases) {
    const ArithOps original{Original_Crt_alldiv, Original_Crt_allmul, Original_Crt_aulldiv, Original_Crt_aullrem};
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        const std::uint64_t a = EdgeValue(rng);
        std::uint64_t b = EdgeValue(rng);
        const int op = static_cast<int>(rng.Below(4));
        if (op != 1 && b == 0) {
            b = 7;
        }
        const LongArithFn fo = op == 0 ? original.alldiv : op == 1 ? original.allmul
                             : op == 2 ? original.aulldiv : original.aullrem;
        const LongArithFn fc = op == 0 ? candidate.alldiv : op == 1 ? candidate.allmul
                             : op == 2 ? candidate.aulldiv : candidate.aullrem;
        const std::uint64_t ra = fo(a, b);
        const std::uint64_t rb = fc(a, b);
        if (!S3RE_EXPECT_EQ(ra, rb)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d a %016llx b %016llx", i, op, a, b);
            return;
        }
    }
}

std::uint64_t __stdcall WrongAlldiv(std::uint64_t a, std::uint64_t b) {
    return a / b;  // wrong: unsigned
}

// Calls a register-convention shift: EDX:EAX = value, ECX = count.
void CallShift(RegisterFn fn, std::uint64_t value, std::uint32_t count, std::uint64_t* result,
               std::uint32_t* ecxAfter) {
    std::uint32_t lowWord = static_cast<std::uint32_t>(value), highWord = static_cast<std::uint32_t>(value >> 32);
    std::uint32_t ecxOut;
    __asm {
        mov eax, lowWord
        mov edx, highWord
        mov ecx, count
        call fn
        mov lowWord, eax
        mov highWord, edx
        mov ecxOut, ecx
    }
    *result = static_cast<std::uint64_t>(highWord) << 32 | lowWord;
    *ecxAfter = ecxOut;
}

// Calls _ftol on an 80-bit value: EDX:EAX, ECX afterwards (ECX random
// before) and the x87 stack depth change (+1 pushed by us, so 0 if it popped).
void CallFtol(RegisterFn fn, const std::uint8_t* extended, std::uint32_t ecxBefore, std::uint64_t* result,
              std::uint32_t* ecxAfter, std::uint32_t* topAfter) {
    std::uint32_t lowWord, highWord, ecxOut;
    std::uint16_t before, after;
    __asm {
        fnstsw before
        mov eax, extended
        fld tbyte ptr [eax]
        mov ecx, ecxBefore
        call fn
        mov lowWord, eax
        mov highWord, edx
        mov ecxOut, ecx
        fnstsw after
    }
    *result = static_cast<std::uint64_t>(highWord) << 32 | lowWord;
    *ecxAfter = ecxOut;
    *topAfter = static_cast<std::uint32_t>(((after >> 11) - (before >> 11)) & 7);
}

void MakeExtended(double value, std::uint8_t* destination) {
    __asm {
        fld value
        mov eax, destination
        fstp tbyte ptr [eax]
    }
}

void RandomExtended(test::Rng& rng, std::uint8_t* extended) {
    const int kind = static_cast<int>(rng.Below(8));
    if (kind == 0) {
        rng.Fill(extended, 10);  // any pattern: unnormals, NaNs, denormals
        return;
    }
    if (kind == 1) {
        std::uint64_t mantissa = rng.Next64() | (rng.Chance(1, 2) ? kSignBit : 0);
        std::memcpy(extended, &mantissa, 8);
        const std::uint16_t exponent = static_cast<std::uint16_t>(
            (rng.Chance(1, 2) ? 0x8000 : 0) | (rng.Chance(1, 8) ? 0 : 16383 + 60 + rng.Below(6)));
        extended[8] = static_cast<std::uint8_t>(exponent);
        extended[9] = static_cast<std::uint8_t>(exponent >> 8);
        return;
    }
    const double edges[] = {0.0, -0.0, 0.5, -0.5, 0.49999999999999994, 1.5, -1.5, 2.5, 9.2233720368547758e18,
                            -9.2233720368547758e18, 9.2233720368547748e18, 1e300, -1e300, 4294967295.5,
                            2147483648.0, -2147483649.0, std::numeric_limits<double>::infinity(),
                            -std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(),
                            4.9e-324};
    double value;
    if (kind == 2) {
        value = edges[rng.Below(sizeof(edges) / sizeof(edges[0]))];
    } else {
        const double whole = static_cast<double>(static_cast<std::int64_t>(rng.Next64()) >> rng.Below(64));
        const double fraction = rng.Below(4) == 0 ? 0.0 : static_cast<double>(rng.Below(1u << 20)) / (1 << 20);
        value = rng.Chance(1, 2) ? whole + fraction : whole - fraction;
    }
    MakeExtended(value, extended);
}

void CompareRegisterHelpers(test::Context& ctx, RegisterFn shift, RegisterFn ftol, int cases) {
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        const std::uint64_t value = EdgeValue(rng);
        const std::uint32_t count = (rng.Next32() & ~0xFFu) | (i & 0xFF);
        std::uint64_t ra, rb;
        std::uint32_t ca, cb;
        CallShift(Original_Crt_allshl, value, count, &ra, &ca);
        CallShift(shift, value, count, &rb, &cb);
        if (!S3RE_EXPECT_EQ(ra, rb) || !S3RE_EXPECT_EQ(ca, cb)) {
            ctx.Fail(__FILE__, __LINE__, "  shift case %d: value %016llx count %08x", i, value, count);
            return;
        }
        std::uint8_t extended[10];
        RandomExtended(rng, extended);
        const std::uint32_t ecx = rng.Next32();
        std::uint32_t ta, tb;
        CallFtol(Original_Crt_ftol, extended, ecx, &ra, &ca, &ta);
        CallFtol(ftol, extended, ecx, &rb, &cb, &tb);
        if (!S3RE_EXPECT_EQ(ra, rb) || !S3RE_EXPECT_EQ(ca, cb) || !S3RE_EXPECT_EQ(ta, tb)) {
            ctx.Fail(__FILE__, __LINE__, "  ftol case %d: %02x%02x %02x%02x%02x%02x%02x%02x%02x%02x", i,
                     extended[9], extended[8], extended[7], extended[6], extended[5], extended[4], extended[3],
                     extended[2], extended[1], extended[0]);
            return;
        }
    }
}

std::uint64_t __cdecl WrongTruncate(const std::uint8_t* extended) {
    const std::uint64_t result = TruncateExtended(extended);
    return result == kIntegerIndefinite ? 0 : result;  // wrong: no indefinite
}

__declspec(naked) void __cdecl WrongFtol() {
    __asm {
        push ecx
        sub esp, 12
        fstp tbyte ptr [esp]
        push esp
        call WrongTruncate
        add esp, 16
        pop ecx
        ret
    }
}

}  // namespace

S3RE_TEST(CrtArith_MatchOriginal) {
    CompareArithmetic(ctx, {&Crt_alldiv, &Crt_allmul, &Crt_aulldiv, &Crt_aullrem}, 40000);
    CompareRegisterHelpers(ctx, &Crt_allshl, &Crt_ftol, 40000);
}

S3RE_TEST(CrtArith_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareArithmetic(probe, {&WrongAlldiv, &Crt_allmul, &Crt_aulldiv, &Crt_aullrem}, 2000);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    CompareRegisterHelpers(probe2, &Crt_allshl, &WrongFtol, 2000);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
