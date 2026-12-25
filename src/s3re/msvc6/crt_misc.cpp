// Small MSVC 6.0 C runtime functions the game calls directly (all cdecl
// unless noted):
//
// isdigit (0x0061f824) / isspace (0x0061f84c): (c) -> the class bit (4 /
//   8) of c: from the C runtime's _isctype 0x6256cf when __mb_cur_max > 1,
//   otherwise the low byte of _pctype[c] (any c: an index outside 0..255
//   reads outside the table, as in the original).
// atol (0x0061f312): skips spaces (isspace), an optional sign, then
//   decimal digits (isdigit) into a 32-bit value that wraps; '-' negates.
// atoi (0x0061f39d): atol.
// wcslen (0x0061fe1b): the length of a wide (16-bit) text (MSVC 6's wchar_t
//   is unsigned short, the game's wide strings' std::uint16_t).
// wcscpy (0x00621582): copies a wide text with its terminator; EAX = dst.
// strcpy (0x00627330): copies a text with its terminator; EAX = dst.
// type_info::operator== (0x0061f00c), thiscall (other), ret 4: 1 if the
//   decorated names (after the leading '.', +9) are equal (strcmp
//   0x624ab0), else 0.
// _set_se_translator (0x00622a47): (function) -> the previous function;
//   both in the per-thread data (+0x68), read and written through two
//   _getptd calls as in the original.

#include "common/word_size.h"
#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"
#include "msvc6/rtti.h"
#include "msvc6/crt_thread_data.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h).
std::int32_t __cdecl HostCrt_Isctype(std::int32_t c, std::int32_t mask);  // msvc6/host_crt_locale.cpp (_isctype)
int __cdecl Crt_strcmp(const char* a, const char* b);                     // msvc6/crt_strings.cpp

using CharClassFn = std::int32_t(__cdecl*)(std::int32_t c);
using AtolFn = std::int32_t(__cdecl*)(const char* text);

std::int32_t __cdecl Crt_isdigit(std::int32_t c);
std::int32_t __cdecl Crt_isspace(std::int32_t c);
std::int32_t __cdecl Crt_atol(const char* text);
std::int32_t __cdecl Crt_atoi(const char* text);
std::size_t __cdecl Crt_wcslen(const std::uint16_t* text);
std::uint16_t* __cdecl Crt_wcscpy(std::uint16_t* to, const std::uint16_t* from);
char* __cdecl Crt_strcpy(char* to, const char* from);
std::int32_t __fastcall TypeInfo_Equals(const rtti::TypeDescriptor* self, void* edx, const rtti::TypeDescriptor* other);
SeTranslatorFn __cdecl Crt_set_se_translator(SeTranslatorFn translator);

S3RE_HOOK(0x0061f824, Crt_isdigit, decltype(&Crt_isdigit), Original_Crt_isdigit, Crt_isdigit);
S3RE_HOOK(0x0061f84c, Crt_isspace, decltype(&Crt_isspace), Original_Crt_isspace, Crt_isspace);
S3RE_HOOK(0x0061f312, Crt_atol, decltype(&Crt_atol), Original_Crt_atol, Crt_atol);
S3RE_HOOK(0x0061f39d, Crt_atoi, decltype(&Crt_atoi), Original_Crt_atoi, Crt_atoi);
using WcslenFn = decltype(&Crt_wcslen);
S3RE_HOOK(0x0061fe1b, Crt_wcslen, WcslenFn, Original_Crt_wcslen, Crt_wcslen);
using WcscpyFn = decltype(&Crt_wcscpy);
S3RE_HOOK(0x00621582, Crt_wcscpy, WcscpyFn, Original_Crt_wcscpy, Crt_wcscpy);
using StrcpyFn = decltype(&Crt_strcpy);
S3RE_HOOK(0x00627330, Crt_strcpy, StrcpyFn, Original_Crt_strcpy, Crt_strcpy);
using TypeInfoEqualsFn = decltype(&TypeInfo_Equals);
S3RE_HOOK(0x0061f00c, TypeInfo_Equals, TypeInfoEqualsFn, Original_TypeInfo_Equals, TypeInfo_Equals);
using SetTranslatorFn = decltype(&Crt_set_se_translator);
S3RE_HOOK(0x00622a47, Crt_set_se_translator, SetTranslatorFn, Original_Crt_set_se_translator,
          Crt_set_se_translator);

namespace {

constexpr std::int32_t kDigit = 4;  // _DIGIT
constexpr std::int32_t kSpace = 8;  // _SPACE

const auto CrtIsCtype = S3RE_CALL(0x006256cf, HostCrt_Isctype);  // _isctype
const auto CrtStrcmp = S3RE_CALL(0x00624ab0, Crt_strcmp);        // strcmp

// The class test the CRT's ctype macros expand to.
std::int32_t CharIs(std::int32_t c, std::int32_t mask) {
    if (game::g_mbCurMax > 1) {
        return CrtIsCtype(c, mask);
    }
    return game::g_pctype.get()[c] & mask;
}

}  // namespace

