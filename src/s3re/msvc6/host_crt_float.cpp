// Host versions (S3RE_HOST_CRT, host/host_mode.h) of the MSVC 6.0 C
// runtime's floating point conversion internals: the functions our verified
// printf / scanf code (msvc6/crt_float.cpp, crt_output.cpp, crt_input.cpp)
// calls by address or through the pointers _FPinit sets, and _FPinit
// itself. All rows keep status `platform` (the injected build runs the
// originals); each host version is a port of the original instructions
// (MSVC 6.0's cvt.c / cfout.c / x10fout.c / tenpow.c / strgtold.c /
// mantold.c / intrncvt.c, whose 12-byte "long double" arithmetic is
// integer code), checked against the original in the tests below.
//
// printf's %e / %f / %g (through _cfltcvt 0x62498c), all cdecl:
//   0x006246da _cftoe(value*, buffer, precision, capitals) -> buffer
//   0x006247fd _cftof(value*, buffer, precision) -> buffer
//   0x006248f9 _cftog(value*, buffer, precision, capitals) -> buffer
//     with their internals _fltout2 0x62b6aa (__dtold 0x62b706, then
//     $I10_OUTPUT 0x62db64 with 17 digits), _fptostr 0x62b633, _cftoe2
//     0x62473b, _cftof2 0x624852, _shift 0x6249dd, __ld12mul 0x62e732,
//     __multtenpow12 0x62e952 (the CRT's tables of powers of ten,
//     0x7a6ff8 / 0x7a7158, read from S3.EXE's data), __shl_12 0x62d571,
//     __shr_12 0x62d59f. The value is loaded and stored through the x87
//     stack first, as in the original (a signaling NaN becomes quiet).
//   0x00624636 _cropzeros(buffer): trailing zeros of the fraction removed
//              (and the decimal point when nothing is left after it).
//   0x006245dc _forcdecpt(buffer): a decimal point inserted after the
//              integer digits when there is none.
//   0x00624684 _positive(double*): value >= 0 (x87 compare: NaN -> 0).
// scanf's floating point fields (through _fassign 0x62469c):
//   0x0062b5d9 _atodbl(double* result, text) -> status
//   0x0062b606 _atoflt(float* result, text) -> status
//     with __strgtold12 0x62d693 (the text to a 12-byte long double),
//     __mtold12 0x62d5cc, _ld12tod / _ld12tof 0x62b5ad / 0x62b5c3 (the
//     CRT's format descriptors 0x7a6c90 / 0x7a6ca8) and _ld12cvt 0x62b441
//     with its mantissa helpers (0x62b247 .. 0x62b3b4).
// Others:
//   0x0062d4f2 ___addl(a, b, sum*) -> carry (called by ___add_12 0x62d513).
//   0x0062e9ce __crtCompareStringA(locale, flags, a, lengthA, b, lengthB,
//              codePage): CompareStringW on the texts converted with
//              MultiByteToWideChar (CompareStringA where Windows has no W
//              version); the lengths are cut at a terminator first.
//   0x0061ef6a _FPinit (the pointer _cinit calls first): the conversion
//              pointers 0x7a5d24..0x7a5d38 (0x61ef81), _adjust_fdiv
//              (0x6245b3: IsProcessorFeaturePresent(0), or the Pentium
//              FDIV test 0x624575), _controlfp(_PC_53, _MCW_PC) (0x624563:
//              x87 precision 53 bits; the control word is rebuilt from its
//              known fields, as _control87 does), then fnclex.
//
// Locale: as the original, the decimal point is the CRT's __decimal_point
// (0x7a580c), digits are classified by _pctype (0x7a5f80) or, when
// __mb_cur_max > 1, by _isctype 0x6256cf (called by address). _forcdecpt's
// tolower(c) == 'e' is c == 'e' || c == 'E' (the C locale's mapping; in any
// other single-byte locale no other byte lowers to 'e').
//
// Not covered: pow 0x621da0 (the x87 math library with its error handling:
// _matherr, errno, _87except; only libpng's gamma code calls it, which the
// game never reaches, re/crt_dependencies.md).

#include "game/call.h"
#include "game/framework/win32_api_idioms.h"
#include "game/globals.h"
#include "host/host_mode.h"
#include "log.h"
#include "msvc6/not_in_64bit.h"
#include "test/difftest.h"

#include <windows.h>

#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::msvc6 {
// Our replacement called here (S3RE_CALL, game/call.h; msvc6/crt_float.cpp).
void* __cdecl Crt_fassign(std::int32_t isDouble, void* target, char* text);
char* __cdecl Crt_cfltcvt(double* value, char* buffer, std::int32_t format, std::int32_t precision, std::int32_t capitals);

// Our replacement called here (S3RE_CALL, game/call.h; msvc6/host_crt_locale.cpp).
std::int32_t __cdecl HostCrt_Isctype(std::int32_t c, std::int32_t mask);

