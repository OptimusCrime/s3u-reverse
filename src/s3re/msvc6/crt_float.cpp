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
//              dword, ZF set (test eax, 0). Assembly.
//   0x0062decc _mbsnbicoll(a, b, n): 0 for n == 0; otherwise
//              __crtCompareStringA 0x62e9ce(__mblcid, NORM_IGNORECASE, a, n,
//              b, n, __mbcodepage) - 2 (CSTR_LESS_THAN .. CSTR_GREATER_THAN
//              to -1 .. 1), or 0x7fffffff (_NLSCMPERROR) when it fails.

#include "common/word_size.h"
#include "game/call.h"
#include "game/globals.h"
#include "registration.h"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacements called here (msvc6/host_crt_float.cpp,
// the host's C runtime functions).
char* HostCftoe(const double* value, char* buffer, std::int32_t precision, std::int32_t capitals);
char* HostCftof(const double* value, char* buffer, std::int32_t precision);
char* HostCftog(const double* value, char* buffer, std::int32_t precision, std::int32_t capitals);
std::int32_t HostAtodbl(void* result, const char* text);
std::int32_t HostAtoflt(void* result, const char* text);

namespace {

const auto CrtCftoe = &HostCftoe;                       // _cftoe
const auto CrtCftof = &HostCftof;                       // _cftof
const auto CrtCftog = &HostCftog;                       // _cftog
const auto CrtAtodbl = &HostAtodbl;                     // _atodbl
const auto CrtAtoflt = &HostAtoflt;                     // _atoflt


}  // namespace

char* Crt_cfltcvt(double* value, char* buffer, std::int32_t format, std::int32_t precision,
                  std::int32_t capitals);
void* Crt_fassign(std::int32_t isDouble, void* target, char* text);

S3RE_FUNCTION(0x0062498c, Crt_cfltcvt);
S3RE_FUNCTION(0x0062469c, Crt_fassign);

// Purpose: Formats a floating point value for printf's %e / %f / %g.
char* Crt_cfltcvt(double* value, char* buffer, std::int32_t format, std::int32_t precision,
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
void* Crt_fassign(std::int32_t isDouble, void* target, char* text) {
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

}  // namespace s3re::msvc6
