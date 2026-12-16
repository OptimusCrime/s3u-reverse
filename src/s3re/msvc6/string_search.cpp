// More out-of-line members of the MSVC 6.0 std::string (string.h): c_str,
// find and the comparison with C text, compiled into Dirk\Console.cpp and
// Dirk\DGlobals.cpp's units.
//
// std::string::c_str (0x00411fc0): thiscall: the buffer, or the static
//   empty string 0x6553a0 when there is none.
// std::string::find(const char* s, pos, n) (0x00409b40): thiscall, ret 0xc:
//   n == 0: pos when pos <= length, else npos. Otherwise, when pos < length
//   and n <= length - pos: candidates for the first character are found
//   with the CRT's memchr 0x61f3b0 (in the length - pos - n + 1 positions
//   left), each compared with s over n bytes; EAX = the first match's
//   position, or npos (read from the static 0x655390).
// operator!=(const string&, const char*) (0x00413ad0): __fastcall (ECX =
//   the string, EDX = the text, null meaning ""): EAX = 1 when they differ
//   (compare(0, length, text) != 0: the common prefix byte by byte, then the
//   lengths), else 0.
// std::string::compare(const string& other) (0x00441690, Dirk\LobbyDialogs.cpp's
//   unit; lobbydialogs-r15): thiscall ret 4: the common prefix with
//   `repe cmpsb` (other's missing buffer reads as "" 0x6553a0; this's is
//   not checked, read only when the common length is not 0): -1 / 1 at the
//   first difference (unsigned bytes), otherwise -1 when this is shorter,
//   1 when longer, 0 when equal.
// std::string::find(const char* s, pos) (0x005d0690, Dirk\lobbyclient.cpp's
//   unit; lobbyclient-r17): thiscall, ret 8: find(s, pos, strlen(s)) of
//   0x409b40 inlined, a null s read as "" (0x7a7868).

#include "msvc6/string.h"

#include "game/call.h"
#include "game/texts.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {

// Our replacement called here (S3RE_CALL, game/call.h; msvc6/crt_strings.cpp).
void* __cdecl Crt_memchr(const void* p, int c, std::size_t n);

namespace {

constexpr std::uintptr_t kMemchr = 0x0061f3b0;  // the CRT's memchr (cdecl)

}  // namespace

// Purpose: Standard string c_str(): the text, or "" for a string without a
// buffer.
const char* __fastcall String_CStr(const String* self, void*) {
    return detail::CStr(self);
}

// Purpose: Standard string find(text, pos, n): where the first n characters
// of `s` first occur at or after `pos` (npos if nowhere); the command-line
// parser looks for its switches with it.
std::uint32_t __fastcall String_Find(const String* self, void*, const char* s, std::uint32_t pos, std::uint32_t n) {
    if (n == 0 && pos <= self->len) {
        return pos;
    }
    const std::uint32_t length = self->len;
    if (pos < length && n <= length - pos) {
        std::uint32_t left = length - pos - n + 1;  // candidate positions
        const char* at = self->ptr + pos;
        for (;;) {
            const char* found =
                static_cast<const char*>(S3RE_CALL(kMemchr, Crt_memchr)(at, static_cast<signed char>(s[0]), left));
            if (found == nullptr) {
                break;
            }
            if (std::memcmp(found, s, n) == 0) {
                return static_cast<std::uint32_t>(found - self->ptr);
            }
            left = left - static_cast<std::uint32_t>(found - at) - 1;
            at = found + 1;
        }
    }
    return detail::Npos();
}

// Purpose: Standard string find(text, pos): where the C text `s` (null
// meaning "") first occurs at or after `pos` (npos if nowhere); used by the
// lobby client.
std::uint32_t __fastcall String_FindText(const String* self, void* edx, const char* s, std::uint32_t pos) {
    if (s == nullptr) {
        s = reinterpret_cast<const char*>(game::texts::kEmpty.address());  // "" (0x7a7868)
    }
    return String_Find(self, edx, s, pos, detail::Length(s));
}

// Purpose: Standard string comparison with C text (null counts as ""):
// whether they differ.
std::uint32_t __fastcall String_NotEqualText(const String* self, const char* text) {
    if (text == nullptr) {
        text = reinterpret_cast<const char*>(game::texts::kEmpty.address());  // "" (0x7a7868)
    }
    const std::uint32_t textLength = detail::Length(text);
    const std::uint32_t common = self->len < textLength ? self->len : textLength;
    int order = std::memcmp(self->ptr, text, common);
    if (order == 0) {
        order = self->len < textLength ? -1 : (self->len != textLength ? 1 : 0);
    }
    return order != 0 ? 1 : 0;
}