// Purpose: Whether a character is a decimal digit (C runtime isdigit).
std::int32_t __cdecl Crt_isdigit(std::int32_t c) {
    return CharIs(c, kDigit);
}

// Purpose: Whether a character is white space (C runtime isspace).
std::int32_t __cdecl Crt_isspace(std::int32_t c) {
    return CharIs(c, kSpace);
}

// Purpose: Reads a decimal number from a text (C runtime atol), e.g. values
// of the game's configuration and serial texts.
std::int32_t __cdecl Crt_atol(const char* text) {
    const auto next = [&text] { return static_cast<std::int32_t>(static_cast<unsigned char>(*text++)); };
    std::int32_t c = next();
    while (CharIs(c, kSpace) != 0) {
        c = next();
    }
    const std::int32_t sign = c;
    if (sign == '-' || sign == '+') {
        c = next();
    }
    std::uint32_t total = 0;
    while (CharIs(c, kDigit) != 0) {
        total = total * 10 + static_cast<std::uint32_t>(c - '0');
        c = next();
    }
    return static_cast<std::int32_t>(sign == '-' ? 0 - total : total);
}

// Purpose: Reads a decimal number from a text (C runtime atoi).
std::int32_t __cdecl Crt_atoi(const char* text) {
    return Crt_atol(text);
}

// Purpose: The length of a wide text (C runtime wcslen).
std::size_t __cdecl Crt_wcslen(const std::uint16_t* text) {
    std::size_t n = 0;
    while (text[n] != 0) {
        ++n;
    }
    return n;
}

// Purpose: Copies a wide text (C runtime wcscpy).
std::uint16_t* __cdecl Crt_wcscpy(std::uint16_t* to, const std::uint16_t* from) {
    std::size_t i = 0;
    do {
        to[i] = from[i];
    } while (from[i++] != 0);
    return to;
}

// Purpose: Copies a text (C runtime strcpy).
char* __cdecl Crt_strcpy(char* to, const char* from) {
    std::size_t i = 0;
    do {
        to[i] = from[i];
    } while (from[i++] != 0);
    return to;
}

// Purpose: Compares two run-time type descriptors (typeid(a) == typeid(b)).
std::int32_t __fastcall TypeInfo_Equals(const rtti::TypeDescriptor* self, void* /*edx*/, const rtti::TypeDescriptor* other) {
    return CrtStrcmp(other->name + 1, self->name + 1) == 0 ? 1 : 0;
}

