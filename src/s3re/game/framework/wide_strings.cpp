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
// Only the result's
// leaves the function (an empty allocator's byte, never read).

#include "game/strings.h"
#include "game/tables.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "msvc6/wstring.h"
#include "game/call.h"

#include "msvc6/crt_api_idioms.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here.
namespace s3re::msvc6 {
std::int32_t HostCrt_Wcstombs(char* text, const char16_t* wide,
                              std::uint32_t count);  // ../msvc6/host_crt_locale.cpp
std::int32_t HostCrt_Mbstowcs(char16_t* wide, const char* text,
                              std::uint32_t count);  // ../msvc6/host_crt_locale.cpp
std::uint32_t HostCrt_MbsCharacterBytes(const unsigned char* text,
                                        std::uint32_t characters);  // ../msvc6/host_crt_locale.cpp
std::size_t Crt_wcslen(const char16_t* text);                       // ../msvc6/crt_misc.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

S3RE_FUNCTION(0x0060b6a0, WideToNarrowString);

// Purpose: Converts a 16-bit text (an edit field's) to an 8-bit string.
msvc6::String WideToNarrowString(const msvc6::WString& source) {
    msvc6::String text;
    const auto bytes = static_cast<std::uint32_t>(source.size() * 2 + 2);
    std::vector<char> buffer(bytes);
    std::uint32_t position = 0;
    while (position < source.size()) {
        position +=
            static_cast<std::uint32_t>(msvc6::HostCrt_Wcstombs(buffer.data(), source.c_str() + position, bytes));
        text = buffer.data();
    }
    return text;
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
// (as result), the result's text, length, capacity and count byte.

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

S3RE_FUNCTION(0x0060b840, NarrowToWideString);

// Purpose: Converts an 8-bit string to a 16-bit text (for an edit field).
msvc6::WString NarrowToWideString(const msvc6::String& source) {
    msvc6::WString text;
    const auto characters = static_cast<std::uint32_t>(source.size() + 1);
    std::vector<char16_t> buffer(characters);
    std::uint32_t position = 0;
    while (position < source.size()) {
        const char* const piece = source.c_str() + position;
        msvc6::HostCrt_Mbstowcs(buffer.data(), piece, characters);
        position += msvc6::HostCrt_MbsCharacterBytes(msvc6::MultibyteText(piece), characters);
        text.assign(buffer.data(), msvc6::Crt_wcslen(buffer.data()));
    }
    return text;
}

// Tests: random narrow texts of ASCII and Latin-1 characters (no zero
// characters, see above), sometimes empty or without buffer, and sources
// whose count byte says shared. Compared: EAX (as result), the result's
// text, length, capacity and count byte.

}  // namespace s3re::game
