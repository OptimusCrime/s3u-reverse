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

#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"
#include "test/difftest.h"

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

using CfltcvtFn = char*(__cdecl*)(double* value, char* buffer, std::int32_t format, std::int32_t precision,
                                  std::int32_t capitals);
using FassignFn = void*(__cdecl*)(std::int32_t isDouble, void* target, char* text);
using FrndFn = double(__cdecl*)(double value);
using Add12Fn = std::int32_t(__cdecl*)(std::uint32_t* x, const std::uint32_t* y);
using NakedFn = void(__cdecl*)();
using MbsnbicollFn = std::int32_t(__cdecl*)(const char* a, const char* b, std::uint32_t count);

char* __cdecl Crt_cfltcvt(double* value, char* buffer, std::int32_t format, std::int32_t precision,
                          std::int32_t capitals);
void* __cdecl Crt_fassign(std::int32_t isDouble, void* target, char* text);
double __cdecl Crt_frnd(double value);
std::int32_t __cdecl Crt_add_12(std::uint32_t* x, const std::uint32_t* y);
void Crt_fload_withFB();
std::int32_t __cdecl Crt_mbsnbicoll(const char* a, const char* b, std::uint32_t count);

S3RE_HOOK(0x0062498c, Crt_cfltcvt, CfltcvtFn, Original_Crt_cfltcvt, Crt_cfltcvt);
S3RE_HOOK(0x0062469c, Crt_fassign, FassignFn, Original_Crt_fassign, Crt_fassign);
S3RE_HOOK(0x0062d28f, Crt_frnd, FrndFn, Original_Crt_frnd, Crt_frnd);
S3RE_HOOK(0x0062d513, Crt_add_12, Add12Fn, Original_Crt_add_12, Crt_add_12);
S3RE_HOOK_NAKED(0x0062a6e5, Crt_fload_withFB, NakedFn, Original_Crt_fload_withFB, Crt_fload_withFB);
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
        std::uint32_t value = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(text));
        CrtAtoflt(&value, text);  // writes the float over it
        std::memcpy(target, &value, 4);
    }
    return target;
}

