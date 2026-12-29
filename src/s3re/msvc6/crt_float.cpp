// Small MSVC 6.0 C runtime functions around floating point conversion and
// collation (libs-r13), all cdecl unless noted. Their callees are platform
// rows (the conversion internals, CompareString), called at their addresses.
//
//   0x0062498c _cfltcvt(value, buffer, format, precision, capitals): the
//              printf engine's floating point conversion (through the
//              pointer 0x7a5d24): 'e' / 'E' -> _cftoe 0x6246da(value,
//              buffer, precision, capitals), 'f' -> _cftof 0x6247fd(value,
//              buffer, precision), anything else -> _cftog 0x6248f9 (as
//              _cftoe). EAX is the callee's.
//   0x0062469c _fassign(isDouble, target, text): the scanf engine's
//              floating point store (through 0x7a5d2c): a double through
//              _atodbl 0x62b5d9, otherwise a float through _atoflt 0x62b606
//              (the original lets _atoflt write into its own argument slot
//              of `text` and copies that). EAX = target.
//   0x0062d28f __frnd(value) -> ST(0): the value rounded to an integer by
//              the current rounding mode (frndint), stored as a double and
//              loaded again.
//   0x0062d513 ___add_12(x, y): x += y for 96-bit numbers (three dwords,
//              low first; the long double helpers of the conversion code),
//              carries through ___addl 0x62d4f2. EAX = the last ___addl's
//              carry.
//   0x0062a6e5 __fload_withFB (pow's helper; register convention): EDX
//              points at a double. Not infinite / NaN: fld it, EAX = its
//              exponent bits (high & 0x7ff00000). Otherwise: loads it as an
//              80-bit value with the exponent 0x7fff and the mantissa
//              shifted up by 11 (keeping a NaN's payload), EAX = the high
//              dword, ZF set (test eax, 0). Assembly (S3RE_HOOK_NAKED).
//   0x0062decc _mbsnbicoll(a, b, n): 0 for n == 0; otherwise
//              __crtCompareStringA 0x62e9ce(__mblcid, NORM_IGNORECASE, a, n,
//              b, n, __mbcodepage) - 2 (CSTR_LESS_THAN .. CSTR_GREATER_THAN
//              to -1 .. 1), or 0x7fffffff (_NLSCMPERROR) when it fails.

#include "common/word_size.h"
#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/not_in_64bit.h"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h; msvc6/host_crt_float.cpp,
// the host's C runtime functions).
char* __cdecl HostCftoe(const double* value, char* buffer, std::int32_t precision, std::int32_t capitals);
char* __cdecl HostCftof(const double* value, char* buffer, std::int32_t precision);
char* __cdecl HostCftog(const double* value, char* buffer, std::int32_t precision, std::int32_t capitals);
std::int32_t __cdecl HostAtodbl(void* result, const char* text);
std::int32_t __cdecl HostAtoflt(void* result, const char* text);
std::int32_t __cdecl HostAddLong(std::uint32_t a, std::uint32_t b, std::uint32_t* sum);
std::int32_t __cdecl HostCrtCompareStringA(std::uint32_t locale, std::uint32_t flags, const char* a,
                                           std::int32_t lengthA, const char* b, std::int32_t lengthB,
                                           std::uint32_t codePage);

namespace {

const auto CrtCftoe = S3RE_CALL(0x006246da, HostCftoe);                       // _cftoe
const auto CrtCftof = S3RE_CALL(0x006247fd, HostCftof);                       // _cftof
const auto CrtCftog = S3RE_CALL(0x006248f9, HostCftog);                       // _cftog
const auto CrtAtodbl = S3RE_CALL(0x0062b5d9, HostAtodbl);                     // _atodbl
const auto CrtAtoflt = S3RE_CALL(0x0062b606, HostAtoflt);                     // _atoflt
const auto CrtAddl = S3RE_CALL(0x0062d4f2, HostAddLong);                      // ___addl: carry out
const auto CrtCompareStringA = S3RE_CALL(0x0062e9ce, HostCrtCompareStringA);  // __crtCompareStringA

constexpr std::uint32_t kIgnoreCase = 1;           // NORM_IGNORECASE
constexpr std::int32_t kCompareError = 0x7FFFFFFF;  // _NLSCMPERROR

}  // namespace

using NakedFn = void(__cdecl*)();