namespace {

using game::g_crtDecimalPoint;

// ---------------------------------------------------------------------------
// The 12-byte long double (_LDBL12): +0 a 16-bit extension, +2 the low
// mantissa dword, +6 the high one, +10 sign and exponent. The integer code
// also treats it as three dwords (+0, +4, +8).

struct Ld12 {
    std::uint8_t bytes[12];
};

std::uint16_t Word(const std::uint8_t* p) {
    std::uint16_t value;
    std::memcpy(&value, p, 2);
    return value;
}
void SetWord(std::uint8_t* p, std::uint16_t value) { std::memcpy(p, &value, 2); }
std::uint32_t Dword(const std::uint8_t* p) {
    std::uint32_t value;
    std::memcpy(&value, p, 4);
    return value;
}
void SetDword(std::uint8_t* p, std::uint32_t value) { std::memcpy(p, &value, 4); }

constexpr int kExtension = 0;  // U_XT_12
constexpr int kManLow = 2;     // UL_MANLO_12
constexpr int kManHigh = 6;    // UL_MANHI_12
constexpr int kExponent = 10;  // U_EXP_12
constexpr int kLow = 0, kMiddle = 4, kHigh = 8;  // the three dwords

constexpr std::uint16_t kSignBit = 0x8000;
constexpr std::uint16_t kExponentMask = 0x7FFF;
constexpr std::uint16_t kMaxExponent = 0x7FFF;  // LD_MAXEXP
constexpr std::uint16_t kBiasMinus1 = 0x3FFE;   // LD_BIASM1
constexpr std::uint16_t kBias = 0x3FFF;         // the exponent of 1.0
constexpr std::uint16_t kRoundingHalf = 0x8000;      // the 16 guard bits: one half
constexpr std::uint32_t kGuardAndLowBit = 0x1FFFF;   // the guard bits and the mantissa's last bit
constexpr std::uint32_t kExactHalfOdd = 0x18000;     // exactly one half, mantissa odd
constexpr std::uint32_t kDoubleMaxExponent = 0x7FF;

// ___addl: sum = a + b; returns the carry.
std::int32_t AddLong(std::uint32_t a, std::uint32_t b, std::uint32_t* sum) {
    const std::uint32_t result = a + b;
    *sum = result;
    return (result < a || result < b) ? 1 : 0;
}

// __shl_12 / __shr_12: the 96 bits shifted by one.
void ShiftLeft12(std::uint8_t* x) {
    const std::uint32_t low = Dword(x + kLow), middle = Dword(x + kMiddle), high = Dword(x + kHigh);
    SetDword(x + kLow, low << 1);
    SetDword(x + kMiddle, (middle << 1) | (low >> 31));
    SetDword(x + kHigh, (high << 1) | (middle >> 31));
}
void ShiftRight12(std::uint8_t* x) {
    const std::uint32_t low = Dword(x + kLow), middle = Dword(x + kMiddle), high = Dword(x + kHigh);
    SetDword(x + kMiddle, (middle >> 1) | (high << 31));
    SetDword(x + kLow, (low >> 1) | (middle << 31));
    SetDword(x + kHigh, high >> 1);
}

// ___add_12: x += y (96 bits, the last carry dropped).
void Add12(std::uint8_t* x, const std::uint8_t* y) {
    std::uint32_t sum;
    if (AddLong(Dword(x + kLow), Dword(y + kLow), &sum) != 0) {
        SetDword(x + kLow, sum);
        std::uint32_t middle;
        if (AddLong(Dword(x + kMiddle), 1, &middle) != 0) {
            SetDword(x + kMiddle, middle);
            SetDword(x + kHigh, Dword(x + kHigh) + 1);
        } else {
            SetDword(x + kMiddle, middle);
        }
    } else {
        SetDword(x + kLow, sum);
    }
    if (AddLong(Dword(x + kMiddle), Dword(y + kMiddle), &sum) != 0) {
        SetDword(x + kMiddle, sum);
        SetDword(x + kHigh, Dword(x + kHigh) + 1);
    } else {
        SetDword(x + kMiddle, sum);
    }
    AddLong(Dword(x + kHigh), Dword(y + kHigh), &sum);
    SetDword(x + kHigh, sum);
}

bool IsZero12(const std::uint8_t* x) {
    return (Dword(x + kHigh) & 0x7FFFFFFF) == 0 && Dword(x + kMiddle) == 0 && Dword(x + kLow) == 0;
}

void PutInfinity12(std::uint8_t* x, std::uint16_t sign) {
    SetDword(x + kMiddle, 0);
    SetDword(x + kLow, 0);
    SetDword(x + kHigh, sign != 0 ? 0xFFFF8000u : 0x7FFF8000u);
}

// __ld12mul 0x62e732: *x *= *y, rounded to nearest (ties to even through
// the 0x18000 test) with sticky bits on underflow.
void Ld12Multiply(std::uint8_t* x, const std::uint8_t* y) {
    // The product's 12 bytes, then the inner loop's counter: the original's
    // carry into "the word 4 bytes above the dword" reaches the counter for
    // the last dword (never in practice: the top dword of a product cannot
    // overflow); kept as in the original's frame.
    struct {
        std::uint8_t product[12];
        std::int32_t count;
    } frame{};
    std::uint16_t xExponent = Word(x + kExponent);
    std::uint16_t yExponent = Word(y + kExponent);
    const std::uint16_t sign = (xExponent ^ yExponent) & kSignBit;
    xExponent &= kExponentMask;
    yExponent &= kExponentMask;
    std::uint16_t sum = static_cast<std::uint16_t>(xExponent + yExponent);
    if (xExponent >= kMaxExponent || yExponent >= kMaxExponent || sum > kMaxExponent + kBiasMinus1) {
        PutInfinity12(x, sign);
        return;
    }
    if (sum <= kBiasMinus1 - 63) {
        SetDword(x + kHigh, 0);
        SetDword(x + kMiddle, 0);
        SetDword(x + kLow, 0);
        return;
    }
    if (xExponent == 0) {
        ++sum;  // a denormal's mantissa was shifted once
        if (IsZero12(x)) {
            SetWord(x + kExponent, 0);
            return;
        }
    }
    if (yExponent == 0) {
        ++sum;
        if (IsZero12(y)) {
            SetDword(x + kHigh, 0);
            SetDword(x + kMiddle, 0);
            SetDword(x + kLow, 0);
            return;
        }
    }
    std::uint8_t* const base = frame.product;
    for (int i = 0; i < 5; ++i) {
        const std::uint8_t* p = x + i * 2;
        const std::uint8_t* q = y + 8;
        frame.count = 5 - i;
        do {
            const std::uint32_t product = static_cast<std::uint32_t>(Word(p)) * Word(q);
            std::uint8_t* const r = base + i * 2;
            std::uint32_t result;
            const std::int32_t carry = AddLong(Dword(r), product, &result);
            SetDword(r, result);
            if (carry != 0) {
                SetWord(r + 4, static_cast<std::uint16_t>(Word(r + 4) + 1));
            }
            p += 2;
            q -= 2;
        } while (--frame.count != 0);
    }
    sum = static_cast<std::uint16_t>(sum - kBiasMinus1);
    // Normalize.
    if (static_cast<std::int16_t>(sum) > 0) {
        while ((base[11] & 0x80) == 0) {
            ShiftLeft12(base);
            --sum;
            if (static_cast<std::int16_t>(sum) <= 0) {
                break;
            }
        }
    }
    if (static_cast<std::int16_t>(sum) <= 0) {
        --sum;
        if (static_cast<std::int16_t>(sum) < 0) {
            int shifts = -static_cast<std::int16_t>(sum);
            sum = static_cast<std::uint16_t>(sum + shifts);
            int sticky = 0;
            do {
                if ((base[0] & 1) != 0) {
                    ++sticky;
                }
                ShiftRight12(base);
            } while (--shifts != 0);
            if (sticky != 0) {
                base[0] |= 1;
            }
        }
    }
    // Round.
    if (Word(base) > kRoundingHalf || (Dword(base) & kGuardAndLowBit) == kExactHalfOdd) {
        if (Dword(base + 2) == 0xFFFFFFFF) {
            SetDword(base + 2, 0);
            if (Dword(base + 6) == 0xFFFFFFFF) {
                SetDword(base + 6, 0);
                if (Word(base + 10) == 0xFFFF) {
                    SetWord(base + 10, 0x8000);
                    ++sum;
                } else {
                    SetWord(base + 10, static_cast<std::uint16_t>(Word(base + 10) + 1));
                }
            } else {
                SetDword(base + 6, Dword(base + 6) + 1);
            }
        } else {
            SetDword(base + 2, Dword(base + 2) + 1);
        }
    }
    if (sum >= kMaxExponent) {
        PutInfinity12(x, sign);
        return;
    }
    SetWord(x + kExtension, Word(base + 2));
    SetDword(x + kManLow, Dword(base + kMiddle));
    SetDword(x + kManHigh, Dword(base + kHigh));
    SetWord(x + kExponent, static_cast<std::uint16_t>(sum | sign));
}

// __multtenpow12 0x62e952: *x *= 10^power, from the CRT's tables (seven
// entries per octal digit of the power: 10^1..10^7, 10^8..10^56, ...).
// mult12 == 0 clears the 16-bit extension first.
constexpr int kPowersPerDigit = 7;

void MultiplyTenPower12(std::uint8_t* x, std::int32_t power, std::int32_t mult12) {
    if (power == 0) {
        return;
    }
    const game::CrtLongDouble12* table = game::g_crtPowersOfTen.get();
    if (power < 0) {
        power = -power;
        table = game::g_crtNegativePowersOfTen.get();
    }
    if (mult12 == 0) {
        SetWord(x, 0);
    }
    int group = 0;
    while (power != 0) {
        const int last = power & 7;
        power >>= 3;
        if (last != 0) {
            const std::uint8_t* entry = table[group * kPowersPerDigit + last - 1].bytes;
            std::uint8_t unrounded[12];
            if (Word(entry) >= kRoundingHalf) {
                // The table's value is rounded up: use it one lower.
                std::memcpy(unrounded, entry, 12);
                SetDword(unrounded + 2, Dword(unrounded + 2) - 1);
                entry = unrounded;
            }
            Ld12Multiply(x, entry);
        }
        ++group;
    }
}

// ---------------------------------------------------------------------------
// Output: $I10_OUTPUT and the cvt.c functions.

#pragma pack(push, 1)
struct Fos {  // _FloatOutStruct
    std::int16_t exponent;
    char sign;
    char manLen;
    char man[22];
};
#pragma pack(pop)

struct StrFlt {  // _strflt
    std::int32_t sign;
    std::int32_t decpt;
    std::int32_t flag;
    char* mantissa;
};

// The 80-bit long double: low mantissa, high mantissa, sign and exponent.
struct LDouble {
    std::uint32_t manLow;
    std::uint32_t manHigh;
    std::uint16_t exponent;
};

// __dtold 0x62b706: a double to an 80-bit long double.
LDouble DoubleToLong(std::uint64_t bits) {
    const auto high = static_cast<std::uint32_t>(bits >> 32);
    std::uint32_t manLow = static_cast<std::uint32_t>(bits);
    std::uint32_t manHigh = high & 0xFFFFF;
    const std::uint16_t sign = static_cast<std::uint16_t>((high >> 16) & kSignBit);
    const std::uint32_t exponent = (high >> 20) & 0x7FF;
    std::uint32_t msb = 0x80000000u;
    std::uint16_t longExponent;
    if (exponent == kDoubleMaxExponent) {
        longExponent = kMaxExponent;
    } else if (exponent == 0) {
        if (manHigh == 0 && manLow == 0) {
            return LDouble{0, 0, 0};
        }
        longExponent = 0x3C01;
        msb = 0;
    } else {
        longExponent = static_cast<std::uint16_t>(exponent + 0x3C00);
    }
    LDouble result;
    result.manHigh = (manHigh << 11) | (manLow >> 21) | msb;
    result.manLow = manLow << 11;
    while ((result.manHigh & 0x80000000u) == 0) {
        result.manHigh = (result.manHigh << 1) | (result.manLow >> 31);
        result.manLow <<= 1;
        --longExponent;
    }
    result.exponent = static_cast<std::uint16_t>(sign | longExponent);
    return result;
}

constexpr std::uint8_t kOneTenth[12] = {0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xFB, 0x3F};
constexpr std::int32_t kMaxManDigits = 21;
constexpr std::uint32_t kFFormat = 1;  // SO_FFORMAT

void ZeroOutput(Fos* fos) {
    fos->exponent = 0;
    fos->sign = ' ';
    fos->manLen = 1;
    fos->man[0] = '0';
    fos->man[1] = '\0';
}

// $I10_OUTPUT 0x62db64: the decimal digits of an 80-bit value. Returns 0
// for infinities and NaNs (text in man), otherwise 1.
std::int32_t I10Output(LDouble ld, std::int32_t digits, std::uint32_t flags, Fos* fos) {
    std::int32_t result = 1;
    const std::uint16_t sign = ld.exponent & kSignBit;
    const std::uint16_t exponent = ld.exponent & kExponentMask;
    fos->sign = sign != 0 ? '-' : ' ';
    if (exponent == 0 && ld.manHigh == 0 && ld.manLow == 0) {
        ZeroOutput(fos);
        return 1;
    }
    if (exponent == kMaxExponent) {
        fos->exponent = 1;
        const char* text;
        if ((ld.manHigh != 0x80000000u || ld.manLow != 0) && (ld.manHigh & 0x40000000u) == 0) {
            text = "1#SNAN";
        } else if (sign != 0 && ld.manHigh == 0xC0000000u && ld.manLow == 0) {
            text = "1#IND";
        } else if (ld.manHigh == 0x80000000u && ld.manLow == 0) {
            text = "1#INF";
        } else {
            text = "1#QNAN";
        }
        std::strcpy(fos->man, text);
        fos->manLen = static_cast<char>(std::strlen(text));
        return 0;
    }
    // The power of ten: r = expn * log10(2) (fixed point, 16 fraction bits)
    // with the mantissa's top byte for the fraction of log2.
    const std::int32_t r = static_cast<std::int32_t>(exponent) * 0x4D10 +
                           static_cast<std::int32_t>((exponent >> 8) + (ld.manHigh >> 24) * 2) * 0x4D - 0x134312F4;
    std::int16_t power = static_cast<std::int16_t>(r >> 16);
    std::uint8_t ld12[12];
    SetWord(ld12 + kExtension, 0);
    SetDword(ld12 + kManLow, ld.manLow);
    SetDword(ld12 + kManHigh, ld.manHigh);
    SetWord(ld12 + kExponent, exponent);
    MultiplyTenPower12(ld12, -static_cast<std::int32_t>(power), 1);
    if (Word(ld12 + kExponent) >= kBias) {
        ++power;
        Ld12Multiply(ld12, kOneTenth);
    }
    fos->exponent = power;
    if ((flags & kFFormat) != 0) {
        digits += power;
        if (digits <= 0) {
            ZeroOutput(fos);
            return 1;
        }
    }
    if (digits > kMaxManDigits) {
        digits = kMaxManDigits;
    }
    std::int32_t shift = static_cast<std::int32_t>(Word(ld12 + kExponent)) - kBiasMinus1;
    SetWord(ld12 + kExponent, 0);
    for (int k = 0; k < 8; ++k) {
        ShiftLeft12(ld12);
    }
    if (shift < 0) {
        shift = -shift & 0xFF;
        for (; shift > 0; --shift) {
            ShiftRight12(ld12);
        }
    }
    // One digit per multiplication by ten, from the top byte.
    char* p = fos->man;
    for (std::int32_t count = digits + 1; count > 0; --count) {
        std::uint8_t copy[12];
        std::memcpy(copy, ld12, 12);
        ShiftLeft12(ld12);
        ShiftLeft12(ld12);
        Add12(ld12, copy);
        ShiftLeft12(ld12);
        *p++ = static_cast<char>(ld12[11] + '0');
        ld12[11] = 0;
    }
    // Round the last digit away.
    const char last = p[-1];
    char* q = p - 2;
    char* const man = fos->man;
    if (last >= '5') {
        while (q >= man && *q == '9') {
            *q-- = '0';
        }
        if (q < man) {
            ++q;
            ++fos->exponent;
        }
        ++*q;
    } else {
        while (q >= man && *q == '0') {
            --q;
        }
        if (q < man) {
            fos->exponent = 0;
            fos->sign = ' ';
            fos->manLen = 1;
            *man = '0';
            fos->man[1] = '\0';
            return 1;
        }
    }
    const auto length = static_cast<char>(q - man + 1);
    fos->manLen = length;
    fos->man[static_cast<signed char>(length)] = '\0';
    return result;
}

// The value through the x87 stack, as _cftoe / _cftof / _cftog load it
// (fld qword / fstp qword: a signaling NaN becomes quiet).
#ifdef _WIN64
std::uint64_t ThroughX87(const double* value) {
    constexpr std::uint64_t kExponentBits = 0x7FF0000000000000ull;
    constexpr std::uint64_t kMantissaBits = 0x000FFFFFFFFFFFFFull;
    constexpr std::uint64_t kQuietBit = 0x0008000000000000ull;
    std::uint64_t bits;
    std::memcpy(&bits, value, sizeof(bits));
    if ((bits & kExponentBits) == kExponentBits && (bits & kMantissaBits) != 0) {
        bits |= kQuietBit;
    }
    return bits;
}
#else
std::uint64_t ThroughX87(const double* value) {
    std::uint64_t bits;
    __asm {
        mov eax, value
        fld qword ptr [eax]
        fstp qword ptr [bits]
    }
    return bits;
}
#endif

// _fltout2 0x62b6aa.
StrFlt* FloatOut(std::uint64_t value, StrFlt* flt, char* resultText) {
    Fos fos;
    std::memset(&fos, 0, sizeof(fos));
    const LDouble ld = DoubleToLong(value);
    flt->flag = I10Output(ld, 17, 0, &fos);
    flt->sign = fos.sign;
    flt->decpt = fos.exponent;
    std::strcpy(resultText, fos.man);
    flt->mantissa = resultText;
    return flt;
}

// _fptostr 0x62b633: `digits` digits of the mantissa into buffer (zeros
// past its end), rounded by the next one; a carry into a new leading digit
// raises decpt, otherwise the leading '0' slot is removed.
void FloatToString(char* buffer, std::int32_t digits, StrFlt* flt) {
    char* p = buffer;
    const char* mantissa = flt->mantissa;
    *p++ = '0';
    while (digits > 0) {
        *p++ = *mantissa != '\0' ? *mantissa++ : '0';
        --digits;
    }
    *p = '\0';
    if (digits >= 0 && static_cast<signed char>(*mantissa) >= '5') {
        --p;
        while (*p == '9') {
            *p-- = '0';
        }
        ++*p;
    }
    if (*buffer == '1') {
        ++flt->decpt;
    } else {
        std::memmove(buffer, buffer + 1, std::strlen(buffer + 1) + 1);
    }
}

// _shift 0x6249dd: the text moved right by n (n == 0: nothing).
void ShiftText(char* text, std::int32_t n) {
    if (n != 0) {
        std::memmove(text + n, text, std::strlen(text) + 1);
    }
}

constexpr char kExponentTemplate[] = "e+000";

// _cftoe2 0x62473b.
char* CftoeTail(char* buffer, std::int32_t digits, std::int32_t capitals, StrFlt* flt, bool gFormat) {
    if (gFormat) {
        ShiftText(buffer + (flt->sign == '-'), digits > 0);
    }
    char* p = buffer;
    if (flt->sign == '-') {
        *p++ = '-';
    }
    if (digits > 0) {
        p[0] = p[1];
        *++p = g_crtDecimalPoint;
    }
    p = std::strcpy(p + digits + (gFormat ? 0 : 1), kExponentTemplate);
    if (capitals != 0) {
        *p = 'E';
    }
    ++p;
    if (*flt->mantissa != '0') {
        std::int32_t exponent = flt->decpt - 1;
        if (exponent < 0) {
            exponent = -exponent;
            *p = '-';
        }
        ++p;
        if (exponent >= 100) {
            *p = static_cast<char>(*p + exponent / 100);
            exponent %= 100;
        }
        ++p;
        if (exponent >= 10) {
            *p = static_cast<char>(*p + exponent / 10);
            exponent %= 10;
        }
        p[1] = static_cast<char>(p[1] + exponent);
    }
    return buffer;
}

// _cftof2 0x624852.
char* CftofTail(char* buffer, std::int32_t digits, StrFlt* flt, bool gFormat) {
    const std::int32_t magnitude = flt->decpt - 1;
    if (gFormat && magnitude == digits) {
        char* const p = buffer + (flt->sign == '-') + magnitude;
        p[0] = '0';
        p[1] = '\0';
    }
    char* p = buffer;
    if (flt->sign == '-') {
        *p++ = '-';
    }
    if (flt->decpt <= 0) {
        ShiftText(p, 1);
        *p++ = '0';
    } else {
        p += flt->decpt;
    }
    if (digits > 0) {
        ShiftText(p, 1);
        *p++ = g_crtDecimalPoint;
        if (flt->decpt < 0) {
            if (gFormat) {
                digits = -flt->decpt;
            } else if (digits >= -flt->decpt) {
                digits = -flt->decpt;
            }
            ShiftText(p, digits);
            std::memset(p, '0', static_cast<std::size_t>(digits));
        }
    }
    return buffer;
}

// ---------------------------------------------------------------------------
// Input: __strgtold12, __mtold12 and _ld12cvt.

// __mtold12 0x62d5cc: the BCD digits as a normalized 12-byte value.
void DigitsToLd12(const char* digits, std::uint32_t count, std::uint8_t* ld12) {
    std::uint16_t exponent = 0x404E;
    SetDword(ld12 + kLow, 0);
    SetDword(ld12 + kMiddle, 0);
    SetDword(ld12 + kHigh, 0);
    for (; count != 0; --count) {
        std::uint8_t copy[12];
        std::memcpy(copy, ld12, 12);
        ShiftLeft12(ld12);
        ShiftLeft12(ld12);
        Add12(ld12, copy);
        ShiftLeft12(ld12);
        std::uint8_t digit[12] = {};
        SetDword(digit, static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<signed char>(*digits))));
        Add12(ld12, digit);
        ++digits;
    }
    while (Dword(ld12 + kHigh) == 0) {
        const std::uint32_t middle = Dword(ld12 + kMiddle), low = Dword(ld12 + kLow);
        SetDword(ld12 + kHigh, middle >> 16);
        SetDword(ld12 + kMiddle, (middle << 16) | (low >> 16));
        SetDword(ld12 + kLow, low << 16);
        exponent = static_cast<std::uint16_t>(exponent - 16);
    }
    while ((Dword(ld12 + kHigh) & 0x8000) == 0) {
        ShiftLeft12(ld12);
        --exponent;
    }
    SetWord(ld12 + kExponent, exponent);
}