// Purpose: Standard string compare with another string (<0, 0, >0); the
// lobby code orders its name lists with it.
std::int32_t __fastcall String_CompareString(const String* self, void*, const String* other) {
    const char* otherText = other->ptr != nullptr ? other->ptr : detail::CStr(other);
    const std::uint32_t common = self->len < other->len ? self->len : other->len;
    const int order = common != 0 ? std::memcmp(self->ptr, otherText, common) : 0;
    if (order != 0) {
        return order < 0 ? -1 : 1;
    }
    if (self->len < other->len) {
        return -1;
    }
    return self->len != other->len ? 1 : 0;
}

using CStrFn = const char*(__fastcall*)(const String*, void*);
using FindFn = std::uint32_t(__fastcall*)(const String*, void*, const char*, std::uint32_t, std::uint32_t);
using FindTextFn = std::uint32_t(__fastcall*)(const String*, void*, const char*, std::uint32_t);
using NotEqualTextFn = std::uint32_t(__fastcall*)(const String*, const char*);
using CompareStringFn = std::int32_t(__fastcall*)(const String*, void*, const String*);

S3RE_HOOK(0x00411fc0, String_CStr, CStrFn, Original_String_CStr, String_CStr);
S3RE_HOOK(0x00409b40, String_Find, FindFn, Original_String_Find, String_Find);
S3RE_HOOK(0x005d0690, String_FindText, FindTextFn, Original_String_FindText, String_FindText);
S3RE_HOOK(0x00413ad0, String_NotEqualText, NotEqualTextFn, Original_String_NotEqualText, String_NotEqualText);
S3RE_HOOK(0x00441690, String_CompareString, CompareStringFn, Original_String_CompareString, String_CompareString);

// ---------------------------------------------------------------------------
// Tests: random strings over a small alphabet (so that find hits often),
// with and without buffers; texts and patterns from the same alphabet.
// Compared: EAX (c_str as the same pointer).
// ---------------------------------------------------------------------------

namespace {

struct Functions {
    CStrFn cStr;
    FindFn find;
    NotEqualTextFn notEqual;
    CompareStringFn compare = &String_CompareString;
    FindTextFn findText = &String_FindText;
};

void RandomText(test::Rng& rng, std::vector<char>& out, std::uint32_t maxLength) {
    const std::uint32_t length = rng.Below(maxLength + 1);
    out.assign(length + 1, 0);
    for (std::uint32_t i = 0; i < length; ++i) {
        out[i] = "abc\x80\xff"[rng.Below(5)];
    }
}

void CompareStrings(test::Context& ctx, const Functions& ours, int cases) {
    std::vector<char> buffer, text;
    for (int i = 0; i < cases; ++i) {
        RandomText(ctx.rng(), buffer, 24);
        String string{};
        const bool none = buffer.size() == 1 && ctx.rng().Chance(1, 2);
        string.ptr = none ? nullptr : buffer.data();
        string.len = static_cast<std::uint32_t>(buffer.size() - 1);
        string.res = string.len;
        RandomText(ctx.rng(), text, 6);
        if (ctx.rng().Chance(1, 3) && string.len > 0) {  // a pattern from the string
            const std::uint32_t at = ctx.rng().Below(string.len);
            const std::uint32_t n = 1 + ctx.rng().Below(string.len - at);
            text.assign(buffer.begin() + at, buffer.begin() + at + n);
            text.push_back(0);
        }
        const std::uint32_t pos = ctx.rng().Below(string.len + 3);
        const std::uint32_t n = ctx.rng().Chance(1, 6) ? 0 : static_cast<std::uint32_t>(text.size() - 1);
        const char* compareWith = ctx.rng().Chance(1, 8) ? nullptr : text.data();
        String other{};  // the text, or a prefix of the string (often equal or one longer/shorter)
        if (ctx.rng().Chance(1, 2) && string.len > 0) {
            other.ptr = buffer.data();
            other.len = string.len - ctx.rng().Below(2);
        } else {
            other.ptr = text.size() == 1 && ctx.rng().Chance(1, 2) ? nullptr : text.data();
            other.len = static_cast<std::uint32_t>(text.size() - 1);
        }
        other.res = other.len;
        if (!S3RE_EXPECT_EQ(reinterpret_cast<std::uintptr_t>(Original_String_CStr(&string, nullptr)),
                            reinterpret_cast<std::uintptr_t>(ours.cStr(&string, nullptr))) ||
            !S3RE_EXPECT_EQ(Original_String_Find(&string, nullptr, text.data(), pos, n),
                            ours.find(&string, nullptr, text.data(), pos, n)) ||
            !S3RE_EXPECT_EQ(Original_String_FindText(&string, nullptr, compareWith, pos),
                            ours.findText(&string, nullptr, compareWith, pos)) ||
            !S3RE_EXPECT_EQ(Original_String_NotEqualText(&string, compareWith),
                            ours.notEqual(&string, compareWith)) ||
            !S3RE_EXPECT_EQ(Original_String_CompareString(&string, nullptr, &other),
                            ours.compare(&string, nullptr, &other)) ||
            !S3RE_EXPECT_EQ(Original_String_CompareString(&other, nullptr, &string),
                            ours.compare(&other, nullptr, &string))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: length %u, pos %u, n %u", i, string.len, pos, n);
            return;
        }
    }
}

std::uint32_t __fastcall WrongFind(const String* self, void* edx, const char* s, std::uint32_t pos, std::uint32_t n) {
    // Forgets that a match may end exactly at the string's end.
    if (n > 0 && pos + n == self->len && std::memcmp(self->ptr + pos, s, n) == 0) {
        return detail::Npos();
    }
    return String_Find(self, edx, s, pos, n);
}

// Compares the lengths before the characters.
std::int32_t __fastcall WrongCompare(const String* self, void* edx, const String* other) {
    if (self->len != other->len) {
        return self->len < other->len ? -1 : 1;
    }
    return String_CompareString(self, edx, other);
}

// Starts the search one character late.
std::uint32_t __fastcall WrongFindText(const String* self, void* edx, const char* s, std::uint32_t pos) {
    return String_FindText(self, edx, s, pos + (pos < self->len ? 1 : 0));
}

}  // namespace

