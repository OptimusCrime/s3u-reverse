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
//   is unsigned short, the game's wide strings' char16_t).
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
#include "msvc6/crt_api_idioms.h"
#include "msvc6/rtti.h"
#include "msvc6/crt_thread_data.h"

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
std::size_t __cdecl Crt_wcslen(const char16_t* text);
char16_t* __cdecl Crt_wcscpy(char16_t* to, const char16_t* from);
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
std::size_t __cdecl Crt_wcslen(const char16_t* text) {
    std::size_t n = 0;
    while (text[n] != 0) {
        ++n;
    }
    return n;
}

// Purpose: Copies a wide text (C runtime wcscpy).
char16_t* __cdecl Crt_wcscpy(char16_t* to, const char16_t* from) {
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
#if !defined(S3RE_PORTABLE)
    // The 64-bit CThread::Execute is a real try / catch, handled by today's C++
    // runtime, which has its own setting. (C4535: only that function,
    // compiled with /EHa, translates; in 32 bits host_crt_eh.cpp hands
    // the translator over.)
#pragma warning(suppress : 4535)
    _set_se_translator(SystemTranslator<_se_translator_function>(translator));  // (the same record, by our name)
#endif
    const SeTranslatorFn previous = CrtGetPtd()->translator;
    CrtGetPtd()->translator = translator;
    return previous;
}

}  // namespace s3re::msvc6
