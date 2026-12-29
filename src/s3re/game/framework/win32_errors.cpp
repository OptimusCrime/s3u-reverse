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
//
// Allocator bytes: the original gives most temporaries an allocator byte
// from uninitialized stack memory. Those temporaries are all freed before
// the function returns, so ours use 0. The one that survives is Describe's
// result, whose allocator byte is the low byte of the address of the
// original's last temporary (0x408cc0 takes it from its argument's stack
// slot). Ours is the low byte of our own temporary's address, so this byte
// differs; the allocator of MSVC 6.0's string is an empty class that is
// never read, so it has no effect (see CLAUDE.md, "Allocator bytes").
//
// The throwers free their object's block if its constructor throws, and
// ThrowOutOfMemory destroys its message while the exception unwinds, as the
// originals' EH frames do (framework::ThrowWithMessage /
// ConstructThrownObject, exception_strings.h).

#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "system/exceptions.h"
#include "game/call.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_base.h"

#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
char* __cdecl Crt_ultoa(std::uint32_t value, char* buffer, std::uint32_t radix);  // ../msvc6/crt_convert.cpp
char* __cdecl Crt_itoa(std::uint32_t value, char* buffer, std::uint32_t radix);   // ../msvc6/crt_convert.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uintptr_t kItoa = 0x00621380;
constexpr std::uintptr_t kUltoa = 0x006213aa;
// Sizes of the exception objects these throw helpers allocate.
constexpr std::uint32_t kAssertmentFailedBytes = sizeof(framework::CAssertmentFailed);  // 0x24
constexpr std::uint32_t kOutOfMemoryBytes = sizeof(framework::COutOfMemory);            // 0x18
// The constructors, called through their S3.EXE addresses (ours through the
// hooks) as the throwers call them.
constexpr std::uintptr_t kAssertmentFailedCtor = 0x00612a20;
constexpr std::uintptr_t kOutOfMemoryCtor = 0x006124a0;
constexpr std::int32_t kDecimal = 10;  // _itoa's radix

using framework::CAssertmentFailed;
using framework::CException;

// `target` = string(text) as the original inlines it into an existing,
// empty string: a constructed temporary, a copy of it, assign, free both.
void AssignThroughTemporaries(String* target, const char* text, const std::uint8_t* allocator) {
    String fromText;
    String copy;
    msvc6::String_FromText(&fromText, nullptr, text, allocator);
    msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu, allocator);
    msvc6::String_AssignSubstr(target, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
}