S3RE_TEST(StringSearch_MatchesOriginal) {
    CompareStrings(ctx, {&String_CStr, &String_Find, &String_NotEqualText}, 20000);
}

S3RE_TEST(StringSearch_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareStrings(probe, {&String_CStr, &WrongFind, &String_NotEqualText}, 20000);
    S3RE_EXPECT(probe.failures() > 0);
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    CompareStrings(probe2, {&String_CStr, &String_Find, &String_NotEqualText, &WrongCompare}, 20000);
    S3RE_EXPECT(probe2.failures() > 0);
    test::Context probe3(ctx.name(), 1, /*quiet=*/true);
    CompareStrings(probe3, {&String_CStr, &String_Find, &String_NotEqualText, &String_CompareString, &WrongFindText},
                   20000);
    S3RE_EXPECT(probe3.failures() > 0);
}

// ---------------------------------------------------------------------------
// operator==(const string&, const char*) (0x00444710, r19-part2; was
// Lobby_sub_444710): __fastcall (ECX = the string, EDX = the text, null
// meaning "" 0x7a7868), EAX = 1 when equal, else 0 (only AL set, EAX
// cleared first). The inlined compare as in operator!= 0x413ad0: the common
// prefix by repe cmpsb, then the lengths. Callers: Lobby_sub_443de0,
// Lobby_sub_448d20, CDrawThread::PromptForCD, CSoundData::
// FindDirectoryContainingFile.
// ---------------------------------------------------------------------------

// Purpose: Standard string comparison with C text (null counts as ""):
// whether they are equal.
std::uint8_t __fastcall String_EqualsText(const String* self, const char* text) {
    return String_NotEqualText(self, text) == 0 ? 1 : 0;
}

using EqualsTextFn = std::uint8_t(__fastcall*)(const String*, const char*);

S3RE_HOOK(0x00444710, String_EqualsText, decltype(&String_EqualsText), Original_String_EqualsText, String_EqualsText);

namespace {

int CompareEqualsText(test::Context& ctx, EqualsTextFn ours, int cases) {
    std::vector<char> buffer, text;
    for (int i = 0; i < cases; ++i) {
        RandomText(ctx.rng(), buffer, 8);
        String string{};
        string.ptr = buffer.size() == 1 && ctx.rng().Chance(1, 2) ? nullptr : buffer.data();
        string.len = static_cast<std::uint32_t>(buffer.size() - 1);
        string.res = string.len;
        if (ctx.rng().Chance(1, 2)) {  // the same text, or one character shorter / longer
            text.assign(buffer.begin(), buffer.end() - 1);
            if (!text.empty() && ctx.rng().Chance(1, 3)) {
                text.pop_back();
            } else if (ctx.rng().Chance(1, 3)) {
                text.push_back('a');
            }
            text.push_back(0);
        } else {
            RandomText(ctx.rng(), text, 4);
        }
        const char* compareWith = ctx.rng().Chance(1, 8) ? nullptr : text.data();
        if (!S3RE_EXPECT_EQ(Original_String_EqualsText(&string, compareWith), ours(&string, compareWith))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: length %u", i, string.len);
            return 1;
        }
    }
    return 0;
}

// Wrong: ignores the last character.
std::uint8_t __fastcall WrongEqualsText(const String* self, const char* text) {
    if (self->len > 1 && text != nullptr && std::strlen(text) == self->len &&
        std::memcmp(self->ptr, text, self->len - 1) == 0) {
        return 1;
    }
    return String_EqualsText(self, text);
}

}  // namespace

S3RE_TEST(StringEqualsText_MatchesOriginal) {
    CompareEqualsText(ctx, &String_EqualsText, 20000);
}

S3RE_TEST(StringEqualsText_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareEqualsText(probe, &WrongEqualsText, 20000) > 0);
}

}  // namespace s3re::msvc6
