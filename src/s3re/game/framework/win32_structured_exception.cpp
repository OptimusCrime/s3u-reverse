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
//   0x411490). The allocator bytes of the result and the temporaries are an
//   uninitialized stack byte (ours 0; MSVC 6.0's allocator is an empty
//   class). EAX = result.
// ostrstream's complete-object destructor (0x00614c40, was Win32_sub_614c40;
//   the unwind action 0x653750 of Describe jumps to it): ~ostrstream(this +
//   8) 0x61db5c, ~ios(this + 8) 0x61cb9e; EAX = what ~ios leaves. Game code
//   (compiled into Classes.cpp, as ifstream's 0x411520 into ConsoleInit.cpp).
// Win32::CObject copy constructor (0x00610800): ret 4, +0 = CObject's vtable
//   0x65d67c, EAX = this; and CTrace's (0x006103b0, the empty virtual base
//   of the exception classes, 1 byte): ret 4, EAX = this. Both only in the
//   catchable-type records of CStructuredException's throw info.

#include "game/framework/old_stream.h"
#include "game/framework/exception_strings.h"
#include "game/framework/structured_exception.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/string.h"
#include "system/exceptions.h"
#include "game/call.h"
#include "msvc6/host_crt_iostream.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
}  // namespace s3re::msvc6

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6::old_ios {
void __cdecl Host_MtLock(void* lock);                                              // ../msvc6/host_crt_streambuf.cpp
Ostrstream* __fastcall Host_Ostrstream_Ctor(Ostrstream* self, void*, char* text, std::int32_t size, std::int32_t mode,
                                         std::int32_t mostDerived);  // ../msvc6/host_crt_iostream.cpp
Ostream* __fastcall Host_Ostream_PutUnsigned(Ostream* self, void*,
                                             std::uint32_t value);                     // ../msvc6/host_crt_iostream.cpp
Ostream* __fastcall Host_Ostream_PutPointer(Ostream* self, void*, const void* value);  // ../msvc6/host_crt_iostream.cpp
Ostream* __fastcall Host_Ostream_PutUnsignedLong(Ostream* self, void*,
                                                 std::uint32_t value);  // ../msvc6/host_crt_iostream.cpp
char* __fastcall Host_Strstreambuf_Str(Strstreambuf* self, void*);      // ../msvc6/host_crt_streambuf.cpp
void __fastcall Host_Ostrstream_Dtor(IosPlaceOf<Ostrstream>* self, void*);  // ../msvc6/host_crt_iostream.cpp
void __fastcall Host_Ios_Dtor(Ios* self, void*);                        // ../msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::thirdparty {
int __cdecl Win32_RecordExceptionInfo(const ExceptionPointers* data,
                                      const char* message);  // ../thirdparty/exception_report.cpp
}  // namespace s3re::thirdparty

namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
framework::CStructuredException* __fastcall Win32_CStructuredException_Construct(
    s3re::game::framework::CStructuredException* self, void* /*edx*/, std::uint32_t code, const ExceptionPointers* pointers,
    std::uint32_t mostDerived);  // framework/win32_structured_exception.cpp
msvc6::String* __fastcall Win32_CStructuredException_Describe(
    s3re::game::framework::CStructuredException* self, void* /*edx*/, msvc6::String* result);  // framework/win32_structured_exception.cpp