char* __cdecl Crt_cfltcvt(double* value, char* buffer, std::int32_t format, std::int32_t precision,
                          std::int32_t capitals);
void* __cdecl Crt_fassign(std::int32_t isDouble, void* target, char* text);
double __cdecl Crt_frnd(double value);
std::int32_t __cdecl Crt_add_12(std::uint32_t* x, const std::uint32_t* y);
void Crt_fload_withFB();
std::int32_t __cdecl Crt_mbsnbicoll(const char* a, const char* b, std::uint32_t count);

using CfltcvtFn = decltype(&Crt_cfltcvt);
S3RE_HOOK(0x0062498c, Crt_cfltcvt, CfltcvtFn, Original_Crt_cfltcvt, Crt_cfltcvt);
using FassignFn = decltype(&Crt_fassign);
S3RE_HOOK(0x0062469c, Crt_fassign, FassignFn, Original_Crt_fassign, Crt_fassign);
using FrndFn = decltype(&Crt_frnd);
S3RE_HOOK(0x0062d28f, Crt_frnd, FrndFn, Original_Crt_frnd, Crt_frnd);
using Add12Fn = decltype(&Crt_add_12);
S3RE_HOOK(0x0062d513, Crt_add_12, Add12Fn, Original_Crt_add_12, Crt_add_12);
S3RE_HOOK_NAKED(0x0062a6e5, Crt_fload_withFB, NakedFn, Original_Crt_fload_withFB, Crt_fload_withFB);
using MbsnbicollFn = decltype(&Crt_mbsnbicoll);
S3RE_HOOK(0x0062decc, Crt_mbsnbicoll, MbsnbicollFn, Original_Crt_mbsnbicoll, Crt_mbsnbicoll);

// Purpose: Formats a floating point value for printf's %e / %f / %g.
char* __cdecl Crt_cfltcvt(double* value, char* buffer, std::int32_t format, std::int32_t precision,
                          std::int32_t capitals) {
    if (format == 'e' || format == 'E') {
        return CrtCftoe(value, buffer, precision, capitals);
    }
    if (format == 'f') {
        return CrtCftof(value, buffer, precision);
    }
    return CrtCftog(value, buffer, precision, capitals);
}

// Purpose: Stores a number scanf read as text into a double or a float.
void* __cdecl Crt_fassign(std::int32_t isDouble, void* target, char* text) {
    if (isDouble != 0) {
        std::uint32_t value[2];
        CrtAtodbl(value, text);
        std::memcpy(target, value, 8);
    } else {
        std::uint32_t value;  // (the original reuses the slot of `text`)
        CrtAtoflt(&value, text);
        std::memcpy(target, &value, 4);
    }
    return target;
}

// Purpose: Rounds a value to an integer (the C runtime's pow helpers).
double __cdecl Crt_frnd(double value) {
    return std::nearbyint(value);
}

// Purpose: Adds two 96-bit numbers (the long double arithmetic of the
// floating point conversion code).
std::int32_t __cdecl Crt_add_12(std::uint32_t* x, const std::uint32_t* y) {
    if (CrtAddl(x[0], y[0], &x[0]) != 0 && CrtAddl(x[1], 1, &x[1]) != 0) {
        ++x[2];
    }
    if (CrtAddl(x[1], y[1], &x[1]) != 0) {
        ++x[2];
    }
    return CrtAddl(x[2], y[2], &x[2]);
}

// Purpose: Loads pow's argument onto the x87 stack, an infinity or NaN as
// an 80-bit value that keeps its payload (C runtime's math helpers).
void Crt_fload_withFB() {
    NotIn64Bit("Crt_fload_withFB");
}

// Purpose: Compares the first bytes of two texts ignoring case, by the
// multi-byte code page's collation (C runtime _mbsnbicoll).
std::int32_t __cdecl Crt_mbsnbicoll(const char* a, const char* b, std::uint32_t count) {
    if (count == 0) {
        return 0;
    }
    const auto length = static_cast<std::int32_t>(count);
    const std::int32_t result = CrtCompareStringA(game::g_crtMbLocaleId, kIgnoreCase, a, length, b, length,
                                                  game::g_crtMbCodePage);
    if (result == 0) {
        return kCompareError;
    }
    return result - 2;
}

}  // namespace s3re::msvc6