constexpr std::uint16_t kDigitClass = 4;         // _DIGIT
constexpr std::uintptr_t kIsCtype = 0x006256cf;  // _isctype (locale; by address as the original)

// isdigit as the CRT's macro: _pctype, or _isctype for multi-byte locales.
bool IsDigit(std::int32_t c) {
    if (game::g_mbCurMax > 1) {
        return S3RE_CALL(kIsCtype, HostCrt_Isctype)(c, kDigitClass) != 0;
    }
    return (game::g_pctype.get()[c] & kDigitClass) != 0;
}

enum : std::int32_t {
    kStateInit,
    kStateEatLeadingZeros,
    kStateMantissaSign,
    kStateIntegerPart,
    kStateFraction,
    kStatePoint,
    kStateE,
    kStateExponentSign,
    kStateEatExponentZeros,
    kStateExponent,
    kStateEnd,
    kStateImplicitE,
};

constexpr std::uint32_t kMaxMantissaDigits = 25;  // stored (LD_MAX_MAN_LEN + 1)
constexpr std::uint32_t kRoundedDigits = 24;      // LD_MAX_MAN_LEN
constexpr std::int32_t kMaxDecimalExponent = 5200;

constexpr std::uint32_t kStatusUnderflow = 1;  // SLD_UNDERFLOW
constexpr std::uint32_t kStatusOverflow = 2;   // SLD_OVERFLOW
constexpr std::uint32_t kStatusNoDigits = 4;   // SLD_NODIGITS