namespace {

using framework::CStructuredException;
using msvc6::String;

constexpr std::uintptr_t kCStructuredExceptionConstruct = 0x00614610;
constexpr std::uintptr_t kCStructuredExceptionDescribe = 0x00614870;
constexpr std::uintptr_t kRecordExceptionInfo = 0x0061b990;    // Win32::RecordExceptionInfo (cdecl)

// The old iostream library (MSVCIRT, statically linked; platform).
constexpr std::uintptr_t kOstrstreamConstruct = 0x0061daae;  // ostrstream(char*, int, int mode) (+ vbase flag)
constexpr std::uintptr_t kOstreamPutUnsigned = 0x0061dc8f;   // ostream::operator<<(unsigned long), probably
constexpr std::uintptr_t kOstreamPutPointer = 0x0061dc13;    // ostream::operator<<(const void*), probably
constexpr std::uintptr_t kOstreamPutLong = 0x0061db6f;       // ostream::operator<<(long), probably
constexpr std::uintptr_t kStrstreambufStr = 0x0061d7dd;      // strstreambuf::str()
constexpr std::uintptr_t kOstrstreamDestroy = 0x0061db5c;    // ostrstream::~ostrstream
constexpr std::uintptr_t kIosDestroy = 0x0061cb9e;           // ios::~ios
constexpr std::uintptr_t kMtLock = 0x0061d1b5;               // _mtlock (cdecl)
constexpr std::uintptr_t kIosLock = 0x00411490;              // ios::lock, an out-of-line cdecl copy
constexpr std::uintptr_t kIosUnlock = 0x004114b0;            // ios::unlock, the same

constexpr std::uint32_t kBufferSize = 0x4000;  // Describe's stack buffer
constexpr std::uint32_t kModeOut = 2;          // ios::out
constexpr std::uint32_t kIosHex = 0x40;        // ios::hex
constexpr std::uint32_t kWhole = 0xFFFFFFFFu;  // the length -1 the original pushes (not the npos member)

using msvc6::old_ios::Ios;
using msvc6::old_ios::IosOfWhole;
using msvc6::old_ios::IosPlace;
using msvc6::old_ios::Ostream;
using msvc6::old_ios::Ostrstream;

// The inlined "<< hex": setf(ios::hex, ios::basefield) under the stream's
// lock; `outOfLineLock`: ios::lock called (the "Write to " branch) instead
// of inlined.
void SetHex(Ios* ios, bool outOfLineLock) {
    const std::int32_t basefield = g_iosBasefield;
    if (outOfLineLock) {
        S3RE_CALL(kIosLock, msvc6::Ios_Lock)(ios);
    } else if (ios->lockFlag < 0) {
        S3RE_CALL(kMtLock, msvc6::old_ios::Host_MtLock)(ios->lock);
    }
    ios->flags = (ios->flags & ~static_cast<std::uint32_t>(basefield)) |
                 (static_cast<std::uint32_t>(basefield) & kIosHex);
    S3RE_CALL(kIosUnlock, msvc6::Ios_Unlock)(ios);
}

using msvc6::old_ios::PutText;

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

// Describe's stack: the ostrstream (0x68 bytes up to the buffer in the
// original's frame; its ios virtual base at +8) and its buffer.
struct DescribeFrame {
    msvc6::ObjectBytes<Ostrstream> stream;
    std::uint8_t unk58[0x68 - 0x58];
    char buffer[kBufferSize];
};

}  // namespace

void __cdecl Win32_TranslateStructuredException(std::uint32_t code, ExceptionPointers* pointers);
framework::CStructuredException* __fastcall Win32_CStructuredException_Construct(s3re::game::framework::CStructuredException* self, void* edx, std::uint32_t code,
                                                      const ExceptionPointers* pointers, std::uint32_t mostDerived);
framework::CStructuredException* __fastcall Win32_CStructuredException_CopyConstruct(s3re::game::framework::CStructuredException* self, void* edx, const s3re::game::framework::CStructuredException* other,
                                                          std::uint32_t mostDerived);
String* __fastcall Win32_CStructuredException_Describe(s3re::game::framework::CStructuredException* self, void* edx, String* result);
void __fastcall OstrstreamCompleteDestructor(msvc6::old_ios::Ostrstream* self, void* edx);
void* __fastcall Win32_CObject_CopyConstruct(s3re::game::framework::CObject* self, void* edx, const void* other);
framework::CTrace* __fastcall CTrace_CopyConstruct(framework::CTrace* self, void* edx, const framework::CTrace* other);

using TranslatorFn = decltype(&Win32_TranslateStructuredException);
using StructuredCtorFn = decltype(&Win32_CStructuredException_Construct);
using StructuredCopyFn = decltype(&Win32_CStructuredException_CopyConstruct);
using StructuredDescribeFn = decltype(&Win32_CStructuredException_Describe);
using OstrstreamDtorFn = decltype(&OstrstreamCompleteDestructor);
// ~ios with the EAX it leaves (the unwinding code gets it).

// The constructors under their second names, with the most-derived flag
// (S3RE_PART_FUNCTION).
extern "C" {
S3RE_CONSTRUCT_PART(framework::CStructuredException, Win32_CStructuredException_ConstructPart, std::uint32_t code,
                    const ExceptionPointers* pointers, std::uint32_t mostDerived);
S3RE_CONSTRUCT_PART(framework::CStructuredException, Win32_CStructuredException_CopyConstructPart,
                    const framework::CStructuredException* other, std::uint32_t mostDerived);
}

S3RE_HOOK(0x00610380, Win32_TranslateStructuredException, TranslatorFn, Original_Win32_TranslateStructuredException,
          Win32_TranslateStructuredException);
S3RE_HOOK(0x00614610, Win32_CStructuredException_Construct, decltype(&Win32_CStructuredException_Construct),
          Original_Win32_CStructuredException_Construct, Win32_CStructuredException_Construct);
S3RE_HOOK(0x006103c0, Win32_CStructuredException_CopyConstruct, decltype(&Win32_CStructuredException_CopyConstruct),
          Original_Win32_CStructuredException_CopyConstruct, Win32_CStructuredException_CopyConstruct);
