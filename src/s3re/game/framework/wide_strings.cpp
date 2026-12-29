// WideToNarrowString (0x0060b6a0, our name): the framework's conversion of
// a 16-bit std::wstring to a std::string (used by CEditControl::GetText
// 0x418a10). A compiler-made __fastcall helper: ECX = the result object
// (constructed here), EDX = the source; no stack arguments. EAX = result.
//
// A local string; a buffer of length * 2 + 2 bytes from operator new; when
// there is one and the source isn't empty, a loop from position 0: the
// CRT's wcstombs 0x622308(buffer, characters + position, length * 2 + 2)
// (the static empty wide string for a source without buffer), position +=
// its result, and the local = string(buffer) (through a temporary, which
// assign(temporary, 0, npos) shares), while position < length (re-read).
// So the local ends as the conversion of the last piece; wcstombs's -1 for
// an unconvertible character ends the loop when it happens at position 0
// and steps one character back otherwise, and a 0 (a zero character first)
// would loop for ever (kept as in the original). Then operator delete
// (buffer) (also when null), the result = assign(local, 0, 0xFFFFFFFF),
// and the local's ~string.
//
// Allocator bytes: the local's, the temporaries' and the result's come from
// uninitialized stack bytes of the original; ours use 0. Only the result's
// leaves the function (an empty allocator's byte, never read).

#include "game/tables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"
#include "game/call.h"

#include "msvc6/crt_api_idioms.h"

#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
std::int32_t __cdecl HostCrt_Wcstombs(char* text, const char16_t* wide,
                                      std::uint32_t count);                       // ../msvc6/host_crt_locale.cpp
std::int32_t __cdecl HostCrt_Mbstowcs(char16_t* wide, const char* text,
                                      std::uint32_t count);  // ../msvc6/host_crt_locale.cpp
std::uint32_t __cdecl HostCrt_MbsCharacterBytes(const unsigned char* text,
                                                std::uint32_t characters);  // ../msvc6/host_crt_locale.cpp
std::size_t __cdecl Crt_wcslen(const char16_t* text);                              // ../msvc6/crt_misc.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

constexpr std::uintptr_t kWcstombs = 0x00622308;  // the CRT's wcstombs
constexpr std::uint32_t kAll = 0xFFFFFFFFu;

}  // namespace

msvc6::String* __fastcall WideToNarrowString(msvc6::String* result, const msvc6::WString* source);
using WideToNarrowFn = decltype(&WideToNarrowString);
S3RE_HOOK(0x0060b6a0, WideToNarrowString, WideToNarrowFn, Original_WideToNarrowString, WideToNarrowString);

