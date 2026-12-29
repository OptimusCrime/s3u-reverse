// Win32::CStructuredException (Win32\Classes.cpp; RTTI names) and the
// framework's SE translator (framework-r12): a Windows structured exception
// (access violation, division by zero, ...) in a framework thread becomes a
// C++ exception that the threads' catch blocks (CThread::Execute 0x60e2d0)
// turn into the error report.
//
// Layout: structured_exception.h (0x338 bytes: CRunTimeError, +0x18 code,
// +0x1c ExceptionRecord, +0x6c CONTEXT).
//
// Win32::TranslateStructuredException (0x00610380): the _set_se_translator
//   callback, cdecl (code, ExceptionPointers*), installed per thread by
//   CThread::OnStart 0x610370: constructs CStructuredException(code,
//   pointers, 1) on its stack and throws it by value (throw info 0x68e880).
//   Never returns.
// Win32::CStructuredException::CStructuredException (0x00614610): (code,
//   pointers, mostDerived) ret 0xc: if mostDerived, +4 = vbtable 0x65d74c; a
//   message "could not be specified" (0x7a4868; built with _Tidy + assign
//   through two temporaries, allocator bytes the low byte of mostDerived)
//   for CRunTimeError(message, 0) (0x614c60), the message split, erased and
//   freed; +0x18 = code, the record (0x50 bytes) and the context (0x2cc
//   bytes) copied from *pointers; +0 = 0x65d738; Bruce Dawson's crash report
//   RecordExceptionInfo(pointers, "Structured Exception") (0x61b990, cdecl:
//   errorlog.txt); then Describe (0x614870, called directly) into a
//   temporary that is split, erased and freed (the leftover of a removed log
//   call; its allocator byte is Describe's). EAX = this.
// Win32::CStructuredException copy constructor (0x006103c0): (const
//   CStructuredException& other, mostDerived) ret 8: if mostDerived, +4 =
//   0x65d74c; +0 = CObject's vtable; the message made empty with the low
//   byte of `other`'s address as allocator byte (not mostDerived's, as in
//   the CException copies) and assigned other's (assign(x, 0, npos)
//   inlined); +0 = CRunTimeError's vtable; code, record and context copied;
//   +0 = 0x65d738. EAX = this. No direct callers: the throw info's copy
//   constructor (catch by value).
// Win32::CStructuredException::Describe (0x00614870): (string* result) ret 4:
//   an ostrstream on a 0x4000-byte stack buffer (MSVCIRT, platform library:
//   its members are called at their addresses) gets "Structured Exception "
//   << hex << code << " occurred at " << hex << address << ". ", then for an
//   access violation "Read from " / "Write to " (ExceptionInformation[0]) <<
//   hex << ExceptionInformation[1] << " failed.", or one of the texts of
//   the integer and float exceptions (other codes: nothing). The stream's
//   text (str(), pcount() characters) becomes a string through two
//   temporaries, *result is assigned it (length -1), the temporary is erased
//   (0x407b10) and freed; then ~ostrstream (0x61db5c) and ~ios (0x61cb9e) of
//   the stream. The "hex" manipulators are inlined (ios::lock inlined, ios::
//   unlock 0x4114b0 out of line; once, for "Write to ", both out of line:
//   0x411490). EAX = result.
// ostrstream's complete-object destructor (0x00614c40, was Win32_sub_614c40;
//   the unwind action 0x653750 of Describe jumps to it): ~ostrstream(this +
//   8) 0x61db5c, ~ios(this + 8) 0x61cb9e; EAX = what ~ios leaves. Game code
//   (compiled into Classes.cpp, as ifstream's 0x411520 into ConsoleInit.cpp).
// Win32::CObject copy constructor (0x00610800): ret 4, +0 = CObject's vtable
//   0x65d67c, EAX = this; and CTrace's (0x006103b0, the empty virtual base
//   of the exception classes, 1 byte): ret 4, EAX = this. Both only in the
//   catchable-type records of CStructuredException's throw info.

#include "game/framework/exception_strings.h"
#include "game/framework/structured_exception.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "registration.h"
#include "msvc6/string.h"
#include "system/exceptions.h"
#include "game/call.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <cstring>
#include <type_traits>
#include <vector>

// Our replacements called here.
// Our replacements called here.
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

// Our replacements called here.
namespace s3re::thirdparty {
int Win32_RecordExceptionInfo(const ExceptionPointers* data,
                              const char* message);  // ../thirdparty/exception_report.cpp
}  // namespace s3re::thirdparty

namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here.
msvc6::String* Win32_CStructuredException_Describe(
    s3re::game::framework::CStructuredException* self, msvc6::String* result);  // framework/win32_structured_exception.cpp

namespace {

using framework::CStructuredException;
using msvc6::String;

// The texts of the other exception codes (0x614a49..0x614ac5).
const char* CodeText(std::uint32_t code) {
    switch (code) {
    case fault::kIntegerDivisionByZero: return texts::kIntegerDivisionByZero.c_str();
    case fault::kStackOverflow: return texts::kStackOverflow.c_str();
    case fault::kFloatDivisionByZero: return texts::kFloatDivisionByZero.c_str();
    case fault::kFloatDenormalOperand: return texts::kFloatDenormalOperand.c_str();
    case fault::kFloatInvalidOperation: return texts::kFloatInvalidOperation.c_str();
    case fault::kFloatOverflow: return texts::kFloatOverflow.c_str();
    case fault::kFloatStackCheck: return texts::kFloatStackCheck.c_str();
    case fault::kFloatUnderflow: return texts::kFloatUnderflow.c_str();
    case fault::kFloatInexactResult: return texts::kFloatInexactResult.c_str();
    default: return nullptr;
    }
}

}  // namespace

void Win32_TranslateStructuredException(std::uint32_t code, ExceptionPointers* pointers);
String* Win32_CStructuredException_Describe(s3re::game::framework::CStructuredException* self, String* result);

// The constructors under their second names, with the most-derived flag
S3RE_FUNCTION(0x00610380, Win32_TranslateStructuredException);
S3RE_METHOD(0x00614610, framework::CStructuredException::CStructuredException);
S3RE_METHOD(0x006103c0, framework::CStructuredException::CStructuredException);
S3RE_FUNCTION(0x00614870, Win32_CStructuredException_Describe);
S3RE_METHOD(0x00610800, framework::CObject::CObject);

// Purpose: the framework threads' translator of Windows structured
// exceptions: throws them as a C++ CStructuredException (with the record and
// the context), which the thread's catch blocks report.
void Win32_TranslateStructuredException(std::uint32_t code, ExceptionPointers* pointers) {
    msvc6::ObjectBytes<framework::CStructuredException> object;
    ::new (object.get()) framework::CStructuredException(code, pointers);
    msvc6::ThrowObject(object.get(), throw_info::kCStructuredException);
}

// Purpose: builds the exception object for a structured exception: message
// "could not be specified", the code, copies of the record and the context;
// also writes the crash report (errorlog.txt).
// Purpose: copies a structured exception (the compiler's copy for a catch
// by value: the message, the code, the record and the context).
framework::CStructuredException::CStructuredException(std::uint32_t code_, const ExceptionPointers* pointers)
    : CRunTimeError(framework::TextMessage(texts::kCouldNotBeSpecified.c_str()).get()),
      code(code_), record(*pointers->record), context(*pointers->state) {
    thirdparty::Win32_RecordExceptionInfo(pointers, texts::kStructuredExceptionTitle.c_str());
    framework::DropDescription(this, &Win32_CStructuredException_Describe);
}

framework::CStructuredException::CStructuredException(const CStructuredException& other)
    : CRunTimeError(other), code(other.code), record(other.record), context(other.context) {
}

// Purpose: the error report's text for a structured exception: its code and
// address, for an access violation the address read or written, else the
// kind of arithmetic error.
String* Win32_CStructuredException_Describe(s3re::game::framework::CStructuredException* self, String* result) {
    return self->CStructuredException::Describe(result);
}

String* framework::CStructuredException::Describe(String* result) {
    char number[24];
    std::string text = texts::kStructuredExceptionHead.c_str();
    std::snprintf(number, sizeof(number), "%x", code);
    text.append(number).append(texts::kOccurredAt.c_str());
    std::snprintf(number, sizeof(number), "0x%08llX",
                  static_cast<unsigned long long>(reinterpret_cast<std::uintptr_t>(record.address)));
    text.append(number).append(texts::kPeriodSpace.c_str());
    if (code == fault::kAccessViolation) {
        text += record.details[0] != 0 ? texts::kWriteTo.c_str() : texts::kReadFrom.c_str();
        std::snprintf(number, sizeof(number), "%llx", static_cast<unsigned long long>(record.details[1]));
        text.append(number).append(texts::kFailedPeriod.c_str());
    } else if (const char* const kind = CodeText(code); kind != nullptr) {
        text += kind;
    }
    result->FromText(text.c_str());
    return result;
}

}  // namespace s3re::game