// The inlined "erase(0, npos), then free" of a string that goes out of scope.
void EraseAndFree(String* s) {
    msvc6::detail::Erase(s, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

// The same with the out-of-line erase() (0x407b10).
void CallEraseAndFree(String* s) {
    msvc6::String_Erase(s, nullptr, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(s, nullptr, 1);
}

}  // namespace

using CtorFn = CException*(__fastcall*)(CException* self, void* edx, const String* msg, std::uint32_t mostDerived);
using DescribeFn = String*(__fastcall*)(s3re::game::framework::CAssertmentFailed* self, void* edx, String* result);
using ThrowFn = void(__fastcall*)(const char* text, const char* file, std::int32_t line);

s3re::game::framework::CProgrammingError* __fastcall Win32_CProgrammingError_Construct(s3re::game::framework::CProgrammingError* self, void* edx, const String* msg,
                                                   std::uint32_t mostDerived);
String* __fastcall Win32_CAssertmentFailed_Describe(s3re::game::framework::CAssertmentFailed* self, void* edx, String* result);
framework::CAssertmentFailed* __fastcall Win32_CAssertmentFailed_Construct(s3re::game::framework::CAssertmentFailed* self, void* edx, const char* expression,
                                                   const char* file, std::uint32_t line, std::uint32_t mostDerived);
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
s3re::game::framework::COutOfMemory* __fastcall Win32_COutOfMemory_Construct(s3re::game::framework::COutOfMemory* self, void* edx, const String* msg, std::uint32_t mostDerived);
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
void Win32_BuildPlaceMessage(String* message, const char* text, const char* file, std::int32_t line);

// The constructors under their second names, with the most-derived flag
// (S3RE_PART_FUNCTION).
extern "C" {
S3RE_CONSTRUCT_PART(framework::CProgrammingError, Win32_CProgrammingError_ConstructPart, const String* msg,
                    std::uint32_t mostDerived);
S3RE_CONSTRUCT_PART(framework::CAssertmentFailed, Win32_CAssertmentFailed_ConstructPart, const char* expression,
                    const char* file, std::uint32_t line, std::uint32_t mostDerived);
S3RE_CONSTRUCT_PART(framework::COutOfMemory, Win32_COutOfMemory_ConstructPart, const String* msg,
                    std::uint32_t mostDerived);
}

S3RE_HOOK(0x00614eb0, Win32_CProgrammingError_Construct, decltype(&Win32_CProgrammingError_Construct), Original_Win32_CProgrammingError_Construct,
          Win32_CProgrammingError_Construct);

// Purpose: Constructor of the framework's "programming error" exception
// (the base of failed assertions).
framework::CProgrammingError* __fastcall Win32_CProgrammingError_Construct(framework::CProgrammingError* self, void* edx, const String* msg, std::uint32_t mostDerived) {
    return Win32_CProgrammingError_ConstructPart(self, S3RE_PART_EDX(edx) msg, mostDerived);
}

framework::CProgrammingError::CProgrammingError(const String* text)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCProgrammingError)), CException(text) {
    S3RE_PART_FUNCTION(Win32_CProgrammingError_ConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(this, kCProgrammingError);
}

S3RE_HOOK(0x00612e80, Win32_CAssertmentFailed_Describe, decltype(&Win32_CAssertmentFailed_Describe), Original_Win32_CAssertmentFailed_Describe,
          Win32_CAssertmentFailed_Describe);

// Purpose: The text of a failed assertion for the error report:
// "Assertment failed: <expression>, file <file>, line <line>" and a newline.
String* __fastcall Win32_CAssertmentFailed_Describe(framework::CAssertmentFailed* self, void* /*edx*/, String* result) {
    return self->CAssertmentFailed::Describe(result);
}

String* framework::CAssertmentFailed::Describe(String* result) {
    const std::uint8_t allocator = 0;  // the original's are uninitialized (freed temporaries)
    String newline;
    newline.allocator = allocator;
    msvc6::String_Tidy(&newline, nullptr, 0);
    AssignThroughTemporaries(&newline, texts::kNewline.c_str(), &allocator);
    String lineText;
    msvc6::String_Default(&lineText, nullptr, &allocator);
    AssignThroughTemporaries(&lineText, texts::kCommaLine.c_str(), &allocator);
    String head;
    msvc6::String_Default(&head, nullptr, &allocator);
    AssignThroughTemporaries(&head, texts::kAssertmentFailed.c_str(), &allocator);

    String withExpression, withFileText, withFile, withLineText, withNumber, whole;
    msvc6::String_ConcatChars2(&withExpression, &head, expression);
    msvc6::String_ConcatChars(&withFileText, &withExpression, texts::kCommaFile.c_str());
    msvc6::String_ConcatChars2(&withFile, &withFileText, file);
    msvc6::String_ConcatString(&withLineText, &withFile, &lineText);
    char digits[16];
    const char* number = S3RE_CALL(kUltoa, msvc6::Crt_ultoa)(line, digits, kDecimal);
    msvc6::String_ConcatChars(&withNumber, &withLineText, number);
    msvc6::String_ConcatString(&whole, &withNumber, &newline);
    msvc6::String_FromSubstrDefault(result, nullptr, &whole, 0, 0xFFFFFFFFu);
    String* const destroyed[] = {&whole, &withNumber, &withLineText, &withFile, &withFileText,
                                 &withExpression, &head, &lineText, &newline};
    for (String* s : destroyed) {
        msvc6::String_Destroy(s, nullptr);
    }
    return result;
}

using AssertCtorFn = decltype(&Win32_CAssertmentFailed_Construct);
S3RE_HOOK(0x00612a20, Win32_CAssertmentFailed_Construct, AssertCtorFn, Original_Win32_CAssertmentFailed_Construct,
          Win32_CAssertmentFailed_Construct);

// Purpose: Constructor of the exception thrown by a failed assertion in the
// framework: keeps the expression, source file and line for the report.
framework::CAssertmentFailed* __fastcall Win32_CAssertmentFailed_Construct(framework::CAssertmentFailed* self, void* edx, const char* expression, const char* file, std::uint32_t line, std::uint32_t mostDerived) {
    return Win32_CAssertmentFailed_ConstructPart(self, S3RE_PART_EDX(edx) expression, file, line, mostDerived);
}

framework::CAssertmentFailed::CAssertmentFailed(const char* expression_, const char* file_, std::uint32_t line_)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCAssertmentFailed)), CProgrammingError(framework::TextMessage(texts::kEmpty.c_str()).get()),
      expression(expression_), file(file_), line(line_) {
    S3RE_PART_FUNCTION(Win32_CAssertmentFailed_ConstructPart, 24);
    S3RE_ORIGINAL_VTABLE(this, kCAssertmentFailed);
    framework::DropDescription(this, &Win32_CAssertmentFailed_Describe);
}

S3RE_HOOK(0x006119b0, Win32_ThrowAssertmentFailed, decltype(&Win32_ThrowAssertmentFailed), Original_Win32_ThrowAssertmentFailed,
          Win32_ThrowAssertmentFailed);

