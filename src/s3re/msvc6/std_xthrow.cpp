// The MSVC 6.0 STL's error throwers (std::_Xlen and std::_Xran, xstring's
// out-of-line helpers, libs-r12). Both cdecl, no arguments, never return.
//
//   0x0061e4fa std::_Xlen(): throw length_error(string("string too long"))
//   0x0061e646 std::_Xran(): throw out_of_range(string("invalid string
//              position"))
// Each builds the message in a local std::string (its allocator byte is an
// uninitialized stack byte in the original: [ebp-0Dh] copied to [ebp-20h];
// _Tidy(false) 0x402170, then assign(text, strlen) 0x4021c0), constructs
// the error (logic_error's constructor 0x61e554, then the derived vtable)
// and throws it by value (_CxxThrowException 0x61f027; throw info
// 0x690650 / 0x67ef00). While the error is thrown the local string is
// destroyed by the unwinding (the original's unwind action 0x6547a8:
// _Tidy(true) 0x401d20); ours does that with a destructor.

#include "game/call.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/exception.h"
#include "msvc6/string.h"
#include "msvc6/throw.h"
#include "system/compiler.h"

#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {

// Our replacements called here (S3RE_CALL, game/call.h).
std::size_t __cdecl Crt_strlen(const char* s);                                         // msvc6/crt_strings.cpp

namespace {

const auto CrtStrlen = S3RE_CALL(0x00622c50, Crt_strlen);
const auto StringTidy = S3RE_CALL(0x00402170, String_Tidy);
const auto StringTidyFree = S3RE_CALL(0x00401d20, String_TidyFree);
const auto StringAssignChars = S3RE_CALL(0x004021c0, String_AssignChars);

// The message string; the unwinding of the throw destroys it.
struct MessageString {
    String s;
    ~MessageString() { StringTidyFree(&s, nullptr); }
};

// Throws an Error (length_error, out_of_range) with a message by value.
template <typename Error>
[[noreturn]] void ThrowStdError(const char* text, const ThrowInfo* info) {
    MessageString message;
    message.s.allocator = 0;  // an uninitialized stack byte in the original (never read)
    StringTidy(&message.s, nullptr, 0);
    StringAssignChars(&message.s, nullptr, text, static_cast<std::uint32_t>(CrtStrlen(text)));
    ObjectBytes<Error> error;  // destroyed through the throw info, not by this frame
    ::new (error.get()) Error(message.s);
    ThrowObject(error.get(), info);
    S3RE_UNREACHABLE();
}

}  // namespace

LengthError::LengthError(const String& text) : LogicError(text) {
    S3RE_ORIGINAL_VTABLE(this, kStdLengthError);
}

using ThrowerFn = void(__cdecl*)();

void __cdecl Std_Xlen();
void __cdecl Std_Xran();

S3RE_HOOK(0x0061e4fa, Std_Xlen, decltype(&Std_Xlen), Original_Std_Xlen, Std_Xlen);
S3RE_HOOK(0x0061e646, Std_Xran, decltype(&Std_Xran), Original_Std_Xran, Std_Xran);

// Purpose: Throws std::length_error("string too long") (a string would grow
// past max_size).
void __cdecl Std_Xlen() {
    ThrowStdError<LengthError>(game::texts::kStdStringTooLong.c_str(), game::throw_info::kStdLengthError);
}

// Purpose: Throws std::out_of_range("invalid string position") (a string
// position past the end).
void __cdecl Std_Xran() {
    ThrowStdError<OutOfRange>(game::texts::kStdInvalidStringPosition.c_str(), game::throw_info::kStdOutOfRange);
}

}  // namespace s3re::msvc6