S3RE_HOOK(0x00614870, Win32_CStructuredException_Describe, StructuredDescribeFn,
          Original_Win32_CStructuredException_Describe, Win32_CStructuredException_Describe);
S3RE_HOOK(0x00614c40, OstrstreamCompleteDestructor, OstrstreamDtorFn, Original_OstrstreamCompleteDestructor,
          OstrstreamCompleteDestructor);
S3RE_HOOK(0x00610800, Win32_CObject_CopyConstruct, decltype(&Win32_CObject_CopyConstruct), Original_Win32_CObject_CopyConstruct,
          Win32_CObject_CopyConstruct);
S3RE_HOOK(0x006103b0, CTrace_CopyConstruct, decltype(&CTrace_CopyConstruct), Original_CTrace_CopyConstruct, CTrace_CopyConstruct);

// Purpose: the framework threads' translator of Windows structured
// exceptions: throws them as a C++ CStructuredException (with the record and
// the context), which the thread's catch blocks report.
void __cdecl Win32_TranslateStructuredException(std::uint32_t code, ExceptionPointers* pointers) {
    msvc6::ObjectBytes<framework::CStructuredException> object;
    S3RE_CALL(kCStructuredExceptionConstruct, Win32_CStructuredException_Construct)(object.get(), nullptr, code, pointers, 1);
    using ThrowFn = void(__stdcall*)(void* object, std::uintptr_t throwInfo);
    msvc6::ThrowObject(object.get(), throw_info::kCStructuredException);
}

// Purpose: builds the exception object for a structured exception: message
// "could not be specified", the code, copies of the record and the context;
// also writes the crash report (errorlog.txt).
framework::CStructuredException* __fastcall Win32_CStructuredException_Construct(framework::CStructuredException* self, void* edx, std::uint32_t code, const ExceptionPointers* pointers, std::uint32_t mostDerived) {
    return Win32_CStructuredException_ConstructPart(self, S3RE_PART_EDX(edx) code, pointers, mostDerived);
}

framework::CStructuredException::CStructuredException(std::uint32_t code_, const ExceptionPointers* pointers)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCStructuredException)), CRunTimeError(framework::TextMessage(texts::kCouldNotBeSpecified.c_str()).get()),
      code(code_), record(*pointers->record), context(*pointers->state) {
    S3RE_PART_FUNCTION(Win32_CStructuredException_ConstructPart, 20);
    S3RE_ORIGINAL_VTABLE(this, kCStructuredException);
    S3RE_CALL(kRecordExceptionInfo, thirdparty::Win32_RecordExceptionInfo)(pointers, texts::kStructuredExceptionTitle.c_str());
    framework::DropDescription(this, S3RE_CALL(kCStructuredExceptionDescribe, Win32_CStructuredException_Describe));
}

// Purpose: copies a structured exception (the compiler's copy for a catch
// by value: the message, the code, the record and the context).
framework::CStructuredException* __fastcall Win32_CStructuredException_CopyConstruct(framework::CStructuredException* self, void* edx, const framework::CStructuredException* other, std::uint32_t mostDerived) {
    Win32_CStructuredException_CopyConstructPart(self, S3RE_PART_EDX(edx) other, mostDerived);
    self->message.allocator = msvc6::AllocatorByteFrom(other);  // (the original reads the argument's slot)
    return self;
}