// Purpose: The framework's assert: throws CAssertmentFailed with the failed
// expression, source file and line (ends in the game's error report).
void __fastcall Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line) {
    // The block is freed if the constructor throws (the original's EH state
    // 0, funclet 0x652f90).
    void* const thrown = framework::ConstructThrownObject(kAssertmentFailedBytes, [&](void* block) {
        return S3RE_CALL(kAssertmentFailedCtor, Win32_CAssertmentFailed_Construct)(
            static_cast<s3re::game::framework::CAssertmentFailed*>(block), nullptr, expression, file, static_cast<std::uint32_t>(line), 1);
    });
    framework::ThrowPointer(thrown, throw_info::kCAssertmentFailed);
}

S3RE_HOOK(0x006124a0, Win32_COutOfMemory_Construct, decltype(&Win32_COutOfMemory_Construct), Original_Win32_COutOfMemory_Construct,
          Win32_COutOfMemory_Construct);

// Purpose: Constructor of the framework's out-of-memory exception (its
// message names where the allocation failed).
framework::COutOfMemory* __fastcall Win32_COutOfMemory_Construct(framework::COutOfMemory* self, void* edx, const String* msg, std::uint32_t mostDerived) {
    return Win32_COutOfMemory_ConstructPart(self, S3RE_PART_EDX(edx) msg, mostDerived);
}

framework::COutOfMemory::COutOfMemory(const String* text)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCOutOfMemory)), CRunTimeError(text) {
    S3RE_PART_FUNCTION(Win32_COutOfMemory_ConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(this, kCOutOfMemory);
    const std::uint8_t allocator = 0;  // the original's are uninitialized (freed temporaries)
    String fullStop;
    fullStop.allocator = allocator;
    msvc6::String_Tidy(&fullStop, nullptr, 0);
    AssignThroughTemporaries(&fullStop, texts::kFullStop.c_str(), &allocator);
    String head;
    head.allocator = allocator;
    msvc6::String_Tidy(&head, nullptr, 0);
    AssignThroughTemporaries(&head, texts::kNotEnoughMemoryAt.c_str(), &allocator);
    String withMessage, whole;
    msvc6::String_ConcatString(&withMessage, &head, &message);
    msvc6::String_ConcatString(&whole, &withMessage, &fullStop);
    CallEraseAndFree(&whole);
    CallEraseAndFree(&withMessage);
    msvc6::String_Split(&head, nullptr);
    EraseAndFree(&head);
    CallEraseAndFree(&fullStop);
}

// The message the throwers build: text + ", file " + file + ", line " +
// _itoa(line) (0x610960..0x610b23; the same code begins ThrowWin32Error,
// ThrowHResult, ThrowTimeout and ThrowMMError, win32_throwers.cpp).
// `message` is constructed here.
void Win32_BuildPlaceMessage(String* message, const char* text, const char* file, std::int32_t line) {
    const std::uint8_t allocator = 0;  // the original's is uninitialized
    message->allocator = allocator;
    msvc6::String_Tidy(message, nullptr, 0);
    if (text != nullptr) {
        AssignThroughTemporaries(message, text, &allocator);
    }
    String withFileText, withFile, withLineText, whole;
    msvc6::String_ConcatChars(&withFileText, message, texts::kCommaFile.c_str());
    msvc6::String_ConcatChars2(&withFile, &withFileText, file);
    msvc6::String_ConcatChars(&withLineText, &withFile, texts::kCommaLine.c_str());
    char digits[16];
    const char* number = S3RE_CALL(kItoa, msvc6::Crt_itoa)(line, digits, kDecimal);
    msvc6::String_ConcatChars(&whole, &withLineText, number);
    msvc6::String_AssignSubstr(message, nullptr, &whole, 0, msvc6::detail::Npos());
    CallEraseAndFree(&whole);
    CallEraseAndFree(&withLineText);
    CallEraseAndFree(&withFile);
    CallEraseAndFree(&withFileText);
}

S3RE_HOOK(0x00610960, Win32_ThrowOutOfMemory, decltype(&Win32_ThrowOutOfMemory), Original_Win32_ThrowOutOfMemory, Win32_ThrowOutOfMemory);

// Purpose: Throws the out-of-memory exception after operator new returned
// null, with the place (text, source file, line) in its message.
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line) {
    String message;  // destroyed while the exception unwinds (ThrowWithMessage)
    Win32_BuildPlaceMessage(&message, text, file, line);
    framework::ThrowWithMessage(
        &message, kOutOfMemoryBytes,
        [&](void* block) {
            return S3RE_CALL(kOutOfMemoryCtor, Win32_COutOfMemory_Construct)(static_cast<framework::COutOfMemory*>(block), nullptr, &message, 1);
        },
        throw_info::kCOutOfMemory);
}

}  // namespace s3re::game