bool IsNonZeroDigit(char c) { return c >= '1' && c <= '9'; }
bool IsExponentLetter(char c) { return c > 'C' && (c <= 'E' || (c > 'c' && c <= 'e')); }  // D E d e

// __strgtold12 0x62d693: a decimal text to a 12-byte long double. The end of
// the number goes to *end.
std::uint32_t TextToLd12(std::uint8_t* ld12, const char** end, const char* text, std::int32_t mult12,
                         std::int32_t scale, std::int32_t decpt, std::int32_t implicitE) {
    char digits[28];
    char* manp = digits;
    std::uint16_t sign = 0;
    std::int32_t exponentSign = 1;
    std::uint32_t manLength = 0;
    bool foundDigit = false, foundPoint = false, foundExponent = false;
    std::int32_t exponent = 0, manExponent = 0;
    std::uint32_t result = 0;
    const char* saved = text;
    const char* p = text;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') {
        ++p;
    }
    const char point = g_crtDecimalPoint;
    std::int32_t state = kStateInit;
    char c;
    for (;;) {
        c = *p++;
        switch (state) {
        case kStateInit:
            if (IsNonZeroDigit(c)) {
                state = kStateIntegerPart;
                --p;
            } else if (c == point) {
                state = kStatePoint;
            } else if (c == '+') {
                sign = 0;
                state = kStateMantissaSign;
            } else if (c == '-') {
                sign = kSignBit;
                state = kStateMantissaSign;
            } else if (c == '0') {
                state = kStateEatLeadingZeros;
            } else {
                --p;
                goto done;
            }
            continue;
        case kStateEatLeadingZeros:
            foundDigit = true;
            if (IsNonZeroDigit(c)) {
                state = kStateIntegerPart;
                --p;
            } else if (c == point) {
                state = kStateFraction;
            } else if (c == '+' || c == '-') {
                --p;
                state = kStateImplicitE;
            } else if (c == '0') {
                state = kStateEatLeadingZeros;
            } else if (IsExponentLetter(c)) {
                state = kStateE;
            } else {
                --p;
                goto done;
            }
            continue;
        case kStateMantissaSign:
            if (IsNonZeroDigit(c)) {
                state = kStateIntegerPart;
                --p;
            } else if (c == point) {
                state = kStatePoint;
            } else if (c == '0') {
                state = kStateEatLeadingZeros;
            } else {
                p = saved;
                goto done;
            }
            continue;
        case kStateIntegerPart:
            foundDigit = true;
            while (IsDigit(static_cast<std::uint8_t>(c))) {
                if (manLength < kMaxMantissaDigits) {
                    ++manLength;
                    *manp++ = static_cast<char>(c - '0');
                } else {
                    ++manExponent;
                }
                c = *p++;
            }
            if (c == point) {
                state = kStateFraction;
                continue;
            }
            goto after_digits;
        case kStateFraction:
            foundDigit = true;
            foundPoint = true;
            if (manLength == 0) {
                while (c == '0') {
                    --manExponent;
                    c = *p++;
                }
            }
            while (IsDigit(static_cast<std::uint8_t>(c))) {
                if (manLength < kMaxMantissaDigits) {
                    ++manLength;
                    *manp++ = static_cast<char>(c - '0');
                    --manExponent;
                }
                c = *p++;
            }
        after_digits:
            if (c == '+' || c == '-') {
                --p;
                state = kStateImplicitE;
            } else if (IsExponentLetter(c)) {
                state = kStateE;
            } else {
                --p;
                goto done;
            }
            continue;
        case kStatePoint:
            foundPoint = true;
            if (IsDigit(static_cast<std::uint8_t>(c))) {
                state = kStateFraction;
                --p;
            } else {
                p = saved;
                goto done;
            }
            continue;
        case kStateE:
            saved = p - 2;
            if (IsNonZeroDigit(c)) {
                state = kStateExponent;
                --p;
            } else if (c == '+') {
                state = kStateExponentSign;
            } else if (c == '-') {
                exponentSign = -1;
                state = kStateExponentSign;
            } else if (c == '0') {
                state = kStateEatExponentZeros;
            } else {
                p = saved;
                goto done;
            }
            continue;
        case kStateExponentSign:
            if (IsNonZeroDigit(c)) {
                state = kStateExponent;
                --p;
            } else if (c == '0') {
                state = kStateEatExponentZeros;
            } else {
                p = saved;
                goto done;
            }
            continue;
        case kStateEatExponentZeros:
            foundExponent = true;
            while (c == '0') {
                c = *p++;
            }
            if (IsNonZeroDigit(c)) {
                state = kStateExponent;
                --p;
            } else {
                --p;
                goto done;
            }
            continue;
        case kStateExponent: {
            foundExponent = true;
            std::int32_t value = 0;
            while (IsDigit(static_cast<std::uint8_t>(c))) {
                value = value * 10 + (static_cast<signed char>(c) - '0');
                if (value > kMaxDecimalExponent) {
                    value = kMaxDecimalExponent + 1;
                    break;
                }
                c = *p++;
            }
            exponent = value;
            while (IsDigit(static_cast<std::uint8_t>(c))) {
                c = *p++;
            }
            --p;
            goto done;
        }
        case kStateImplicitE:
            if (implicitE == 0) {
                --p;
                goto done;
            }
            saved = p - 1;
            if (c == '+') {
                state = kStateExponentSign;
            } else if (c == '-') {
                exponentSign = -1;
                state = kStateExponentSign;
            } else {
                p = saved;
                goto done;
            }
            continue;
        default:  // kStateEnd: never dispatched
            goto done;
        }
    }
done:
    *end = p;
    std::uint16_t outExtension = 0, outExponent = 0;
    std::uint32_t outLow = 0, outHigh = 0;
    if (!foundDigit) {
        result = kStatusNoDigits;
    } else {
        char* last = manp;
        if (manLength > kRoundedDigits) {
            if (static_cast<signed char>(digits[kRoundedDigits - 1]) >= 5) {
                ++digits[kRoundedDigits - 1];
            }
            manLength = kRoundedDigits;
            last = manp - 1;
            ++manExponent;
        }
        if (manLength != 0) {
            --last;
            while (*last == 0) {
                --manLength;
                ++manExponent;
                --last;
            }
            std::uint8_t value[16] = {};
            DigitsToLd12(digits, manLength, value);
            if (exponentSign < 0) {
                exponent = -exponent;
            }
            exponent += manExponent;
            if (!foundExponent) {
                exponent += scale;
            }
            if (!foundPoint) {
                exponent -= decpt;
            }
            if (exponent > kMaxDecimalExponent) {
                outExponent = kMaxExponent;
                outHigh = 0x80000000u;
                result = kStatusOverflow;
            } else if (exponent < -kMaxDecimalExponent) {
                result = kStatusUnderflow;
            } else {
                MultiplyTenPower12(value, exponent, mult12);
                outExtension = Word(value);
                outLow = Dword(value + 2);
                outHigh = Dword(value + 6);
                outExponent = Word(value + 10);
            }
        }
    }
    SetDword(ld12 + kManHigh, outHigh);
    SetDword(ld12 + kManLow, outLow);
    SetWord(ld12 + kExponent, static_cast<std::uint16_t>(outExponent | sign));
    SetWord(ld12 + kExtension, outExtension);
    return result;
}