framework::CStructuredException::CStructuredException(const CStructuredException& other)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCStructuredException)), CRunTimeError(other), code(other.code), record(other.record), context(other.context) {
    S3RE_PART_FUNCTION(Win32_CStructuredException_CopyConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(this, kCStructuredException);
}

namespace {

// Describe's body; `wrongStreambufByte` >= 0 flips that byte of the stream's
// strstreambuf after construction (only the emulator self-test's wrong
// variants, which show that the bytes next to the spec's ignored
// strstreambuf pointers are compared).
String* DescribeStructured(const CStructuredException* self, String* result, [[maybe_unused]] int wrongStreambufByte) {
    const CStructuredException* const exception = self;
    DescribeFrame frame;
    Ostrstream* const out = frame.stream.get();
    S3RE_CALL(kOstrstreamConstruct, msvc6::old_ios::Host_Ostrstream_Ctor)(out, nullptr, frame.buffer, kBufferSize, kModeOut, 1);

    msvc6::old_ios::Ostream* s = PutText(out, texts::kStructuredExceptionHead.c_str());
    SetHex(s, false);
    s = S3RE_CALL(kOstreamPutUnsigned, msvc6::old_ios::Host_Ostream_PutUnsigned)(
        s, nullptr, static_cast<std::uint32_t>(exception->code));
    s = PutText(s, texts::kOccurredAt.c_str());
    SetHex(s, false);
    msvc6::old_ios::Ostream* const atAddress = S3RE_CALL(kOstreamPutPointer, msvc6::old_ios::Host_Ostream_PutPointer)(
        s, nullptr, exception->record.address);
    PutText(atAddress, texts::kPeriodSpace.c_str());

    if (exception->code == fault::kAccessViolation) {
        const bool write = exception->record.details[0] != 0;
        s = PutText(out, write ? texts::kWriteTo.c_str() : texts::kReadFrom.c_str());
        SetHex(s, write);
        msvc6::old_ios::Ostream* const failed = S3RE_CALL(kOstreamPutLong, msvc6::old_ios::Host_Ostream_PutUnsignedLong)(
            s, nullptr,
            static_cast<std::uint32_t>(exception->record.details[1]));  // x64-ok: a number, no address
        PutText(failed, texts::kFailedPeriod.c_str());
    } else if (const char* const text = CodeText(exception->code); text != nullptr) {
        PutText(out, text);
    }

    // 0x614ace: the stream's text (pcount() characters of str()).
    auto* const streamBuf = static_cast<msvc6::old_ios::Strstreambuf*>(out->bp);
    const std::uint32_t count =
        streamBuf->pptr >= streamBuf->pbase ? static_cast<std::uint32_t>(streamBuf->pptr - streamBuf->pbase) : 0;
    const char* const text = S3RE_CALL(kStrstreambufStr, msvc6::old_ios::Host_Strstreambuf_Str)(streamBuf, nullptr);
    const std::uint8_t allocator = 0;  // the original's: an uninitialized stack byte
    String whole;
    framework::MakeEmpty(&whole, allocator);
    if (text != nullptr) {
        String fromText;
        framework::MakeEmpty(&fromText, allocator);
        msvc6::String_AssignChars(&fromText, nullptr, text, msvc6::detail::Length(text));
        String counted;
        msvc6::String_FromSubstr(&counted, nullptr, &fromText, 0, count, &allocator);
        msvc6::String_AssignSubstr(&whole, nullptr, &counted, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&counted, nullptr, 1);
        msvc6::String_Tidy(&fromText, nullptr, 1);
    }
    framework::MakeEmpty(result, allocator);
    msvc6::String_AssignSubstr(result, nullptr, &whole, 0, kWhole);
    framework::CallEraseAndFree(&whole);
    msvc6::old_ios::DestroyWholeStream(out, S3RE_CALL(kOstrstreamDestroy, msvc6::old_ios::Host_Ostrstream_Dtor),
                                       S3RE_CALL(kIosDestroy, msvc6::old_ios::Host_Ios_Dtor));
    return result;
}

}  // namespace

// Purpose: the error report's text for a structured exception: its code and
// address, for an access violation the address read or written, else the
// kind of arithmetic error.
String* __fastcall Win32_CStructuredException_Describe(s3re::game::framework::CStructuredException* self, void* /*edx*/, String* result) {
    return self->CStructuredException::Describe(result);
}

String* framework::CStructuredException::Describe(String* result) {
    return DescribeStructured(this, result, -1);
}

// Emulator self-test pairings (tools/emutest/specs/self_test.py): Describe
// with a strstreambuf byte just below (+0x0f) or above (+0x30) the pointers
// the spec ignores changed.
String* __fastcall WrongStructuredDescribeStreambufLow(CStructuredException* self, void* /*edx*/, String* result) {
    return DescribeStructured(self, result, 0x0f);
}
String* __fastcall WrongStructuredDescribeStreambufHigh(CStructuredException* self, void* /*edx*/, String* result) {
    return DescribeStructured(self, result, 0x30);
}

// Purpose: destroys Describe's string stream when an exception unwinds it
// (the stream, then its ios virtual base).
void __fastcall OstrstreamCompleteDestructor(msvc6::old_ios::Ostrstream* self, void* /*edx*/) {
    msvc6::old_ios::DestroyWholeStream(self, S3RE_CALL(kOstrstreamDestroy, msvc6::old_ios::Host_Ostrstream_Dtor),
                                       S3RE_CALL(kIosDestroy, msvc6::old_ios::Host_Ios_Dtor));
}

// Purpose: copies the root class part of an exception (its vtable; used
// when a CStructuredException is caught as a CObject by value).
void* __fastcall Win32_CObject_CopyConstruct(s3re::game::framework::CObject* self, void* /*edx*/, const void* other) {
    return ::new (self) framework::CObject(*static_cast<const framework::CObject*>(other));
}

// Purpose: copies the empty CTrace virtual base of the exception classes
// (nothing to copy).
framework::CTrace* __fastcall CTrace_CopyConstruct(framework::CTrace* self, void* /*edx*/, const framework::CTrace* /*other*/) {
    return self;
}

}  // namespace s3re::game