// Purpose: Rounds a value to an integer (the C runtime's pow helpers).
double __cdecl Crt_frnd(double value) {
    double rounded;
    __asm {
        fld value
        frndint
        fstp rounded
    }
    return rounded;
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
__declspec(naked) void Crt_fload_withFB() {
    __asm {
        mov eax, dword ptr [edx + 4]
        and eax, 0x7FF00000
        cmp eax, 0x7FF00000
        je special
        fld qword ptr [edx]
        ret
    special:
        mov eax, dword ptr [edx + 4]
        sub esp, 10
        or eax, 0x7FFF0000
        mov dword ptr [esp + 6], eax     // sign and exponent 0x7fff
        mov eax, dword ptr [edx + 4]
        mov ecx, dword ptr [edx]
        shld eax, ecx, 11                // the mantissa, shifted up by 11
        shl ecx, 11
        mov dword ptr [esp + 4], eax
        mov dword ptr [esp], ecx
        fld tbyte ptr [esp]
        add esp, 10
        test eax, 0                      // ZF set: the caller's `je`
        mov eax, dword ptr [edx + 4]
        ret
    }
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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: values and formats for _cfltcvt (e E f g G and others, precisions
// 0..20, edges, infinities, NaN) into guarded buffers; texts of numbers
// (signs, exponents, too many digits, junk) for _fassign as double and
// float; __frnd under every rounding mode; random 96-bit additions (with
// carries forced); __fload_withFB on finite values, infinities and NaNs
// (ST(0), EAX and ZF compared); texts differing in case and length for
// _mbsnbicoll.

namespace {

struct FloatOps {
    CfltcvtFn cfltcvt;
    FassignFn fassign;
    FrndFn frnd;
    Add12Fn add12;
    NakedFn floadWithFB;
    MbsnbicollFn mbsnbicoll;
};

const FloatOps kOurFloat{&Crt_cfltcvt, &Crt_fassign, &Crt_frnd, &Crt_add_12, &Crt_fload_withFB, &Crt_mbsnbicoll};

double RandomDouble(test::Rng& rng) {
    const double edges[] = {0.0, -0.0, 1.5, -2.25, 1e300, 123456.789, 1e-300, 0.5, 999999.5, 1e15, 2.5, -3.5,
                            4.4999999999999991, 1e308};
    double value;
    switch (rng.Below(4)) {
    case 0:
        value = edges[rng.Below(14)];
        break;
    case 1: {
        std::uint64_t bits = (static_cast<std::uint64_t>(rng.Next32()) << 32) | rng.Next32();
        if (rng.Chance(1, 3)) {
            bits |= 0x7FF0000000000000ull;  // an infinity or a NaN
            if (rng.Chance(1, 2)) {
                bits &= 0xFFF0000000000000ull;
            }
        }
        std::memcpy(&value, &bits, 8);
        break;
    }
    default:
        value = static_cast<double>(static_cast<std::int32_t>(rng.Next32())) / (1 + rng.Below(10000));
        break;
    }
    return value;
}

// _fload_withFB from a register stub: ST(0) (stored as 10 bytes), EAX, ZF.
#pragma pack(push, 1)
struct LoadResult {
    std::uint8_t st0[10];  // +0
    std::uint32_t eax;     // +10
    std::uint32_t zf;      // +14
};
#pragma pack(pop)
static_assert(sizeof(LoadResult) == 18);

void CallFload(NakedFn fn, const double* value, LoadResult* result) {
    __asm {
        mov edx, value
        mov ecx, result
        push ecx
        xor eax, eax
        cmp eax, 1                       // ZF clear before the call
        call fn
        pop ecx
        setz byte ptr [ecx + 14]
        mov dword ptr [ecx + 10], eax
        fstp tbyte ptr [ecx]
    }
}

void SetRounding(std::uint16_t mode) {
    std::uint16_t control;
    __asm fnstcw control
    control = static_cast<std::uint16_t>((control & ~0x0C00) | mode);
    __asm fldcw control
}

bool CompareFloatOnce(test::Context& ctx, const FloatOps& ours) {
    test::Rng& rng = ctx.rng();
    bool same = true;
    // _cfltcvt
    {
        double value = RandomDouble(rng);
        const std::int32_t formats[] = {'e', 'E', 'f', 'g', 'G', 'a', 0};
        const std::int32_t format = formats[rng.Below(7)];
        const std::int32_t precision = static_cast<std::int32_t>(rng.Below(21));
        const std::int32_t capitals = static_cast<std::int32_t>(rng.Below(2));
        char a[400];
        char b[400];
        std::memset(a, 0x5a, sizeof(a));
        std::memset(b, 0x5a, sizeof(b));
        double va = value;
        double vb = value;
        const char* ra = Original_Crt_cfltcvt(&va, a + 1, format, precision, capitals);
        const char* rb = ours.cfltcvt(&vb, b + 1, format, precision, capitals);
        same &= S3RE_EXPECT_EQ(ra - a, rb - b) && S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "_cfltcvt %c precision %d", format, precision);
            return false;
        }
    }
    // _fassign
    {
        const char* texts[] = {"0", "-0", "1.5", "-2.25e3", "1e400", "-1e-400", "123456789012345678901234567890",
                               "3.4028236e38", "1e-45", "abc", "", "+.5e-2", "0.1", "7e"};
        char text[64];
        std::strcpy(text, texts[rng.Below(14)]);
        const std::int32_t isDouble = static_cast<std::int32_t>(rng.Below(3)) - 1;
        std::uint8_t a[16];
        std::uint8_t b[16];
        rng.Fill(a, sizeof(a));
        std::memcpy(b, a, sizeof(a));
        const void* ra = Original_Crt_fassign(isDouble, a + 4, text);
        const void* rb = ours.fassign(isDouble, b + 4, text);
        same &= S3RE_EXPECT_EQ(static_cast<const std::uint8_t*>(ra) - a, static_cast<const std::uint8_t*>(rb) - b) &&
                S3RE_EXPECT_MEM_EQ(a, b, sizeof(a));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "_fassign \"%s\" %d", text, isDouble);
            return false;
        }
    }
    // __frnd under each rounding mode
    {
        const double value = RandomDouble(rng);
        const std::uint16_t mode = static_cast<std::uint16_t>(rng.Below(4) << 10);
        SetRounding(mode);
        const double ra = Original_Crt_frnd(value);
        const double rb = ours.frnd(value);
        SetRounding(0);
        same &= S3RE_EXPECT_MEM_EQ(&ra, &rb, sizeof(ra));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "__frnd mode %u", mode);
            return false;
        }
    }
    // ___add_12
    {
        std::uint32_t x[5];
        std::uint32_t y[3];
        rng.Fill(x, sizeof(x));
        rng.Fill(y, sizeof(y));
        for (std::uint32_t& word : x) {
            if (rng.Chance(1, 3)) {
                word = 0xFFFFFFFF;
            }
        }
        std::uint32_t xb[5];
        std::memcpy(xb, x, sizeof(x));
        const std::int32_t ra = Original_Crt_add_12(x + 1, y);
        const std::int32_t rb = ours.add12(xb + 1, y);
        same &= S3RE_EXPECT_EQ(ra, rb) && S3RE_EXPECT_MEM_EQ(x, xb, sizeof(x));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "___add_12");
            return false;
        }
    }
    // __fload_withFB
    {
        const double value = RandomDouble(rng);
        LoadResult a{};
        LoadResult b{};
        CallFload(Original_Crt_fload_withFB, &value, &a);
        CallFload(ours.floadWithFB, &value, &b);
        same &= S3RE_EXPECT_MEM_EQ(&a, &b, sizeof(a));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "__fload_withFB");
            return false;
        }
    }
    // _mbsnbicoll
    {
        const char* texts[] = {"Siedler", "siedler", "SIEDLER3", "Sied", "", "\xe4\xf6\xfc", "\xc4\xd6\xdc", "abc",
                               "abd", "a b"};
        const char* a = texts[rng.Below(10)];
        const char* b = texts[rng.Below(10)];
        const std::uint32_t count = rng.Below(10);
        same &= S3RE_EXPECT_EQ(Original_Crt_mbsnbicoll(a, b, count), ours.mbsnbicoll(a, b, count));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "_mbsnbicoll \"%s\" \"%s\" %u", a, b, count);
            return false;
        }
    }
    return same;
}