// _ld12cvt 0x62b441 and its mantissa helpers (three dwords, the most
// significant first).
using Mantissa = std::uint32_t[3];

// _ZeroTail 0x62b247: whether all bits from `bit` on are zero.
bool ZeroTail(const Mantissa man, std::int32_t bit) {
    std::int32_t index = bit / 32;
    const std::int32_t shift = 31 - bit % 32;
    const std::uint32_t mask = ~(0xFFFFFFFFu << shift);
    if ((man[index] & mask) != 0) {
        return false;
    }
    for (++index; index < 3; ++index) {
        if (man[index] != 0) {
            return false;
        }
    }
    return true;
}

// _IncMan 0x62b290: adds one at `bit`; returns the carry out of the top.
std::int32_t IncrementMantissa(Mantissa man, std::int32_t bit) {
    std::int32_t index = bit / 32;
    const std::uint32_t one = 1u << (31 - bit % 32);
    std::int32_t carry = AddLong(man[index], one, &man[index]);
    for (--index; index >= 0 && carry != 0; --index) {
        carry = AddLong(man[index], 1, &man[index]);
    }
    return carry;
}

// _RoundMan 0x62b2e6: keeps `precision` bits; rounds up when the next bit is
// set and any later bit too (an exact half is cut).
std::int32_t RoundMantissa(Mantissa man, std::int32_t precision) {
    const std::int32_t lastBit = precision - 1;
    const std::int32_t roundBit = lastBit + 1;
    const std::int32_t index = roundBit / 32;
    const std::int32_t shift = 31 - roundBit % 32;
    std::int32_t result = 0;
    if ((man[index] & (1u << shift)) != 0 && !ZeroTail(man, roundBit + 1)) {
        result = IncrementMantissa(man, lastBit);
    }
    man[index] &= 0xFFFFFFFFu << shift;
    for (std::int32_t k = index + 1; k < 3; ++k) {
        man[k] = 0;
    }
    return result;
}

// _ShrMan 0x62b3b4: shifted right by n bits.
void ShiftRightMantissa(Mantissa man, std::int32_t n) {
    const std::int32_t words = n / 32;
    const std::int32_t bits = n % 32;
    const std::uint32_t lowMask = ~(0xFFFFFFFFu << bits);
    std::uint32_t carried = 0;
    for (int k = 0; k < 3; ++k) {
        const std::uint32_t value = man[k];
        const std::uint32_t out = value & lowMask;
        man[k] = (value >> bits) | carried;
        carried = bits == 0 ? 0 : out << (32 - bits);  // (x86 masks a shift by 32 to 0; out is 0 then)
    }
    for (std::int32_t k = 2; k >= 0; --k) {
        man[k] = k >= words ? man[k - words] : 0;
    }
}

constexpr std::uint32_t kConvertOk = 0;
constexpr std::uint32_t kConvertOverflow = 1;
constexpr std::uint32_t kConvertUnderflow = 2;

std::uint32_t Ld12Convert(const std::uint8_t* ld12, void* result, const game::CrtFloatFormat& format) {
    const std::uint16_t top = Word(ld12 + kExponent);
    const std::uint32_t sign = top & kSignBit;
    std::int32_t exponent = static_cast<std::int32_t>(top & kExponentMask) - 0x3FFF;
    Mantissa man = {Dword(ld12 + kManHigh), Dword(ld12 + kManLow),
                    static_cast<std::uint32_t>(Word(ld12 + kExtension)) << 16};
    std::uint32_t biased = 0;
    std::uint32_t status;
    if (exponent == -0x3FFF) {
        if (man[0] == 0 && man[1] == 0 && man[2] == 0) {
            status = kConvertOk;
        } else {
            man[0] = man[1] = man[2] = 0;
            status = kConvertUnderflow;
        }
    } else {
        Mantissa saved = {man[0], man[1], man[2]};
        if (RoundMantissa(man, format.precision) != 0) {
            ++exponent;
        }
        if (exponent < format.minExponent - format.precision) {
            man[0] = man[1] = man[2] = 0;
            status = kConvertUnderflow;
        } else if (exponent <= format.minExponent) {
            std::memcpy(man, saved, sizeof(man));
            ShiftRightMantissa(man, format.minExponent - exponent);
            RoundMantissa(man, format.precision);
            ShiftRightMantissa(man, format.exponentWidth + 1);
            status = kConvertUnderflow;
        } else if (exponent >= format.maxExponent) {
            man[0] = man[1] = man[2] = 0;
            man[0] |= 0x80000000u;
            ShiftRightMantissa(man, format.exponentWidth);
            biased = static_cast<std::uint32_t>(format.maxExponent + format.bias);
            status = kConvertOverflow;
        } else {
            biased = static_cast<std::uint32_t>(exponent + format.bias);
            man[0] &= 0x7FFFFFFFu;
            ShiftRightMantissa(man, format.exponentWidth);
            status = kConvertOk;
        }
    }
    const std::uint32_t top32 =
        (biased << (31 - format.exponentWidth)) | (sign != 0 ? 0x80000000u : 0) | man[0];
    if (format.formatWidth == 64) {
        auto* out = static_cast<std::uint32_t*>(result);
        out[1] = top32;
        out[0] = man[1];
    } else if (format.formatWidth == 32) {
        *static_cast<std::uint32_t*>(result) = top32;
    }
    return status;
}

}  // namespace

// ---------------------------------------------------------------------------
// The host versions.

// Purpose: Adds two 32-bit numbers for the C runtime's long double code and
// reports the carry.
std::int32_t __cdecl HostAddLong(std::uint32_t a, std::uint32_t b, std::uint32_t* sum) {
    return AddLong(a, b, sum);
}

// Purpose: Formats a double for printf's %e / %E (precision digits after
// the point).
char* __cdecl HostCftoe(const double* value, char* buffer, std::int32_t precision, std::int32_t capitals) {
    StrFlt flt;
    char digits[24];
    FloatOut(ThroughX87(value), &flt, digits);
    FloatToString(buffer + (flt.sign == '-') + (precision > 0), precision + 1, &flt);
    CftoeTail(buffer, precision, capitals, &flt, false);
    return buffer;
}

// Purpose: Formats a double for printf's %f.
char* __cdecl HostCftof(const double* value, char* buffer, std::int32_t precision) {
    StrFlt flt;
    char digits[24];
    FloatOut(ThroughX87(value), &flt, digits);
    FloatToString(buffer + (flt.sign == '-'), precision + flt.decpt, &flt);
    CftofTail(buffer, precision, &flt, false);
    return buffer;
}

// Purpose: Formats a double for printf's %g / %G: %e or %f, whichever the
// exponent asks for.
char* __cdecl HostCftog(const double* value, char* buffer, std::int32_t precision, std::int32_t capitals) {
    StrFlt flt;
    char digits[24];
    FloatOut(ThroughX87(value), &flt, digits);
    const std::int32_t magnitude = flt.decpt - 1;
    char* p = buffer + (flt.sign == '-');
    FloatToString(p, precision, &flt);
    const bool rounded = magnitude < flt.decpt - 1;  // the rounding added a digit
    const std::int32_t newMagnitude = flt.decpt - 1;
    if (newMagnitude < -4 || newMagnitude >= precision) {
        return CftoeTail(buffer, precision, capitals, &flt, true);
    }
    if (rounded) {
        while (*p++ != '\0') {
        }
        p[-2] = '\0';  // drop the last digit
    }
    return CftofTail(buffer, precision, &flt, true);
}

// Purpose: Removes trailing zeros after the decimal point (printf's %g).
void __cdecl HostCropZeros(char* buffer) {
    const char point = g_crtDecimalPoint;
    while (*buffer != '\0' && *buffer != point) {
        ++buffer;
    }
    if (*buffer++ != '\0') {
        while (*buffer != '\0' && *buffer != 'e' && *buffer != 'E') {
            ++buffer;
        }
        const char* stop = buffer--;
        while (*buffer == '0') {
            --buffer;
        }
        if (*buffer == point) {
            --buffer;
        }
        while ((*++buffer = *stop++) != '\0') {
        }
    }
}

// Purpose: Puts a decimal point into a formatted number that has none
// (printf's # flag).
void __cdecl HostForceDecimalPoint(char* buffer) {
    const char first = *buffer;
    if (first != 'e' && first != 'E') {  // tolower(*buffer) != 'e'
        do {
            ++buffer;
        } while (IsDigit(static_cast<signed char>(*buffer)));
    }
    char hold = *buffer;
    *buffer++ = g_crtDecimalPoint;
    char next;
    do {
        next = *buffer;
        *buffer = hold;
        hold = next;
    } while (*buffer++ != '\0');
}

// Purpose: Whether a double is not negative (printf's sign handling).
std::int32_t __cdecl HostPositive(const double* value) {
    return *value >= 0.0 ? 1 : 0;
}

// Purpose: Reads a number from text into a double (scanf's %lf).
std::int32_t __cdecl HostAtodbl(void* result, const char* text) {
    std::uint8_t ld12[12];
    const char* end;
    TextToLd12(ld12, &end, text, 0, 0, 0, 0);
    return static_cast<std::int32_t>(Ld12Convert(ld12, result, game::g_crtDoubleFormat));
}

