// The MSVC 6.0 C runtime's integer-to-text conversions (cdecl):
//
// xtoa (0x00621324): (value, buffer, radix, negative): '-' and the negated
//   value if `negative`, the digits (0-9, then lower-case letters) in
//   reverse, the terminator, then the digits reversed in place. EAX: the
//   byte its last swap moved to the front half (callers don't use it; kept).
// _itoa (0x00621380): (value, buffer, radix) -> buffer; negative only for
//   radix 10 and a negative value.
// _ultoa (0x006213aa): (value, buffer, radix) -> buffer, never negative.
// _ltoa (0x006212f7): the same code as _itoa (a separate copy: CGraphicsData::Open
//   and the lobby call it).

#include "hooks.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

using XtoaFn = std::uint32_t(__cdecl*)(std::uint32_t value, char* buffer, std::uint32_t radix, int negative);
using ItoaFn = char*(__cdecl*)(std::uint32_t value, char* buffer, std::uint32_t radix);

std::uint32_t __cdecl Crt_xtoa(std::uint32_t value, char* buffer, std::uint32_t radix, int negative);
char* __cdecl Crt_itoa(std::uint32_t value, char* buffer, std::uint32_t radix);
char* __cdecl Crt_ultoa(std::uint32_t value, char* buffer, std::uint32_t radix);
char* __cdecl Crt_ltoa(std::uint32_t value, char* buffer, std::uint32_t radix);

S3RE_HOOK(0x00621324, Crt_xtoa, XtoaFn, Original_Crt_xtoa, Crt_xtoa);
S3RE_HOOK(0x00621380, Crt_itoa, ItoaFn, Original_Crt_itoa, Crt_itoa);
S3RE_HOOK(0x006213aa, Crt_ultoa, ItoaFn, Original_Crt_ultoa, Crt_ultoa);
S3RE_HOOK(0x006212f7, Crt_ltoa, ItoaFn, Original_Crt_ltoa, Crt_ltoa);

namespace {
constexpr std::uint32_t kDecimal = 10;
}

// Purpose: Writes an unsigned value (or a negated one with a minus sign) as
// text in a radix (the helper of _itoa / _ultoa).
std::uint32_t __cdecl Crt_xtoa(std::uint32_t value, char* buffer, std::uint32_t radix, int negative) {
    char* p = buffer;
    if (negative != 0) {
        *p++ = '-';
        value = 0u - value;
    }
    char* first = p;
    do {
        const std::uint32_t digit = value % radix;
        value /= radix;
        *p++ = static_cast<char>(digit > 9 ? digit - 10 + 'a' : digit + '0');
    } while (value > 0);
    *p-- = 0;
    std::uint8_t moved;
    do {
        const char front = *first;
        moved = static_cast<std::uint8_t>(*p);
        *p = front;
        *first = static_cast<char>(moved);
        --p;
        ++first;
    } while (first < p);
    return moved;
}

// Purpose: A signed int as text (C runtime _itoa).
char* __cdecl Crt_itoa(std::uint32_t value, char* buffer, std::uint32_t radix) {
    const int negative = radix == kDecimal && static_cast<std::int32_t>(value) < 0 ? 1 : 0;
    Crt_xtoa(value, buffer, radix, negative);
    return buffer;
}

// Purpose: An unsigned int as text (C runtime _ultoa).
char* __cdecl Crt_ultoa(std::uint32_t value, char* buffer, std::uint32_t radix) {
    Crt_xtoa(value, buffer, radix, 0);
    return buffer;
}

// Purpose: A signed long as text (C runtime _ltoa).
char* __cdecl Crt_ltoa(std::uint32_t value, char* buffer, std::uint32_t radix) {
    const int negative = radix == kDecimal && static_cast<std::int32_t>(value) < 0 ? 1 : 0;
    Crt_xtoa(value, buffer, radix, negative);
    return buffer;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: random and edge values (0, 1, -1, INT_MIN, UINT_MAX), radix 2..36
// (mostly 10 and 16); compared: EAX and the buffer with guard bytes.

namespace {

struct ConvertOps {
    XtoaFn xtoa;
    ItoaFn itoa, ultoa, ltoa;
};

void CompareConversions(test::Context& ctx, const ConvertOps& candidate, int cases) {
    const ConvertOps original{Original_Crt_xtoa, Original_Crt_itoa, Original_Crt_ultoa, Original_Crt_ltoa};
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        const std::uint32_t edges[] = {0, 1, 0xffffffffu, 0x80000000u, 0x7fffffffu, 9, 10, 35, 36};
        const std::uint32_t value = rng.Chance(1, 4) ? edges[rng.Below(9)] : rng.Next32() >> rng.Below(32);
        const std::uint32_t radix = rng.Chance(1, 2) ? (rng.Chance(1, 2) ? 10 : 16) : 2 + rng.Below(35);
        const int op = static_cast<int>(rng.Below(4));
        const int negative = static_cast<int>(rng.Below(2));
        char a[48], b[48];
        rng.Fill(a, sizeof(a));
        std::memcpy(b, a, sizeof(a));
        std::uint32_t ra, rb;
        if (op == 0) {
            ra = original.xtoa(value, a + 2, radix, negative);
            rb = candidate.xtoa(value, b + 2, radix, negative);
        } else {
            const ItoaFn fo = op == 1 ? original.itoa : op == 2 ? original.ultoa : original.ltoa;
            const ItoaFn fc = op == 1 ? candidate.itoa : op == 2 ? candidate.ultoa : candidate.ltoa;
            ra = static_cast<std::uint32_t>(fo(value, a + 2, radix) - a);
            rb = static_cast<std::uint32_t>(fc(value, b + 2, radix) - b);
        }
        if (!S3RE_EXPECT_EQ(ra, rb) || !S3RE_EXPECT_MEM_EQ(a, b, sizeof(a))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d value %u radix %u", i, op, value, radix);
            return;
        }
    }
}

char* __cdecl WrongItoa(std::uint32_t value, char* buffer, std::uint32_t radix) {
    Crt_xtoa(value, buffer, radix, static_cast<std::int32_t>(value) < 0 ? 1 : 0);  // wrong: every radix
    return buffer;
}

}  // namespace

S3RE_TEST(CrtConvert_MatchOriginal) {
    CompareConversions(ctx, {&Crt_xtoa, &Crt_itoa, &Crt_ultoa, &Crt_ltoa}, 20000);
}

S3RE_TEST(CrtConvert_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareConversions(probe, {&Crt_xtoa, &WrongItoa, &Crt_ultoa, &Crt_ltoa}, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