// Purpose: Converts a 16-bit text (an edit field's) to an 8-bit string.
msvc6::String* __fastcall WideToNarrowString(msvc6::String* result, const msvc6::WString* source) {
    msvc6::String text{};
    msvc6::String_Tidy(&text, nullptr, 0);
    auto* buffer = static_cast<char*>(msvc6::GameOperatorNew(source->len * 2 + 2));
    if (buffer != nullptr && source->len != 0) {
        std::uint32_t position = 0;
        do {
            const char16_t* characters = source->ptr != nullptr ? source->ptr : &g_wstringNullBuffer[0];
            position += static_cast<std::uint32_t>(S3RE_CALL(kWcstombs, msvc6::HostCrt_Wcstombs)(buffer, characters + position, source->len * 2 + 2));
            msvc6::String piece{};
            msvc6::String_Tidy(&piece, nullptr, 0);
            msvc6::String_AssignChars(&piece, nullptr, buffer, msvc6::detail::Length(buffer));
            msvc6::String_AssignSubstr(&text, nullptr, &piece, 0, msvc6::detail::Npos());
            msvc6::String_Tidy(&piece, nullptr, 1);
        } while (position < source->len);
    }
    msvc6::GameOperatorDelete(buffer);
    result->allocator = 0;
    msvc6::detail::Clear(result);
    msvc6::String_AssignSubstr(result, nullptr, &text, 0, kAll);
    msvc6::String_Destroy(&text, nullptr);
    return result;
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Random wide texts of ASCII and Latin-1 characters (no zero characters:
// one would end a piece and then loop for ever in both; no characters
// wcstombs can't convert in the C locale: it then leaves the buffer
// unterminated, and the string(buffer) reads the uninitialized heap block,
// which differs between the two runs here; the emulator spec, whose
// operator new hands both the same bytes, covers them), sometimes without buffer. Compared: EAX
// (as result), the result's text, length, capacity and count byte (its
// allocator byte is the original's stack garbage: not compared).

msvc6::String* __fastcall WrongWideToNarrowString(msvc6::String* result, const msvc6::WString* source);

// Wrong (also the emulator self-test's pairing): the last character dropped.
msvc6::String* __fastcall WrongWideToNarrowString(msvc6::String* result, const msvc6::WString* source) {
    WideToNarrowString(result, source);
    if (result->len > 1) {
        msvc6::String_Erase(result, nullptr, result->len - 1, 1);
    }
    return result;
}

// Wrong, for the emulator's self-test only: calls itself by its original
// address. The emulator runs the original there, so every result is right.
msvc6::String* __fastcall RecursingWideToNarrowString(msvc6::String* result, const msvc6::WString* source) {
    return S3RE_CALL(0x0060b6a0, WideToNarrowString)(result, source);
}

// ---------------------------------------------------------------------------
// NarrowToWideString (0x0060b840, session-r17): the other direction, a
// std::string to a 16-bit std::wstring (CEditControl's constructor 0x418820,
// UI 0x418b40, CLogicThread::ProcessEvents 0x525507). The same compiler-made
// __fastcall shape: ECX = the result (constructed here), EDX = the source.
//
// A local wstring (_Tidy(false) 0x4286d0); a buffer of length * 2 + 2 bytes
// from operator new; when there is one and the source isn't empty, a loop
// from position 0: the CRT's mbstowcs 0x622587(buffer, characters +
// position, length + 1) (the static empty string for a source without
// buffer), position += _mbsnbcnt 0x622543(characters + position) (pushed
// with a second argument, length + 1, which it ignores), n = wcslen(buffer)
// 0x61fe1b, and when the local's _Grow(n, true) 0x4288a0 says it holds
// characters, the n characters copied into it and its length set to n
// (with the terminating zero); while position < length (re-read). So the
// local ends as the conversion of the last piece; a zero character inside
// the source makes _mbsnbcnt 0 and loops for ever (kept as in the
// original). Then operator delete (buffer) (also when null), the result =
// assign(local, 0, npos 0x655dcc), and the local's destructor inlined
// (a count byte 0 or 0xFF: operator delete of the block, else one
// reference less).
//
// Allocator bytes: the local's comes from an uninitialized stack byte of
// the original and is copied into the result's; ours use 0 (an empty
// allocator's byte, never read; reimplementation_notes.md).

namespace {

constexpr std::uintptr_t kMbstowcs = 0x00622587;  // the CRT's mbstowcs
constexpr std::uintptr_t kMbstrlen = 0x00622543;  // the CRT's _mbsnbcnt
constexpr std::uintptr_t kWcslen = 0x0061fe1b;    // the CRT's wcslen
constexpr std::uint8_t kSharedCountUnshared = 0;
constexpr std::uint8_t kSharedCountFrozen = 0xFF;

}  // namespace

msvc6::WString* __fastcall NarrowToWideString(msvc6::WString* result, const msvc6::String* source);
using NarrowToWideFn = decltype(&NarrowToWideString);
S3RE_HOOK(0x0060b840, NarrowToWideString, NarrowToWideFn, Original_NarrowToWideString, NarrowToWideString);

// Purpose: Converts an 8-bit string to a 16-bit text (for an edit field).
msvc6::WString* __fastcall NarrowToWideString(msvc6::WString* result, const msvc6::String* source) {
    msvc6::WString text{};
    text.Tidy(0);
    auto* buffer = static_cast<char16_t*>(msvc6::GameOperatorNew(source->len * 2 + 2));
    if (buffer != nullptr && source->len != 0) {
        std::uint32_t position = 0;
        do {
            const char* characters = source->ptr != nullptr ? source->ptr : &g_stringNullBuffer[0];
            S3RE_CALL(kMbstowcs, msvc6::HostCrt_Mbstowcs)(buffer, characters + position, source->len + 1);
            characters = source->ptr != nullptr ? source->ptr : &g_stringNullBuffer[0];
            position += S3RE_CALL(kMbstrlen, msvc6::HostCrt_MbsCharacterBytes)(msvc6::MultibyteText(characters + position), source->len + 1);
            const auto n = static_cast<std::uint32_t>(S3RE_CALL(kWcslen, msvc6::Crt_wcslen)(buffer));
            if (text.Grow(n, 1)) {
                std::memcpy(text.ptr, buffer, n * 2);
                text.len = n;
                text.ptr[n] = 0;
            }
        } while (position < source->len);
    }
    msvc6::GameOperatorDelete(buffer);
    result->allocator = text.allocator;
    result->ptr = nullptr;
    result->len = 0;
    result->res = 0;
    result->AssignSubstr(&text, 0, g_wstringNpos);
    // The local's destructor.
    if (text.ptr != nullptr) {
        auto* const count = &text.ReferenceCount();
        if (*count == kSharedCountUnshared || *count == kSharedCountFrozen) {
            msvc6::GameOperatorDelete(text.Block());
        } else {
            --*count;
        }
    }
    return result;
}

// Tests: random narrow texts of ASCII and Latin-1 characters (no zero
// characters, see above), sometimes empty or without buffer, and sources
// whose count byte says shared. Compared: EAX (as result), the result's
// text, length, capacity and count byte (its allocator byte is the
// original's stack garbage: not compared).

msvc6::WString* __fastcall WrongNarrowToWideString(msvc6::WString* result, const msvc6::String* source);

// Wrong (also the emulator self-test's pairing): the last character dropped.
msvc6::WString* __fastcall WrongNarrowToWideString(msvc6::WString* result, const msvc6::String* source) {
    NarrowToWideString(result, source);
    if (result->len > 1) {
        --result->len;
        result->ptr[result->len] = 0;
    }
    return result;
}

}  // namespace s3re::game