void CompareFloat(test::Context& ctx, const FloatOps& ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        if (!CompareFloatOnce(ctx, ours)) {
            return;
        }
    }
}

char* __cdecl WrongCfltcvt(double* value, char* buffer, std::int32_t format, std::int32_t precision,
                           std::int32_t capitals) {
    return Crt_cfltcvt(value, buffer, format == 'G' ? 'f' : format, precision, capitals);  // wrong: G as f
}

std::int32_t __cdecl WrongMbsnbicoll(const char* a, const char* b, std::uint32_t count) {
    return Crt_mbsnbicoll(a, b, count + 1);  // wrong: one byte more
}

}  // namespace

S3RE_TEST(CrtFloat_MatchOriginal) {
    CompareFloat(ctx, kOurFloat, 5000);
}

S3RE_TEST(CrtFloat_ComparisonDetectsWrongImplementation) {
    FloatOps wrong = kOurFloat;
    wrong.cfltcvt = &WrongCfltcvt;
    test::Context probe(ctx.name(), 0x5E240015, true);
    CompareFloat(probe, wrong, 2000);
    S3RE_EXPECT(probe.failures() > 0);
    wrong = kOurFloat;
    wrong.mbsnbicoll = &WrongMbsnbicoll;
    test::Context probe2(ctx.name(), 0x5E240016, true);
    CompareFloat(probe2, wrong, 2000);
    S3RE_EXPECT(probe2.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