// Purpose: Reads a number from text into a float (scanf's %f).
std::int32_t __cdecl HostAtoflt(void* result, const char* text) {
    std::uint8_t ld12[12];
    const char* end;
    TextToLd12(ld12, &end, text, 0, 0, 0, 0);
    return static_cast<std::int32_t>(Ld12Convert(ld12, result, game::g_crtFloatFormat));
}

namespace {

constexpr int kUseW = 1;
constexpr int kUseA = 2;
constexpr DWORD kPrecomposed = MB_PRECOMPOSED;
constexpr DWORD kPrecomposedStrict = MB_PRECOMPOSED | MB_ERR_INVALID_CHARS;

// strncnt 0x62ec4b: the length up to a terminator, at most count.
std::int32_t CountUpTo(const char* text, std::int32_t count) {
    const char* p = text;
    std::int32_t left = count;
    while (left-- != 0 && *p != '\0') {
        ++p;
    }
    return *p == '\0' ? static_cast<std::int32_t>(p - text) : count;
}

// Whether a byte lies in one of the code page's lead-byte ranges.
bool InLeadByteRange(const CPINFO& info, std::uint8_t c) {
    for (const BYTE* range = info.LeadByte; range[0] != 0 && range[1] != 0; range += 2) {
        if (c >= range[0] && c <= range[1]) {
            return true;
        }
    }
    return false;
}

}  // namespace

// Purpose: Compares two texts by the rules of a locale (the C runtime's
// _mbsnbicoll), converting them to wide characters first.
std::int32_t __cdecl HostCrtCompareStringA(std::uint32_t locale, std::uint32_t flags, const char* a,
                                           std::int32_t lengthA, const char* b, std::int32_t lengthB,
                                           std::uint32_t codePage) {
    static int use = 0;  // which API works (the original's f_use)
    if (use == 0) {
        static const wchar_t kWide[1] = {0};
        static const char kNarrow[1] = {0};
        if (CompareStringW(0, 0, kWide, 1, kWide, 1) != 0) {
            use = kUseW;
        } else if (CompareStringA(0, 0, kNarrow, 1, kNarrow, 1) != 0) {
            use = kUseA;
        } else {
            return 0;
        }
    }
    if (lengthA > 0) {
        lengthA = CountUpTo(a, lengthA);
    }
    if (lengthB > 0) {
        lengthB = CountUpTo(b, lengthB);
    }
    if (use == kUseA) {
        return CompareStringA(locale, flags, a, lengthA, b, lengthB);
    }
    if (use != kUseW) {
        return 0;
    }
    if (codePage == 0) {
        codePage = game::g_crtCodePage;
    }
    if (lengthA == 0 || lengthB == 0) {
        if (lengthA == lengthB) {
            return CSTR_EQUAL;
        }
        if (lengthB > 1) {
            return CSTR_LESS_THAN;
        }
        if (lengthA > 1) {
            return CSTR_GREATER_THAN;
        }
        CPINFO info;
        if (GetCPInfo(codePage, &info) == 0) {
            return 0;
        }
        if (lengthA > 0) {
            if (info.MaxCharSize < 2) {
                return CSTR_GREATER_THAN;
            }
            return InLeadByteRange(info, static_cast<std::uint8_t>(*a)) ? CSTR_EQUAL : CSTR_GREATER_THAN;
        }
        if (lengthB > 0) {
            if (info.MaxCharSize < 2) {
                return CSTR_LESS_THAN;
            }
            return InLeadByteRange(info, static_cast<std::uint8_t>(*b)) ? CSTR_EQUAL : CSTR_LESS_THAN;
        }
    }
    const int sizeA = MultiByteToWideChar(codePage, kPrecomposedStrict, a, lengthA, nullptr, 0);
    if (sizeA == 0) {
        return 0;
    }
    std::vector<wchar_t> wideA(static_cast<std::size_t>(sizeA));
    if (MultiByteToWideChar(codePage, kPrecomposed, a, lengthA, wideA.data(), sizeA) == 0) {
        return 0;
    }
    const int sizeB = MultiByteToWideChar(codePage, kPrecomposedStrict, b, lengthB, nullptr, 0);
    if (sizeB == 0) {
        return 0;
    }
    std::vector<wchar_t> wideB(static_cast<std::size_t>(sizeB));
    if (MultiByteToWideChar(codePage, kPrecomposed, b, lengthB, wideB.data(), sizeB) == 0) {
        return 0;
    }
    return CompareStringW(locale, flags, wideA.data(), sizeA, wideB.data(), sizeB);
}

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kCfltcvt = S3RE_CODE(0x0062498c, Crt_cfltcvt);   // _cfltcvt (verified)

constexpr std::uint16_t kKeptControlBits = 0x1C3F;   // exception masks, rounding, infinity control
constexpr std::uint16_t kPrecision53 = 0x0200;       // precision control: 53 bits
constexpr DWORD kFloatingPointErrata = 0;            // PF_FLOATING_POINT_PRECISION_ERRATA

// The Pentium FDIV test 0x624575: 1 when 4195835 / 3145727 is computed wrong.
std::int32_t HasFdivBug() {
    volatile double divisor = 3145727.0;
    volatile double dividend = 4195835.0;
    const double remainder = dividend - (dividend / divisor) * divisor;
    return remainder > 1.0 ? 1 : 0;
}

// _ms_p5_mp_test_fdiv 0x6245b3.
std::int32_t AdjustFdiv() {
    const HMODULE kernel = GetModuleHandleA("KERNEL32");
    if (kernel != nullptr) {
        using IsFeaturePresentFn = BOOL(WINAPI*)(DWORD);
        const auto isPresent = game::framework::ProcedureAs<IsFeaturePresentFn>(
            GetProcAddress(kernel, "IsProcessorFeaturePresent"));
        if (isPresent != nullptr) {
            return isPresent(kFloatingPointErrata);
        }
    }
    return HasFdivBug();
}

}  // namespace

// Purpose: The C runtime's floating point start-up: the printf / scanf
// conversion functions, the FDIV-bug flag and 53-bit x87 precision.
void __cdecl HostFpInit() {
    game::g_crtFloatConvert = S3RE_CALL(kCfltcvt, Crt_cfltcvt);
    game::g_crtCropZeros = S3RE_CALL(0x00624636, HostCropZeros);
    game::g_crtFloatAssign = S3RE_CALL(0x0062469c, Crt_fassign);
    game::g_crtForceDecimalPoint = S3RE_CALL(0x006245dc, HostForceDecimalPoint);
    game::g_crtPositive = S3RE_CALL(0x00624684, HostPositive);
    game::g_crtLongDoubleConvert = S3RE_CALL(kCfltcvt, Crt_cfltcvt);
    game::g_crtAdjustFdiv = AdjustFdiv();
    // _controlfp(_PC_53, _MCW_PC): the control word rebuilt from the fields
    // _control87 knows, with 53-bit precision.
    // (64-bit code computes with SSE2, which has no precision setting.)
#ifndef _WIN64
    std::uint16_t control;
    __asm fnstcw control
    control = static_cast<std::uint16_t>((control & kKeptControlBits) | kPrecision53);
    __asm fldcw control
    __asm fnclex
#endif
}

// Purpose: pow with x87 arguments (base in ST(1), exponent in ST(0), result
// in ST(0)): libpng's gamma tables, which PaintLib never asks for. Today's
// C runtime computes it, so a last digit may differ from MSVC 6.0's.
double __cdecl HostPowDoubles(double base, double exponent) {
    return std::pow(base, exponent);
}

#ifdef _WIN64
// (png_gamma.cpp calls HostPowDoubles itself in 64 bits.)
void HostPow() {
    NotIn64Bit("HostPow");
}
#else
__declspec(naked) void HostPow() {
    __asm {
        sub esp, 16
        fstp qword ptr [esp+8]
        fstp qword ptr [esp]
        call HostPowDoubles
        add esp, 16
        ret
    }
}
#endif

S3RE_HOST_CRT(0x00621da0, pow, HostPow);
S3RE_HOST_CRT(0x006246da, _cftoe, HostCftoe);
S3RE_HOST_CRT(0x006247fd, _cftof, HostCftof);
S3RE_HOST_CRT(0x006248f9, _cftog, HostCftog);
S3RE_HOST_CRT(0x00624636, _cropzeros, HostCropZeros);
S3RE_HOST_CRT(0x006245dc, _forcdecpt, HostForceDecimalPoint);
S3RE_HOST_CRT(0x00624684, _positive, HostPositive);
S3RE_HOST_CRT(0x0062b5d9, _atodbl, HostAtodbl);
S3RE_HOST_CRT(0x0062b606, _atoflt, HostAtoflt);
S3RE_HOST_CRT(0x0062d4f2, ___addl, HostAddLong);
S3RE_HOST_CRT(0x0062e9ce, __crtCompareStringA, HostCrtCompareStringA);
S3RE_HOST_CRT(0x0061ef6a, _FPinit, HostFpInit);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the originals (intact at their addresses in the injected build)
// against the host versions.