// Purpose: Installs the function that turns Win32 structured exceptions
// into C++ exceptions for the calling thread (C runtime _set_se_translator;
// Win32::CThread::OnStart).
SeTranslatorFn __cdecl Crt_set_se_translator(SeTranslatorFn translator) {
#if S3RE_64BIT() && !defined(S3RE_PORTABLE)  // (without Windows there are no structured exceptions)
    // The 64-bit CThread::Execute is a real try / catch, handled by today's C++
    // runtime, which has its own setting. (C4535: only that function,
    // compiled with /EHa, translates; in 32 bits host_crt_eh.cpp hands
    // the translator over.)
#pragma warning(suppress : 4535)
    _set_se_translator(reinterpret_cast<_se_translator_function>(translator));  // (the same record, by our name)
#endif
    const SeTranslatorFn previous = CrtGetPtd()->translator;
    CrtGetPtd()->translator = translator;
    return previous;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: characters -1..255 (and a few far outside, which read near the
// table), with __mb_cur_max 1 and 2; texts of spaces, signs, digits and
// letters, long digit runs (wrap-around); wide and narrow texts at offsets
// 0..3 with guard bytes; type names equal, different and differing only in
// the skipped first byte; the translator swapped and restored. Compared:
// results and every buffer byte.

namespace {

struct MiscOps {
    CharClassFn isdigit, isspace;
    AtolFn atol, atoi;
    WcslenFn wcslen;
    WcscpyFn wcscpy;
    StrcpyFn strcpy;
    TypeInfoEqualsFn typeEquals;
    SetTranslatorFn setTranslator;
};

void FillNumberText(test::Rng& rng, char* p, std::size_t size) {
    const char alphabet[] = {' ', '\t', '\n', '-', '+', '0', '1', '5', '9', 'a', 'x', '\x80', '\xa0'};
    for (std::size_t i = 0; i < size; ++i) {
        p[i] = rng.Chance(1, 3) ? static_cast<char>('0' + rng.Below(10)) : alphabet[rng.Below(13)];
    }
    p[size - 1] = 0;
    if (rng.Chance(1, 8)) {
        p[rng.Below(static_cast<std::uint32_t>(size))] = 0;
    }
}

void CompareMisc(test::Context& ctx, const MiscOps& candidate, int cases) {
    const MiscOps original{Original_Crt_isdigit, Original_Crt_isspace, Original_Crt_atol, Original_Crt_atoi,
                           Original_Crt_wcslen, Original_Crt_wcscpy, Original_Crt_strcpy,
                           Original_TypeInfo_Equals, Original_Crt_set_se_translator};
    std::int32_t& mbCurMax = game::g_mbCurMax.get();
    const std::int32_t savedMbCurMax = mbCurMax;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        const int op = static_cast<int>(rng.Below(8));
        mbCurMax = rng.Chance(1, 4) ? 2 : 1;
        constexpr std::size_t kSize = 80;
        alignas(8) char text[2][kSize + 8];
        alignas(8) std::uint16_t wide[2][kSize + 8];
        char from[kSize];
        std::uint16_t wideFrom[kSize];
        FillNumberText(rng, from, kSize);
        for (std::size_t k = 0; k < kSize; ++k) {
            wideFrom[k] = rng.Chance(1, 20) ? 0 : static_cast<std::uint16_t>(rng.Next32());
        }
        wideFrom[kSize - 1] = 0;
        rng.Fill(text[0], sizeof(text[0]));
        std::memcpy(text[1], text[0], sizeof(text[0]));
        rng.Fill(wide[0], sizeof(wide[0]));
        std::memcpy(wide[1], wide[0], sizeof(wide[0]));
        const std::size_t offset = rng.Below(4);
        std::int32_t c = rng.Chance(1, 16) ? static_cast<std::int32_t>(rng.Range(-300, 600))
                                           : static_cast<std::int32_t>(rng.Range(-1, 255));
        if (mbCurMax > 1 && (c < -1 || c > 255)) {
            c &= 0xFF;  // _isctype converts others through GetStringTypeA
        }
        // Type descriptors: name bytes from a small alphabet, the first one
        // ('.' normally) random so that a comparison from +8 would differ.
        alignas(4) std::uint8_t typeA[24], typeB[24];
        rng.Fill(typeA, sizeof(typeA));
        for (std::size_t k = 8; k < sizeof(typeA); ++k) {
            typeA[k] = static_cast<std::uint8_t>("AV?@x"[rng.Below(5)]);
        }
        typeA[sizeof(typeA) - 1 - rng.Below(6)] = 0;
        std::memcpy(typeB, typeA, sizeof(typeA));
        typeB[8] = static_cast<std::uint8_t>(rng.Next32());
        if (rng.Chance(1, 2)) {
            typeB[9 + rng.Below(8)] ^= 1;
        }
        const auto translator = reinterpret_cast<SeTranslatorFn>(static_cast<std::uintptr_t>(rng.Next32()));
        std::uint32_t results[2] = {};
        for (int k = 0; k < 2; ++k) {
            const MiscOps& ops = k == 0 ? original : candidate;
            std::uint32_t r = 0;
            switch (op) {
            case 0: r = static_cast<std::uint32_t>(ops.isdigit(c)); break;
            case 1: r = static_cast<std::uint32_t>(ops.isspace(c)); break;
            case 2: r = static_cast<std::uint32_t>(ops.atol(from + offset)); break;
            case 3: r = static_cast<std::uint32_t>(ops.atoi(from + offset)); break;
            case 4: r = static_cast<std::uint32_t>(ops.wcslen(wideFrom + offset)); break;
            case 5:
                r = static_cast<std::uint32_t>(ops.wcscpy(wide[k] + offset, wideFrom) - wide[k]);
                break;
            case 6: r = static_cast<std::uint32_t>(ops.strcpy(text[k] + offset, from) - text[k]); break;
            default:
                r = static_cast<std::uint32_t>(ops.typeEquals(reinterpret_cast<const rtti::TypeDescriptor*>(typeA), nullptr,
                                                              reinterpret_cast<const rtti::TypeDescriptor*>(typeB)));
                {
                    const SeTranslatorFn first = ops.setTranslator(translator);
                    const SeTranslatorFn back = ops.setTranslator(first);
                    r ^= static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(back)) * 2;
                }
                break;
            }
            results[k] = r;
        }
        bool same = S3RE_EXPECT_EQ(results[0], results[1]);
        same &= S3RE_EXPECT_MEM_EQ(text[0], text[1], sizeof(text[0]));
        same &= S3RE_EXPECT_MEM_EQ(wide[0], wide[1], sizeof(wide[0]));
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: op %d c %d mb %d offset %u", i, op, c, mbCurMax,
                     static_cast<unsigned>(offset));
            break;
        }
    }
    mbCurMax = savedMbCurMax;
}

std::int32_t __cdecl WrongAtol(const char* text) {
    const std::int32_t value = Crt_atol(text);
    return value < 0 ? -value : value;  // wrong: no sign
}

}  // namespace

S3RE_TEST(CrtMisc_MatchOriginal) {
    CompareMisc(ctx,
                {&Crt_isdigit, &Crt_isspace, &Crt_atol, &Crt_atoi, &Crt_wcslen, &Crt_wcscpy, &Crt_strcpy,
                 &TypeInfo_Equals, &Crt_set_se_translator},
                40000);
}

S3RE_TEST(CrtMisc_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareMisc(probe,
                {&Crt_isdigit, &Crt_isspace, &WrongAtol, &Crt_atoi, &Crt_wcslen, &Crt_wcscpy, &Crt_strcpy,
                 &TypeInfo_Equals, &Crt_set_se_translator},
                4000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::msvc6
