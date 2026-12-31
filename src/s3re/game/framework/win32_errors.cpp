// The framework's assertion and out-of-memory errors (Win32\Classes.cpp,
// RTTI names): Win32::CProgrammingError, CAssertmentFailed (with its text
// function) and COutOfMemory, and the two functions that throw them.
//
// Object layouts (the CException part is described in win32_exceptions.cpp:
// +0 vtable, +4 virtual-base pointer, +8 message string):
//   CProgrammingError (0x18 bytes): a CException.
//   CAssertmentFailed (0x24 bytes): a CProgrammingError with +0x18 the
//     failed expression (C text), +0x1c the source file (C text), +0x20 the
//     line.
//   COutOfMemory (0x18 bytes): a CRunTimeError.
//
// Win32::CProgrammingError::CProgrammingError (0x00614eb0): (const string&
//   msg, mostDerived) ret 8: if mostDerived, +4 = 0x65d924; CException(msg,
//   0); +0 = 0x65d91c. EAX = this.
// Win32::CAssertmentFailed::Describe (0x00612e80, vtable slot 1; our name):
//   (string* result) ret 4: result = "Assertment failed: " + expression +
//   ", file " + file + ", line " + _ultoa(line) + "\n", built from nine
//   temporaries in the original's order, then copied into result with the
//   default-allocator constructor 0x408cc0. EAX = result.
// Win32::CAssertmentFailed::CAssertmentFailed (0x00612a20): (expression,
//   file, line, mostDerived) ret 10h: if mostDerived, +4 = 0x65d8d4; the
//   message = string(string("" (0x7a7868))) (all three temporaries take the
//   low byte of mostDerived as allocator byte); CProgrammingError(message,
//   0); the message is erased and freed; +0x18/+0x1c/+0x20 = the arguments;
//   +0 = 0x65d8cc; then Describe() into a temporary that is split, erased
//   and freed again (the leftover of a removed log call). EAX = this.
// Win32::ThrowAssertmentFailed (0x006119b0, our name): fastcall (ECX =
//   expression, EDX = file, stack: line), never returns: new 0x24 bytes,
//   CAssertmentFailed(expression, file, line, 1) (null if new fails), thrown
//   with ThrowInfo 0x68edf0. 48 callers (the framework's assert macro).
// Win32::COutOfMemory::COutOfMemory (0x006124a0): (const string& msg,
//   mostDerived) ret 8: if mostDerived, +4 = 0x65d8c0; CRunTimeError(msg,
//   0); +0 = 0x65d8b8; then builds "Not enough memory at " + message + "."
//   and frees it again (removed log call). EAX = this.
// Win32::ThrowOutOfMemory (0x00610960, was ThrowError): fastcall (ECX = C
//   text or null, EDX = file, stack: line), never returns: message = text
//   + ", file " + file + ", line " + _itoa(line); new 0x18 bytes,
//   COutOfMemory(message, 1) (null if new fails), thrown with ThrowInfo
//   0x682f58. Called where operator new returned null.
// Those temporaries are all freed before
// the function returns, so ours use 0.
// Ours is the low byte of our own temporary's address, so this byte
// differs; the allocator of MSVC 6.0's string is an empty class that is
// never read, so it has no effect (see CLAUDE.md, "Allocator bytes").

#include "game/strings.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/exceptions.h"
#include "game/call.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <string>

// Our replacements called here.
namespace s3re::msvc6 {
char* Crt_ultoa(std::uint32_t value, char* buffer, std::uint32_t radix);  // ../msvc6/crt_convert.cpp
char* Crt_itoa(std::uint32_t value, char* buffer, std::uint32_t radix);   // ../msvc6/crt_convert.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

// Sizes of the exception objects these throw helpers allocate.
// The constructors, called through their S3.EXE addresses (ours through the
// hooks) as the throwers call them.
constexpr std::int32_t kDecimal = 10;  // _itoa's radix

using framework::CAssertmentFailed;
using framework::CException;

}  // namespace

void Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
void Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);

// The constructors under their second names, with the most-derived flag
framework::CProgrammingError::CProgrammingError(const std::string& text) : CException(text) {}

S3RE_METHOD(0x00612e80, framework::CAssertmentFailed::Describe);

// Purpose: The text of a failed assertion for the error report:
// "Assertment failed: <expression>, file <file>, line <line>" and a newline.
std::string framework::CAssertmentFailed::Describe() {
    char digits[16];
    return std::string(texts::kAssertmentFailed.c_str()) + OrEmpty(expression) + texts::kCommaFile.c_str() +
           OrEmpty(file) + texts::kCommaLine.c_str() + msvc6::Crt_ultoa(line, digits, kDecimal) +
           texts::kNewline.c_str();
}

S3RE_METHOD(0x00612a20, framework::CAssertmentFailed::CAssertmentFailed);

// Purpose: Constructor of the exception thrown by a failed assertion in the
// framework: keeps the expression, source file and line for the report.
framework::CAssertmentFailed::CAssertmentFailed(const char* expression_, const char* file_, std::uint32_t line_)
    : CProgrammingError(texts::kEmpty.c_str()), expression(expression_), file(file_), line(line_) {}

S3RE_FUNCTION(0x006119b0, Win32_ThrowAssertmentFailed);

// Purpose: The framework's assert: throws CAssertmentFailed with the failed
// expression, source file and line (ends in the game's error report).
void Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line) {
    throw new framework::CAssertmentFailed(expression, file, static_cast<std::uint32_t>(line));
}

S3RE_METHOD(0x006124a0, framework::COutOfMemory::COutOfMemory);

// Purpose: Constructor of the framework's out-of-memory exception (its
// message names where the allocation failed).
framework::COutOfMemory::COutOfMemory(const std::string& text) : CRunTimeError(text) {}

// The message the throwers build: text + ", file " + file + ", line " +
// _itoa(line) (0x610960..0x610b23; the same code begins ThrowWin32Error,
// ThrowHResult, ThrowTimeout and ThrowMMError, win32_throwers.cpp).
std::string Win32_PlaceMessage(const char* text, const char* file, std::int32_t line) {
    char digits[16];
    return std::string(OrEmpty(text)) + texts::kCommaFile.c_str() + OrEmpty(file) + texts::kCommaLine.c_str() +
           msvc6::Crt_itoa(line, digits, kDecimal);
}

S3RE_FUNCTION(0x00610960, Win32_ThrowOutOfMemory);

// Purpose: Throws the out-of-memory exception after operator new returned
// null, with the place (text, source file, line) in its message.
void Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line) {
    throw new framework::COutOfMemory(Win32_PlaceMessage(text, file, line));
}

}  // namespace s3re::game