namespace {

using test::Context;
using test::Rng;

using CftoeFn = char*(__cdecl*)(const double*, char*, std::int32_t, std::int32_t);
using CftofFn = char*(__cdecl*)(const double*, char*, std::int32_t);
using TextFixFn = void(__cdecl*)(char*);
using PositiveFn = std::int32_t(__cdecl*)(const double*);
using AtoFn = std::int32_t(__cdecl*)(void*, const char*);
using AddLongFn = std::int32_t(__cdecl*)(std::uint32_t, std::uint32_t, std::uint32_t*);
using CompareFn = std::int32_t(__cdecl*)(std::uint32_t, std::uint32_t, const char*, std::int32_t, const char*,
                                         std::int32_t, std::uint32_t);

struct FloatFunctions {
    CftoeFn cftoe;
    CftofFn cftof;
    CftoeFn cftog;
    TextFixFn cropZeros;
    TextFixFn forceDecimalPoint;
    PositiveFn positive;
    AtoFn atodbl;
    AtoFn atoflt;
    AddLongFn addLong;
};

const FloatFunctions kOriginal{reinterpret_cast<CftoeFn>(0x006246da), reinterpret_cast<CftofFn>(0x006247fd),
                               reinterpret_cast<CftoeFn>(0x006248f9), reinterpret_cast<TextFixFn>(0x00624636),
                               reinterpret_cast<TextFixFn>(0x006245dc), reinterpret_cast<PositiveFn>(0x00624684),
                               reinterpret_cast<AtoFn>(0x0062b5d9),     reinterpret_cast<AtoFn>(0x0062b606),
                               reinterpret_cast<AddLongFn>(0x0062d4f2)};
const FloatFunctions kHost{&HostCftoe, &HostCftof, &HostCftog, &HostCropZeros, &HostForceDecimalPoint,
                           &HostPositive, &HostAtodbl, &HostAtoflt, &HostAddLong};

double FromBits(std::uint64_t bits) {
    double value;
    std::memcpy(&value, &bits, 8);
    return value;
}

// Values near rounding edges and special values, then random ones.
double RandomDouble(Rng& rng) {
    switch (rng.Below(12)) {
    case 0:
        return FromBits(rng.Next64());  // any bit pattern: NaNs, infinities, denormals
    case 1: {
        static const std::uint64_t kSpecial[] = {
            0, 0x8000000000000000ull, 0x7FF0000000000000ull, 0xFFF0000000000000ull, 0x7FF8000000000000ull,
            0xFFF8000000000000ull, 0x7FF0000000000001ull, 0x7FF4000000000000ull, 0x0000000000000001ull,
            0x000FFFFFFFFFFFFFull, 0x0010000000000000ull, 0x7FEFFFFFFFFFFFFFull, 0x3FF0000000000000ull};
        return FromBits(kSpecial[rng.Below(sizeof(kSpecial) / sizeof(kSpecial[0]))]);
    }
    case 2:  // a decimal with a final 5 (half-way at some precision)
        return (static_cast<double>(rng.Range(-100000, 100000)) * 10 + 5) / std::pow(10.0, rng.Range(1, 8));
    case 3:  // integers and k/10^n
        return static_cast<double>(rng.Range(-2000000, 2000000)) / std::pow(10.0, rng.Range(0, 6));
    case 4:  // nearly a power of ten
        return std::nextafter(std::pow(10.0, rng.Range(-30, 30)), rng.Chance(1, 2) ? 0.0 : 1e300);
    case 5:
        return std::ldexp(static_cast<double>(rng.Next32()), rng.Range(-1100, 1000));
    case 6:  // a neighbour of a short decimal
        return std::nextafter(static_cast<double>(rng.Range(-999, 999)) / 8.0 + 0.0625, rng.Chance(1, 2) ? -1e9 : 1e9);
    default:
        return static_cast<double>(static_cast<std::int32_t>(rng.Next32())) /
               static_cast<double>((rng.Next32() | 1) >> rng.Below(30));
    }
}

constexpr std::size_t kBufferSize = 1024;

struct FormatOutcome {
    std::uint32_t returned;  // relative to the buffer
    std::string text;
    std::vector<std::uint8_t> bytes;
};

bool operator==(const FormatOutcome& a, const FormatOutcome& b) {
    return a.returned == b.returned && a.bytes == b.bytes;
}

FormatOutcome Format(const FloatFunctions& f, int which, double value, std::int32_t precision, std::int32_t caps,
                     std::uint8_t fill) {
    std::vector<std::uint8_t> buffer(kBufferSize, fill);
    char* const text = reinterpret_cast<char*>(buffer.data()) + 8;
    char* returned = nullptr;
    switch (which) {
    case 0:
        returned = f.cftoe(&value, text, precision, caps);
        break;
    case 1:
        returned = f.cftof(&value, text, precision);
        break;
    default:
        returned = f.cftog(&value, text, precision, caps);
        break;
    }
    FormatOutcome outcome{static_cast<std::uint32_t>(returned - text), std::string(text), buffer};
    return outcome;
}

bool CompareFormatting(Context& ctx, const FloatFunctions& ours, int rounds, bool report) {
    Rng& rng = ctx.rng();
    for (int round = 0; round < rounds; ++round) {
        const double value = RandomDouble(rng);
        const int which = static_cast<int>(rng.Below(3));
        const std::int32_t precision = rng.Chance(1, 4) ? rng.Range(0, 40) : rng.Range(0, 18);
        const std::int32_t caps = static_cast<std::int32_t>(rng.Below(2));
        const auto fill = static_cast<std::uint8_t>(rng.Next32());
        if (which == 1 && std::fabs(value) > 1e300 && precision > 30) {
            continue;  // stays inside the buffer either way; keep the cases small
        }
        const FormatOutcome original = Format(kOriginal, which, value, precision, caps, fill);
        const FormatOutcome mine = Format(ours, which, value, precision, caps, fill);
        if (!(original == mine)) {
            if (report) {
                std::uint64_t bits;
                std::memcpy(&bits, &value, 8);
                ctx.Fail(__FILE__, __LINE__, "%s(%016llx, %d, %d): '%s' vs '%s'",
                         which == 0 ? "_cftoe" : which == 1 ? "_cftof" : "_cftog",
                         static_cast<unsigned long long>(bits), precision, caps, original.text.c_str(),
                         mine.text.c_str());
            }
            return false;
        }
        // The text helpers on the same output.
        for (int helper = 0; helper < 2; ++helper) {
            char a[kBufferSize], b[kBufferSize];
            std::memset(a, fill, sizeof(a));
            std::memset(b, fill, sizeof(b));
            std::strcpy(a, original.text.c_str());
            std::strcpy(b, original.text.c_str());
            if (helper == 0) {
                kOriginal.cropZeros(a);
                ours.cropZeros(b);
            } else {
                kOriginal.forceDecimalPoint(a);
                ours.forceDecimalPoint(b);
            }
            if (std::memcmp(a, b, sizeof(a)) != 0) {
                if (report) {
                    ctx.Fail(__FILE__, __LINE__, "%s('%s'): '%s' vs '%s'", helper == 0 ? "_cropzeros" : "_forcdecpt",
                             original.text.c_str(), a, b);
                }
                return false;
            }
        }
        if (kOriginal.positive(&value) != ours.positive(&value)) {
            if (report) {
                ctx.Fail(__FILE__, __LINE__, "_positive(%g) differs", value);
            }
            return false;
        }
    }
    return true;
}

// Number texts for scanf's conversion: well-formed, near rounding edges,
// long, odd and broken ones.
std::string RandomNumberText(Rng& rng) {
    const char point = g_crtDecimalPoint;
    std::string text;
    const int leading = static_cast<int>(rng.Below(3));
    for (int k = 0; k < leading; ++k) {
        text += " \t\n\r"[rng.Below(4)];
    }
    switch (rng.Below(8)) {
    case 0: {  // printf's output of a random double, read back
        char buffer[kBufferSize];
        const double value = RandomDouble(rng);
        const std::int32_t precision = rng.Range(0, 25);
        const int which = static_cast<int>(rng.Below(3));
        if (which == 1 && std::fabs(value) > 1e200) {
            HostCftoe(&value, buffer, precision, 0);
        } else if (which == 0) {
            HostCftoe(&value, buffer, precision, static_cast<std::int32_t>(rng.Below(2)));
        } else if (which == 1) {
            HostCftof(&value, buffer, precision);
        } else {
            HostCftog(&value, buffer, precision, 0);
        }
        text += buffer;
        break;
    }
    case 1: {  // half-way cases of doubles and floats: a long mantissa
        static const char* const kEdges[] = {"9007199254740993", "9007199254740992.5", "1e23", "8.5e-324",
                                             "4.9406564584124654e-324", "2.2250738585072011e-308",
                                             "1.7976931348623157e308", "1.7976931348623159e308", "16777217",
                                             "3.4028235e38", "3.4028236e38", "1.401298464e-45", "0.1", "2.5",
                                             "123456789012345678901234567890", "0.000000000000000000000000000001"};
        text += kEdges[rng.Below(sizeof(kEdges) / sizeof(kEdges[0]))];
        break;
    }
    default: {  // a random sign, digits, point, digits, exponent
        const char* const signs[] = {"", "+", "-"};
        text += signs[rng.Below(3)];
        const int intDigits = static_cast<int>(rng.Below(rng.Chance(1, 5) ? 40 : 6));
        for (int k = 0; k < intDigits; ++k) {
            text += static_cast<char>('0' + rng.Below(rng.Chance(1, 4) ? 1 : 10));
        }
        if (rng.Chance(2, 3)) {
            text += rng.Chance(9, 10) ? point : '.';
            const int fracDigits = static_cast<int>(rng.Below(rng.Chance(1, 5) ? 40 : 8));
            for (int k = 0; k < fracDigits; ++k) {
                text += static_cast<char>('0' + rng.Below(10));
            }
        }
        if (rng.Chance(1, 2)) {
            text += "eEdDxq+-"[rng.Below(8)];
            if (rng.Chance(1, 2)) {
                text += "+-0"[rng.Below(3)];
            }
            const int expDigits = static_cast<int>(rng.Below(6));
            for (int k = 0; k < expDigits; ++k) {
                text += static_cast<char>('0' + rng.Below(10));
            }
        }
        break;
    }
    }
    if (rng.Chance(1, 4)) {
        text += "x9+ e.-"[rng.Below(7)];
    }
    return text;
}

bool CompareReading(Context& ctx, const FloatFunctions& ours, int rounds, bool report) {
    Rng& rng = ctx.rng();
    for (int round = 0; round < rounds; ++round) {
        const std::string text = RandomNumberText(rng);
        const bool asDouble = rng.Chance(1, 2);
        std::uint32_t original[3] = {0xA5A5A5A5, 0xA5A5A5A5, 0xA5A5A5A5};
        std::uint32_t mine[3] = {0xA5A5A5A5, 0xA5A5A5A5, 0xA5A5A5A5};
        const AtoFn originalFn = asDouble ? kOriginal.atodbl : kOriginal.atoflt;
        const AtoFn ourFn = asDouble ? ours.atodbl : ours.atoflt;
        const std::int32_t originalStatus = originalFn(original, text.c_str());
        const std::int32_t ourStatus = ourFn(mine, text.c_str());
        if (originalStatus != ourStatus || std::memcmp(original, mine, sizeof(original)) != 0) {
            if (report) {
                ctx.Fail(__FILE__, __LINE__, "%s('%s'): %d %08x%08x vs %d %08x%08x", asDouble ? "_atodbl" : "_atoflt",
                         text.c_str(), originalStatus, original[1], original[0], ourStatus, mine[1], mine[0]);
            }
            return false;
        }
    }
    return true;
}

void CompareOthers(Context& ctx) {
    Rng& rng = ctx.rng();
    for (int round = 0; round < 2000; ++round) {
        const std::uint32_t a = rng.Chance(1, 3) ? 0xFFFFFFFFu - rng.Below(4) : rng.Next32();
        const std::uint32_t b = rng.Chance(1, 3) ? rng.Below(4) : rng.Next32();
        std::uint32_t sumOriginal = 0, sumOurs = 0;
        const std::int32_t carryOriginal = kOriginal.addLong(a, b, &sumOriginal);
        const std::int32_t carryOurs = HostAddLong(a, b, &sumOurs);
        if (!S3RE_EXPECT(carryOriginal == carryOurs && sumOriginal == sumOurs)) {
            break;
        }
    }
    // __crtCompareStringA: texts with letters of both cases, accented ones,
    // terminators inside; the lengths cut, zero or -1.
    const auto original = reinterpret_cast<CompareFn>(0x0062e9ce);
    const std::uint32_t locales[] = {game::g_crtMbLocaleId, 0x0409, 0x0407, 0};
    const std::uint32_t codePages[] = {0, game::g_crtMbCodePage, 1252, 932};
    for (int round = 0; round < 3000; ++round) {
        char a[24], b[24];
        for (char* text : {a, b}) {
            for (int k = 0; k < 23; ++k) {
                const char* const kChars = "aAbBzZ09 _-\xe4\xc4\xe9\xc9\x81\x9f";
                text[k] = rng.Chance(1, 12) ? '\0' : kChars[rng.Below(static_cast<std::uint32_t>(std::strlen(kChars)))];
            }
            text[23] = '\0';
        }
        if (rng.Chance(1, 2)) {
            std::memcpy(b, a, sizeof(a));
            if (rng.Chance(1, 2)) {
                b[rng.Below(23)] ^= 0x20;
            }
        }
        const std::int32_t lengths[] = {-1, 0, 1, 2, static_cast<std::int32_t>(rng.Below(24))};
        const std::int32_t lengthA = lengths[rng.Below(5)];
        const std::int32_t lengthB = lengths[rng.Below(5)];
        const std::uint32_t flags = rng.Chance(1, 2) ? NORM_IGNORECASE : 0;
        const std::uint32_t locale = locales[rng.Below(4)];
        const std::uint32_t codePage = codePages[rng.Below(4)];
        const std::int32_t expected = original(locale, flags, a, lengthA, b, lengthB, codePage);
        const std::int32_t actual = HostCrtCompareStringA(locale, flags, a, lengthA, b, lengthB, codePage);
        if (!S3RE_EXPECT_EQ(expected, actual)) {
            S3RE_LOG("  __crtCompareStringA(%x, %x, '%s', %d, '%s', %d, %u)", locale, flags, a, lengthA, b, lengthB,
                     codePage);
            break;
        }
    }
}

// _FPinit: the pointers, _adjust_fdiv, the x87 control and status words.
struct FpInitState {
    std::uint32_t pointers[6];
    std::int32_t adjustFdiv;
    std::uint16_t control;
    std::uint16_t status;
};

FpInitState RunFpInit(void (*function)(), std::uint16_t control) {
    game::g_crtAdjustFdiv = 0x5A5A5A5A;
    std::uint32_t* const pointers = reinterpret_cast<std::uint32_t*>(&game::g_crtFloatConvert);
    for (int k = 0; k < 6; ++k) {
        pointers[k] = 0;
    }
    std::uint16_t controlWord = control;
    __asm {
        fldcw controlWord
        fld1
        fldz
        fdivp st(1), st              // division by zero: a status flag to clear
        fstp st(0)
    }
    function();
    FpInitState state{};
    std::memcpy(state.pointers, pointers, sizeof(state.pointers));
    state.adjustFdiv = game::g_crtAdjustFdiv;
    std::uint16_t statusWord;
    __asm {
        fnstcw controlWord
        fnstsw statusWord
    }
    state.control = controlWord;
    state.status = statusWord;
    return state;
}

void CompareFpInit(Context& ctx) {
    std::uint32_t savedPointers[6];
    std::memcpy(savedPointers, &game::g_crtFloatConvert, sizeof(savedPointers));
    const std::int32_t savedFdiv = game::g_crtAdjustFdiv;
    std::uint16_t savedControl;
    __asm fnstcw savedControl
    const std::uint16_t controls[] = {0x027F, 0x037F, 0x007F, 0x0C7F, 0x127F, 0x033F, 0x0E3F};  // all exceptions masked
    for (std::uint16_t control : controls) {
        const FpInitState original = RunFpInit(reinterpret_cast<void (*)()>(0x0061ef6a), control);
        const FpInitState mine = RunFpInit(&HostFpInit, control);
        if (!S3RE_EXPECT(std::memcmp(&original, &mine, sizeof(original)) == 0)) {
            S3RE_LOG("  _FPinit with control 0x%04x: control 0x%04x / 0x%04x, status 0x%04x / 0x%04x, fdiv %d / %d",
                     control, original.control, mine.control, original.status, mine.status, original.adjustFdiv,
                     mine.adjustFdiv);
        }
    }
    std::memcpy(&game::g_crtFloatConvert, savedPointers, sizeof(savedPointers));
    game::g_crtAdjustFdiv = savedFdiv;
    __asm {
        fnclex
        fldcw savedControl
    }
}

// Wrong versions: %f with the last digit rounded half-down; a scanf
// conversion whose double is off by one unit in the last place.
char* __cdecl WrongCftof(const double* value, char* buffer, std::int32_t precision) {
    char* const result = HostCftof(value, buffer, precision);
    char* last = buffer + std::strlen(buffer) - 1;
    if (*last == '5') {
        *last = '4';
    }
    return result;
}

std::int32_t __cdecl WrongAtodbl(void* result, const char* text) {
    const std::int32_t status = HostAtodbl(result, text);
    static_cast<std::uint32_t*>(result)[0] ^= 1;
    return status;
}

}  // namespace

S3RE_TEST(HostFloat_MatchOriginal) {
    S3RE_EXPECT(CompareFormatting(ctx, kHost, 60000, true));
    S3RE_EXPECT(CompareReading(ctx, kHost, 60000, true));
    CompareOthers(ctx);
    CompareFpInit(ctx);
}

S3RE_TEST(HostFloat_ComparisonDetectsWrongImplementation) {
    FloatFunctions wrong = kHost;
    wrong.cftof = &WrongCftof;
    S3RE_EXPECT(!CompareFormatting(ctx, wrong, 60000, false));
    wrong = kHost;
    wrong.atodbl = &WrongAtodbl;
    S3RE_EXPECT(!CompareReading(ctx, wrong, 2000, false));
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
