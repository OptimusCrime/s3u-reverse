// Win32::CStructuredException (Win32\Classes.cpp; RTTI names) and the
// framework's SE translator (framework-r12): a Windows structured exception
// (access violation, division by zero, ...) in a framework thread becomes a
// C++ exception that the threads' catch blocks (CThread::Execute 0x60e2d0)
// turn into the error report.
//
// Layout: structured_exception.h (0x338 bytes: CRunTimeError, +0x18 code,
// +0x1c EXCEPTION_RECORD, +0x6c CONTEXT).
//
// Win32::TranslateStructuredException (0x00610380): the _set_se_translator
//   callback, cdecl (code, EXCEPTION_POINTERS*), installed per thread by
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

#include "game/framework/exception_strings.h"
#include "game/framework/structured_exception.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"
#include "msvc6/host_crt_iostream.h"
#include "msvc6/throw.h"

#include <windows.h>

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
Ostream* __fastcall Host_Ostream_PutText(Ostream* self, void*, const char* text);  // ../msvc6/host_crt_iostream.cpp
Ostream* __fastcall Host_Ostrstream_Ctor(Ostream* self, void*, char* text, std::int32_t size, std::int32_t mode,
                                         std::int32_t mostDerived);  // ../msvc6/host_crt_iostream.cpp
Ostream* __fastcall Host_Ostream_PutUnsigned(Ostream* self, void*,
                                             std::uint32_t value);                     // ../msvc6/host_crt_iostream.cpp
Ostream* __fastcall Host_Ostream_PutPointer(Ostream* self, void*, const void* value);  // ../msvc6/host_crt_iostream.cpp
Ostream* __fastcall Host_Ostream_PutUnsignedLong(Ostream* self, void*,
                                                 std::uint32_t value);  // ../msvc6/host_crt_iostream.cpp
char* __fastcall Host_Strstreambuf_Str(Strstreambuf* self, void*);      // ../msvc6/host_crt_streambuf.cpp
void __fastcall Host_Ostrstream_Dtor(void* self, void*);                // ../msvc6/host_crt_iostream.cpp
void __fastcall Host_Ios_Dtor(Ios* self, void*);                        // ../msvc6/host_crt_iostream.cpp
}  // namespace s3re::msvc6::old_ios

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::thirdparty {
int __cdecl Win32_RecordExceptionInfo(const EXCEPTION_POINTERS* data,
                                      const char* message);  // ../thirdparty/exception_report.cpp
}  // namespace s3re::thirdparty

namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
framework::CStructuredException* __fastcall Win32_CStructuredException_Construct(
    s3re::game::framework::CStructuredException* self, void* /*edx*/, std::uint32_t code, const EXCEPTION_POINTERS* pointers,
    std::uint32_t mostDerived);  // framework/win32_structured_exception.cpp
framework::CException* __fastcall Win32_CRunTimeError_Construct(s3re::game::framework::CException* self, void* /*edx*/, const msvc6::String* msg,
                                               std::uint32_t mostDerived);  // framework/win32_exceptions.cpp
msvc6::String* __fastcall Win32_CStructuredException_Describe(
    s3re::game::framework::CStructuredException* self, void* /*edx*/, msvc6::String* result);  // framework/win32_structured_exception.cpp

namespace {

using framework::CStructuredException;
using msvc6::String;

constexpr std::uintptr_t kCStructuredExceptionConstruct = 0x00614610;
constexpr std::uintptr_t kCStructuredExceptionDescribe = 0x00614870;
constexpr std::uintptr_t kRunTimeErrorConstruct = 0x00614c60;  // Win32::CRunTimeError::CRunTimeError
constexpr std::uintptr_t kRecordExceptionInfo = 0x0061b990;    // Win32::RecordExceptionInfo (cdecl)

// The old iostream library (MSVCIRT, statically linked; platform).
constexpr std::uintptr_t kOstrstreamConstruct = 0x0061daae;  // ostrstream(char*, int, int mode) (+ vbase flag)
constexpr std::uintptr_t kOstreamPutText = 0x0061c6b2;       // ostream::operator<<(const char*)
constexpr std::uintptr_t kOstreamPutUnsigned = 0x0061dc8f;   // ostream::operator<<(unsigned long), probably
constexpr std::uintptr_t kOstreamPutPointer = 0x0061dc13;    // ostream::operator<<(const void*), probably
constexpr std::uintptr_t kOstreamPutLong = 0x0061db6f;       // ostream::operator<<(long), probably
constexpr std::uintptr_t kStrstreambufStr = 0x0061d7dd;      // strstreambuf::str()
constexpr std::uintptr_t kOstrstreamDestroy = 0x0061db5c;    // ostrstream::~ostrstream
constexpr std::uintptr_t kIosDestroy = 0x0061cb9e;           // ios::~ios
constexpr std::uintptr_t kMtLock = 0x0061d1b5;               // _mtlock (cdecl)
S3RE_CODE_CONSTANT std::uintptr_t kIosLock = S3RE_CODE(0x00411490, Ios_Lock);              // ios::lock, an out-of-line cdecl copy
S3RE_CODE_CONSTANT std::uintptr_t kIosUnlock = S3RE_CODE(0x004114b0, Ios_Unlock);            // ios::unlock, the same

constexpr std::uint32_t kBufferSize = 0x4000;  // Describe's stack buffer
constexpr std::uint32_t kModeOut = 2;          // ios::out
constexpr std::uint32_t kIosHex = 0x40;        // ios::hex
constexpr std::uint32_t kWhole = 0xFFFFFFFFu;  // the length -1 the original pushes (not the npos member)

// ios (MSVCIRT): the fields the inlined manipulators touch.
#pragma pack(push, 1)
struct Ios {
    std::uint32_t vtable;    // +0x00
    void* streambuf;         // +0x04 bp
    std::uint8_t unk08[0x1c];
    std::uint32_t flags;     // +0x24 x_flags
    std::uint8_t unk28[0x0c];
    std::int32_t lockFlag;   // +0x34 LockFlg (< 0: lock)
    std::uint8_t lock[0x18];  // +0x38 x_lock (a CRITICAL_SECTION)
};
// strstreambuf (streambuf): the put area.
struct Streambuf {
    std::uint8_t unk00[0x18];
    std::uint32_t pbase;  // +0x18
    std::uint32_t pptr;   // +0x1c
};
#pragma pack(pop)
static_assert(offsetof(Ios, flags) == 0x24);
static_assert(offsetof(Ios, lockFlag) == 0x34);
static_assert(offsetof(Ios, lock) == 0x38);
static_assert(offsetof(Streambuf, pptr) == 0x1c);

// An argument as the 32-bit word pushed for it (pointers and integers).
template <typename T>
std::uint32_t ArgWord(T value) {
    if constexpr (std::is_pointer_v<T>) {
        return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(value));
    } else {
        return static_cast<std::uint32_t>(value);
    }
}

template <typename T>
using WordOf = std::uint32_t;

template <typename Target, typename... Args>
std::uint32_t CallThis(Target address, const void* self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(const void*, void*, WordOf<Args>...);
    return reinterpret_cast<Fn>(address)(self, nullptr, ArgWord(args)...);
}

template <typename Target, typename... Args>
std::uint32_t CallCdecl(Target address, Args... args) {
    using Fn = std::uint32_t(__cdecl*)(WordOf<Args>...);
    return reinterpret_cast<Fn>(address)(ArgWord(args)...);
}

std::uint32_t Word(const void* pointer) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(pointer));
}

void* AsPointer(std::uint32_t value) { return reinterpret_cast<void*>(static_cast<std::uintptr_t>(value)); }

CStructuredException* AsStructured(void* self) { return static_cast<CStructuredException*>(self); }

// The ios virtual base of a stream (its vbtable's second entry); null for a
// null stream (the compiler's check; the original then reads through null).
Ios* IosOf(void* stream) {
    if (stream == nullptr) {
        return nullptr;
    }
    const auto* vbtable = *static_cast<const std::int32_t* const*>(stream);
    return reinterpret_cast<Ios*>(static_cast<std::uint8_t*>(stream) + vbtable[1]);
}

// The inlined "<< hex": setf(ios::hex, ios::basefield) under the stream's
// lock; `outOfLineLock`: ios::lock called (the "Write to " branch) instead
// of inlined.
void SetHex(Ios* ios, bool outOfLineLock) {
    const std::int32_t basefield = g_iosBasefield;
    if (outOfLineLock) {
        CallCdecl(kIosLock, ios);
    } else if (ios->lockFlag < 0) {
        S3RE_CALL(kMtLock, msvc6::old_ios::Host_MtLock)(ios->lock);
    }
    ios->flags = (ios->flags & ~static_cast<std::uint32_t>(basefield)) |
                 (static_cast<std::uint32_t>(basefield) & kIosHex);
    CallCdecl(kIosUnlock, ios);
}

msvc6::old_ios::Ostream* Put(void* stream, const char* text) {
    return S3RE_CALL(kOstreamPutText, msvc6::old_ios::Host_Ostream_PutText)(static_cast<s3re::msvc6::old_ios::Ostream*>(stream), nullptr, text);
}

// The texts of the other exception codes (0x614a49..0x614ac5).
const char* CodeText(std::uint32_t code) {
    switch (code) {
    case EXCEPTION_INT_DIVIDE_BY_ZERO: return texts::kIntegerDivisionByZero.c_str();
    case EXCEPTION_STACK_OVERFLOW: return texts::kStackOverflow.c_str();
    case EXCEPTION_FLT_DIVIDE_BY_ZERO: return texts::kFloatDivisionByZero.c_str();
    case EXCEPTION_FLT_DENORMAL_OPERAND: return texts::kFloatDenormalOperand.c_str();
    case EXCEPTION_FLT_INVALID_OPERATION: return texts::kFloatInvalidOperation.c_str();
    case EXCEPTION_FLT_OVERFLOW: return texts::kFloatOverflow.c_str();
    case EXCEPTION_FLT_STACK_CHECK: return texts::kFloatStackCheck.c_str();
    case EXCEPTION_FLT_UNDERFLOW: return texts::kFloatUnderflow.c_str();
    case EXCEPTION_FLT_INEXACT_RESULT: return texts::kFloatInexactResult.c_str();
    default: return nullptr;
    }
}

// Describe's stack: the ostrstream (0x68 bytes up to the buffer in the
// original's frame; its ios virtual base at +8) and its buffer.
struct DescribeFrame {
    alignas(4) std::uint8_t stream[0x68];
    char buffer[kBufferSize];
};

}  // namespace

void __cdecl Win32_TranslateStructuredException(std::uint32_t code, EXCEPTION_POINTERS* pointers);
framework::CStructuredException* __fastcall Win32_CStructuredException_Construct(s3re::game::framework::CStructuredException* self, void* edx, std::uint32_t code,
                                                      const EXCEPTION_POINTERS* pointers, std::uint32_t mostDerived);
framework::CStructuredException* __fastcall Win32_CStructuredException_CopyConstruct(s3re::game::framework::CStructuredException* self, void* edx, const s3re::game::framework::CStructuredException* other,
                                                          std::uint32_t mostDerived);
String* __fastcall Win32_CStructuredException_Describe(s3re::game::framework::CStructuredException* self, void* edx, String* result);
std::uint32_t __fastcall OstrstreamCompleteDestructor(std::uintptr_t self, void* edx);
void* __fastcall Win32_CObject_CopyConstruct(s3re::game::framework::CObject* self, void* edx, const void* other);
void* __fastcall CTrace_CopyConstruct(void* self, void* edx, const void* other);

using TranslatorFn = decltype(&Win32_TranslateStructuredException);
using StructuredCtorFn = decltype(&Win32_CStructuredException_Construct);
using StructuredCopyFn = decltype(&Win32_CStructuredException_CopyConstruct);
using StructuredDescribeFn = decltype(&Win32_CStructuredException_Describe);
using OstrstreamDtorFn = decltype(&OstrstreamCompleteDestructor);
using TrivialCopyFn = decltype(&CTrace_CopyConstruct);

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
S3RE_HOOK(0x006103b0, CTrace_CopyConstruct, TrivialCopyFn, Original_CTrace_CopyConstruct, CTrace_CopyConstruct);

// Purpose: the framework threads' translator of Windows structured
// exceptions: throws them as a C++ CStructuredException (with the record and
// the context), which the thread's catch blocks report.
void __cdecl Win32_TranslateStructuredException(std::uint32_t code, EXCEPTION_POINTERS* pointers) {
    alignas(4) framework::CStructuredException object;
    S3RE_CALL(kCStructuredExceptionConstruct, Win32_CStructuredException_Construct)(&object, nullptr, code, pointers, 1);
    using ThrowFn = void(__stdcall*)(void* object, std::uintptr_t throwInfo);
    msvc6::ThrowObject(&object, throw_info::kCStructuredException);
}

// Purpose: builds the exception object for a structured exception: message
// "could not be specified", the code, copies of the record and the context;
// also writes the crash report (errorlog.txt).
framework::CStructuredException* __fastcall Win32_CStructuredException_Construct(s3re::game::framework::CStructuredException* self, void* /*edx*/, std::uint32_t code,
                                                      const EXCEPTION_POINTERS* pointers, std::uint32_t mostDerived) {
    CStructuredException* const exception = self;
    if (mostDerived != 0) {
        exception->vbase = vbtables::kCStructuredException;
    }
    const auto allocator = static_cast<std::uint8_t>(mostDerived);
    String message;
    framework::MakeEmpty(&message, allocator);
    framework::AssignThroughAssigns(&message, texts::kCouldNotBeSpecified.c_str(), allocator);
    S3RE_CALL(kRunTimeErrorConstruct, Win32_CRunTimeError_Construct)(self, nullptr, &message, 0);
    framework::EraseAndFree(&message);
    exception->code = code;
    std::memcpy(&exception->record, pointers->ExceptionRecord, sizeof(exception->record));
    std::memcpy(&exception->context, pointers->ContextRecord, sizeof(exception->context));
    exception->vtable = vtables::kCStructuredException;
    S3RE_CALL(kRecordExceptionInfo, thirdparty::Win32_RecordExceptionInfo)(pointers, texts::kStructuredExceptionTitle.c_str());
    String description;  // (a removed log call's leftover; Describe sets its allocator byte)
    S3RE_CALL(kCStructuredExceptionDescribe, Win32_CStructuredException_Describe)(self, nullptr, &description);
    framework::EraseAndFree(&description);
    return self;
}

// Purpose: copies a structured exception (the compiler's copy for a catch
// by value: the message, the code, the record and the context).
framework::CStructuredException* __fastcall Win32_CStructuredException_CopyConstruct(s3re::game::framework::CStructuredException* self, void* /*edx*/, const s3re::game::framework::CStructuredException* other,
                                                          std::uint32_t mostDerived) {
    CStructuredException* const exception = self;
    const auto* source = other;
    if (mostDerived != 0) {
        exception->vbase = vbtables::kCStructuredException;
    }
    exception->vtable = vtables::kCObject;
    String* const message = &exception->message;
    message->allocator = static_cast<std::uint8_t>(Word(other));  // (the original reads the argument's slot)
    msvc6::detail::Clear(message);
    msvc6::String_AssignSubstr(message, nullptr, &source->message, 0, msvc6::detail::Npos());
    exception->vtable = vtables::kCRunTimeError;
    exception->code = source->code;
    std::memcpy(&exception->record, &source->record, sizeof(exception->record));
    std::memcpy(&exception->context, &source->context, sizeof(exception->context));
    exception->vtable = vtables::kCStructuredException;
    return self;
}

namespace {

// Describe's body; `wrongStreambufByte` >= 0 flips that byte of the stream's
// strstreambuf after construction (only the emulator self-test's wrong
// variants, which show that the bytes next to the spec's ignored
// strstreambuf pointers are compared).
String* DescribeStructured(void* self, String* result, int wrongStreambufByte) {
    const CStructuredException* const exception = AsStructured(self);
    DescribeFrame frame;
    std::uint8_t* const stream = frame.stream;
    void* const out = stream;  // (the ostream part is the stream's start)
    S3RE_CALL(kOstrstreamConstruct, msvc6::old_ios::Host_Ostrstream_Ctor)(reinterpret_cast<s3re::msvc6::old_ios::Ostream*>(stream), nullptr, frame.buffer, kBufferSize, kModeOut, 1);
    if (wrongStreambufByte >= 0) {
        static_cast<std::uint8_t*>(IosOf(stream)->streambuf)[wrongStreambufByte] ^= 1;
    }

    void* s = Put(out, texts::kStructuredExceptionHead.c_str());
    SetHex(IosOf(s), false);
    s = S3RE_CALL(kOstreamPutUnsigned, msvc6::old_ios::Host_Ostream_PutUnsigned)(
        static_cast<s3re::msvc6::old_ios::Ostream*>(s), nullptr, static_cast<std::uint32_t>(exception->code));
    s = Put(s, texts::kOccurredAt.c_str());
    SetHex(IosOf(s), false);
    msvc6::old_ios::Ostream* const atAddress = S3RE_CALL(kOstreamPutPointer, msvc6::old_ios::Host_Ostream_PutPointer)(
        static_cast<s3re::msvc6::old_ios::Ostream*>(s), nullptr, exception->record.ExceptionAddress);
    Put(atAddress, texts::kPeriodSpace.c_str());

    if (exception->code == EXCEPTION_ACCESS_VIOLATION) {
        const bool write = exception->record.ExceptionInformation[0] != 0;
        s = Put(out, write ? texts::kWriteTo.c_str() : texts::kReadFrom.c_str());
        SetHex(IosOf(s), write);
        void* const failed = S3RE_CALL(kOstreamPutLong, msvc6::old_ios::Host_Ostream_PutUnsignedLong)(
            static_cast<s3re::msvc6::old_ios::Ostream*>(s), nullptr,
            static_cast<std::uint32_t>(exception->record.ExceptionInformation[1]));
        Put(failed, texts::kFailedPeriod.c_str());
    } else if (const char* const text = CodeText(exception->code); text != nullptr) {
        Put(out, text);
    }

    // 0x614ace: the stream's text (pcount() characters of str()).
    const auto* streamBuf = static_cast<const Streambuf*>(IosOf(stream)->streambuf);
    const std::uint32_t count = streamBuf->pptr >= streamBuf->pbase ? streamBuf->pptr - streamBuf->pbase : 0;
    const auto* text = reinterpret_cast<const char*>(static_cast<std::uintptr_t>(
        CallThis(S3RE_CALL(kStrstreambufStr, msvc6::old_ios::Host_Strstreambuf_Str), streamBuf)));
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
    S3RE_CALL(kOstrstreamDestroy, msvc6::old_ios::Host_Ostrstream_Dtor)(stream + 8, nullptr);
    S3RE_CALL(kIosDestroy, msvc6::old_ios::Host_Ios_Dtor)(reinterpret_cast<s3re::msvc6::old_ios::Ios*>(stream + 8), nullptr);
    return result;
}

}  // namespace

// Purpose: the error report's text for a structured exception: its code and
// address, for an access violation the address read or written, else the
// kind of arithmetic error.
String* __fastcall Win32_CStructuredException_Describe(s3re::game::framework::CStructuredException* self, void* /*edx*/, String* result) {
    return DescribeStructured(self, result, -1);
}

// Emulator self-test pairings (tools/emutest/specs/self_test.py): Describe
// with a strstreambuf byte just below (+0x0f) or above (+0x30) the pointers
// the spec ignores changed.
String* __fastcall WrongStructuredDescribeStreambufLow(void* self, void* /*edx*/, String* result) {
    return DescribeStructured(self, result, 0x0f);
}
String* __fastcall WrongStructuredDescribeStreambufHigh(void* self, void* /*edx*/, String* result) {
    return DescribeStructured(self, result, 0x30);
}

// Purpose: destroys Describe's string stream when an exception unwinds it
// (the stream, then its ios virtual base).
std::uint32_t __fastcall OstrstreamCompleteDestructor(std::uintptr_t self, void* /*edx*/) {
    const std::uintptr_t stream = self + 8;
    S3RE_CALL(kOstrstreamDestroy, msvc6::old_ios::Host_Ostrstream_Dtor)(reinterpret_cast<void*>(stream), nullptr);
    return CallThis(S3RE_CALL(kIosDestroy, msvc6::old_ios::Host_Ios_Dtor), reinterpret_cast<const void*>(stream));
}

// Purpose: copies the root class part of an exception (its vtable; used
// when a CStructuredException is caught as a CObject by value).
void* __fastcall Win32_CObject_CopyConstruct(s3re::game::framework::CObject* self, void* /*edx*/, const void* /*other*/) {
    self->vtable = vtables::kCObject;
    return self;
}

// Purpose: copies the empty CTrace virtual base of the exception classes
// (nothing to copy).
void* __fastcall CTrace_CopyConstruct(void* self, void* /*edx*/, const void* /*other*/) {
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// The constructor and the translator run with RecordExceptionInfo replaced
// by a recording stub (it writes errorlog.txt); Describe runs for real (the
// MSVCIRT stream code). Exception records get codes from the list Describe
// knows, plus random ones; strings are compared by text (heap pointers
// differ between the runs) and by their count byte.

namespace {

constexpr std::uint32_t kInterestingCodes[] = {
    EXCEPTION_ACCESS_VIOLATION,     EXCEPTION_ACCESS_VIOLATION,      EXCEPTION_INT_DIVIDE_BY_ZERO,
    EXCEPTION_STACK_OVERFLOW,       EXCEPTION_FLT_DIVIDE_BY_ZERO,    EXCEPTION_FLT_DENORMAL_OPERAND,
    EXCEPTION_FLT_INVALID_OPERATION, EXCEPTION_FLT_OVERFLOW,         EXCEPTION_FLT_STACK_CHECK,
    EXCEPTION_FLT_UNDERFLOW,        EXCEPTION_FLT_INEXACT_RESULT,    EXCEPTION_BREAKPOINT,
    0xe06d7363,                     0,
};

std::uint32_t RandomCode(test::Rng& rng) {
    if (rng.Chance(1, 6)) {
        return rng.Next32();
    }
    return kInterestingCodes[rng.Below(sizeof(kInterestingCodes) / sizeof(kInterestingCodes[0]))];
}

struct ExceptionInput {
    EXCEPTION_RECORD record;
    CONTEXT context;
    EXCEPTION_POINTERS pointers;
};

void FillInput(test::Rng& rng, ExceptionInput* input) {
    rng.Fill(&input->record, sizeof(input->record));
    rng.Fill(&input->context, sizeof(input->context));
    input->record.ExceptionCode = RandomCode(rng);
    if (rng.Chance(1, 2)) {
        input->record.ExceptionInformation[0] = rng.Chance(1, 2) ? 0 : 1;
    }
    input->pointers.ExceptionRecord = &input->record;
    input->pointers.ContextRecord = &input->context;
}

// The string's text and count byte (none: -1).
struct StringState {
    std::vector<char> text;
    std::uint32_t len = 0;
    std::uint32_t res = 0;
    std::int32_t count = -1;
    std::uint8_t allocator = 0;
    bool operator==(const StringState&) const = default;
};

StringState StateOf(const String& s) {
    StringState state;
    state.len = s.len;
    state.res = s.res;
    state.allocator = s.allocator;
    if (s.ptr != nullptr) {
        state.text.assign(s.ptr, s.ptr + s.len + 1);
        state.count = static_cast<std::uint8_t>(s.ptr[-1]);
    }
    return state;
}

// RecordExceptionInfo replaced by a recorder (cdecl: the caller pops).
std::vector<std::uint32_t>* g_reports = nullptr;
void __cdecl RecordReportStub(const EXCEPTION_POINTERS* pointers, const char* title) {
    if (g_reports != nullptr) {
        g_reports->push_back(Word(pointers));
        g_reports->push_back(std::strcmp(title, texts::kStructuredExceptionTitle.c_str()) == 0 ? 1u : 0u);
    }
}

class ReportStub {
public:
    explicit ReportStub(std::vector<std::uint32_t>* reports) {
        g_reports = reports;
        test::PatchJump(kRecordExceptionInfo, reinterpret_cast<const void*>(&RecordReportStub));
    }
    ~ReportStub() {
        test::UnpatchJump(kRecordExceptionInfo);
        g_reports = nullptr;
    }
    ReportStub(const ReportStub&) = delete;
    ReportStub& operator=(const ReportStub&) = delete;
};

// An exception object's bytes with the message replaced by its state.
struct ObjectState {
    std::vector<std::uint8_t> bytes;  // the object with the message's 16 bytes zeroed, plus guard bytes
    StringState message;
    std::uint32_t eax = 0;
    std::vector<std::uint32_t> reports;
    bool operator==(const ObjectState&) const = default;
};

constexpr std::size_t kGuard = 16;

ObjectState Capture(const std::uint8_t* object, std::size_t size) {
    ObjectState state;
    state.bytes.assign(object, object + size + kGuard);
    std::memset(state.bytes.data() + offsetof(framework::CException, message), 0, sizeof(String));
    state.message = StateOf(*reinterpret_cast<const String*>(object + offsetof(framework::CException, message)));
    return state;
}

void FreeMessage(std::uint8_t* object) {
    auto* message = reinterpret_cast<String*>(object + offsetof(framework::CException, message));
    msvc6::String_Tidy(message, nullptr, 1);
}

// --- the constructor ---

ObjectState RunConstruct(StructuredCtorFn fn, const std::uint8_t* start, const ExceptionInput& input,
                         std::uint32_t mostDerived) {
    alignas(4) std::uint8_t object[sizeof(CStructuredException) + kGuard];
    std::memcpy(object, start, sizeof(object));
    std::vector<std::uint32_t> reports;
    std::uint32_t eax = 0;
    {
        ReportStub stub(&reports);
        eax = Word(fn(test::AnyPointer(object), nullptr, input.record.ExceptionCode, &input.pointers, mostDerived));
    }
    ObjectState state = Capture(object, sizeof(CStructuredException));
    state.eax = eax - Word(object);
    state.reports = reports;
    FreeMessage(object);
    return state;
}

int CompareConstruct(test::Context& ctx, StructuredCtorFn candidate, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        ExceptionInput input;
        FillInput(ctx.rng(), &input);
        std::uint8_t start[sizeof(CStructuredException) + kGuard];
        ctx.rng().Fill(start, sizeof(start));
        const std::uint32_t mostDerived = ctx.rng().Chance(1, 3) ? 0 : (ctx.rng().Chance(1, 2) ? 1 : ctx.rng().Next32());
        const ObjectState expected = RunConstruct(Original_Win32_CStructuredException_Construct, start, input, mostDerived);
        const ObjectState actual = RunConstruct(candidate, start, input, mostDerived);
        if (!S3RE_EXPECT(expected == actual)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: code 0x%08x", i, static_cast<unsigned>(input.record.ExceptionCode));
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: the message's allocator byte from the code instead of mostDerived.
framework::CStructuredException* __fastcall WrongStructuredConstruct(s3re::game::framework::CStructuredException* self, void* edx, std::uint32_t code, const EXCEPTION_POINTERS* pointers,
                                          std::uint32_t mostDerived) {
    Win32_CStructuredException_Construct(self, edx, code, pointers, mostDerived);
    AsStructured(self)->message.allocator = static_cast<std::uint8_t>(code ^ 1);
    return self;
}

// --- the copy constructor ---

ObjectState RunCopy(StructuredCopyFn fn, const std::uint8_t* start, const std::uint8_t* source,
                    std::uint32_t mostDerived) {
    alignas(4) std::uint8_t object[sizeof(CStructuredException) + kGuard];
    std::memcpy(object, start, sizeof(object));
    const std::uint32_t eax = Word(fn(test::AnyPointer(object), nullptr, reinterpret_cast<const s3re::game::framework::CStructuredException*>(source), mostDerived));
    ObjectState state = Capture(object, sizeof(CStructuredException));
    state.eax = eax - Word(object);
    // The source's count byte (shared: incremented).
    const auto* sourceMessage = reinterpret_cast<const String*>(source + offsetof(framework::CException, message));
    state.reports.push_back(sourceMessage->ptr != nullptr ? static_cast<std::uint8_t>(sourceMessage->ptr[-1]) : 0x100u);
    auto* message = reinterpret_cast<String*>(object + offsetof(framework::CException, message));
    state.reports.push_back(message->ptr != nullptr && message->ptr == sourceMessage->ptr ? 1u : 0u);
    FreeMessage(object);
    return state;
}

int CompareCopy(test::Context& ctx, StructuredCopyFn candidate, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        alignas(4) std::uint8_t source[sizeof(CStructuredException)];
        ctx.rng().Fill(source, sizeof(source));
        auto* message = reinterpret_cast<String*>(source + offsetof(framework::CException, message));
        msvc6::detail::Clear(message);
        static const char* const kTexts[] = {"", "x", "could not be specified", "a longer message of some length"};
        const char* const text = kTexts[ctx.rng().Below(4)];
        if (ctx.rng().Chance(4, 5)) {
            msvc6::String_AssignChars(message, nullptr, text, msvc6::detail::Length(text));
            if (message->ptr != nullptr) {
                const std::uint8_t counts[] = {0, 1, 5, 0xfd, 0xfe, 0xff};
                message->ptr[-1] = static_cast<char>(counts[ctx.rng().Below(6)]);
            }
        }
        const std::uint8_t savedCount = message->ptr != nullptr ? static_cast<std::uint8_t>(message->ptr[-1]) : 0;
        std::uint8_t start[sizeof(CStructuredException) + kGuard];
        ctx.rng().Fill(start, sizeof(start));
        const std::uint32_t mostDerived = ctx.rng().Chance(1, 2) ? 0 : 1;
        const ObjectState expected = RunCopy(Original_Win32_CStructuredException_CopyConstruct, start, source, mostDerived);
        if (message->ptr != nullptr) {
            message->ptr[-1] = static_cast<char>(savedCount);
        }
        const ObjectState actual = RunCopy(candidate, start, source, mostDerived);
        if (message->ptr != nullptr) {
            message->ptr[-1] = 0;
        }
        msvc6::String_Tidy(message, nullptr, 1);
        if (!S3RE_EXPECT(expected == actual)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: the record copied, the context not.
framework::CStructuredException* __fastcall WrongStructuredCopy(s3re::game::framework::CStructuredException* self, void* edx, const s3re::game::framework::CStructuredException* other, std::uint32_t mostDerived) {
    const std::uint8_t saved = AsStructured(self)->context.SegCs & 0xff;
    Win32_CStructuredException_CopyConstruct(self, edx, other, mostDerived);
    AsStructured(self)->context.SegCs = (AsStructured(self)->context.SegCs & ~0xffu) | saved;
    return self;
}

// --- Describe ---

struct DescribeState {
    StringState result;  // allocator byte left out (uninitialized in the original)
    std::uint32_t eax = 0;
    bool operator==(const DescribeState&) const = default;
};

DescribeState RunDescribe(StructuredDescribeFn fn, const std::uint8_t* object) {
    String result;
    std::memset(&result, 0xcd, sizeof(result));
    DescribeState state;
    state.eax = Word(fn(reinterpret_cast<s3re::game::framework::CStructuredException*>(const_cast<std::uint8_t*>(object)), nullptr, &result)) - Word(&result);
    state.result = StateOf(result);
    state.result.allocator = 0;
    msvc6::String_Tidy(&result, nullptr, 1);
    return state;
}

int CompareDescribe(test::Context& ctx, StructuredDescribeFn candidate, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        alignas(4) std::uint8_t object[sizeof(CStructuredException)];
        ctx.rng().Fill(object, sizeof(object));
        CStructuredException* const exception = AsStructured(object);
        exception->code = RandomCode(ctx.rng());
        if (ctx.rng().Chance(1, 2)) {
            exception->record.ExceptionInformation[0] = ctx.rng().Chance(1, 2) ? 0 : 1;
        }
        if (ctx.rng().Chance(1, 8)) {
            exception->record.ExceptionAddress = nullptr;
        }
        const DescribeState expected = RunDescribe(Original_Win32_CStructuredException_Describe, object);
        const DescribeState actual = RunDescribe(candidate, object);
        if (!S3RE_EXPECT(expected == actual)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: code 0x%08x", i, static_cast<unsigned>(exception->code));
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: "Read from " and "Write to " swapped (a different text).
String* __fastcall WrongStructuredDescribe(s3re::game::framework::CStructuredException* self, void* edx, String* result) {
    CStructuredException* const exception = AsStructured(self);
    exception->record.ExceptionInformation[0] = exception->record.ExceptionInformation[0] == 0 ? 1 : 0;
    String* const r = Win32_CStructuredException_Describe(self, edx, result);
    exception->record.ExceptionInformation[0] = exception->record.ExceptionInformation[0] == 0 ? 1 : 0;
    return r;
}

// --- the translator ---

struct ThrowState {
    bool threw = false;
    std::uintptr_t throwInfo = 0;
    ObjectState object;
    bool operator==(const ThrowState&) const = default;
};

ThrowState* g_throwState = nullptr;

int CaptureThrow(const EXCEPTION_RECORD* record) {
    ThrowState* const state = g_throwState;
    if (record->ExceptionCode == 0xe06d7363 && record->NumberParameters >= 3) {
        state->threw = true;
        state->throwInfo = record->ExceptionInformation[2];
        const auto* object = reinterpret_cast<const std::uint8_t*>(record->ExceptionInformation[1]);
        state->object = Capture(object, sizeof(CStructuredException) - kGuard);  // (no guard bytes: a stack object)
        state->object.bytes.resize(sizeof(CStructuredException));
        FreeMessage(const_cast<std::uint8_t*>(object));
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

void RunGuardedTranslate(TranslatorFn fn, const ExceptionInput& input) {
    __try {
        fn(input.record.ExceptionCode, const_cast<EXCEPTION_POINTERS*>(&input.pointers));
    } __except (CaptureThrow(GetExceptionInformation()->ExceptionRecord)) {
    }
}

ThrowState RunTranslate(TranslatorFn fn, const ExceptionInput& input) {
    ThrowState state;
    g_throwState = &state;
    std::vector<std::uint32_t> reports;
    {
        ReportStub stub(&reports);
        RunGuardedTranslate(fn, input);
    }
    g_throwState = nullptr;
    state.object.reports = reports;
    return state;
}

int CompareTranslate(test::Context& ctx, TranslatorFn candidate, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        ExceptionInput input;
        FillInput(ctx.rng(), &input);
        const ThrowState expected = RunTranslate(Original_Win32_TranslateStructuredException, input);
        const ThrowState actual = RunTranslate(candidate, input);
        bool same = S3RE_EXPECT(expected.threw && actual.threw);
        same = S3RE_EXPECT(expected == actual) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: the object constructed as not most derived (no vbtable pointer).
void __cdecl WrongTranslateStructured(std::uint32_t code, EXCEPTION_POINTERS* pointers) {
    alignas(4) std::uint8_t object[sizeof(CStructuredException)] = {};
    CallThis(kCStructuredExceptionConstruct, object, code, pointers, 0);
    using ThrowFn = void(__stdcall*)(void* object, std::uintptr_t throwInfo);
    msvc6::ThrowObject(object, throw_info::kCStructuredException);
}

// --- the small copies and the stream destructor ---

int CompareTrivialCopies(test::Context& ctx, TrivialCopyFn objectCopy, TrivialCopyFn traceCopy, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        std::uint8_t start[16], other[16];
        ctx.rng().Fill(start, sizeof(start));
        ctx.rng().Fill(other, sizeof(other));
        for (int which = 0; which < 2; ++which) {
            const TrivialCopyFn original = which == 0 ? static_cast<TrivialCopyFn>(test::AnyFunction(Original_Win32_CObject_CopyConstruct)) : Original_CTrace_CopyConstruct;
            const TrivialCopyFn candidate = which == 0 ? objectCopy : traceCopy;
            std::uint8_t a[16], b[16];
            std::memcpy(a, start, sizeof(a));
            std::memcpy(b, start, sizeof(b));
            const std::uint32_t eaxA = Word(original(a, nullptr, other)) - Word(a);
            const std::uint32_t eaxB = Word(candidate(b, nullptr, other)) - Word(b);
            if (!S3RE_EXPECT_EQ(eaxA, eaxB) || !S3RE_EXPECT(std::memcmp(a, b, sizeof(a)) == 0)) {
                ctx.Fail(__FILE__, __LINE__, "  case %d, copy %d", i, which);
                if (++failures > 3) {
                    return failures;
                }
            }
        }
    }
    return failures;
}

void* __fastcall WrongObjectCopy(void* self, void*, const void*) {
    static_cast<framework::CObject*>(self)->vtable = vtables::kCRunTimeError;
    return self;
}

struct DtorRun {
    std::uint32_t eax;
    std::vector<test::StubCall> calls;
};

DtorRun RunOstrstreamDtor(OstrstreamDtorFn fn, std::uint8_t* object) {
    DtorRun run{};
    test::CalleeStubs stubs;
    stubs.Install<0, kOstrstreamDestroy>();
    stubs.Install<0, kIosDestroy>([](CGameData*, std::uint32_t self, const std::uint32_t*) { return self ^ 0x5a; });
    stubs.SetWorld(reinterpret_cast<CGameData*>(object));
    run.eax = fn(reinterpret_cast<std::uintptr_t>(object), nullptr);
    run.calls = stubs.Take();
    return run;
}

int CompareOstrstreamDtor(test::Context& ctx, OstrstreamDtorFn candidate, int cases) {
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        alignas(4) static std::uint8_t object[0x40];
        ctx.rng().Fill(object, sizeof(object));
        const DtorRun a = RunOstrstreamDtor(Original_OstrstreamCompleteDestructor, object);
        const DtorRun b = RunOstrstreamDtor(candidate, object);
        if (!S3RE_EXPECT_EQ(a.eax, b.eax) || !S3RE_EXPECT(a.calls == b.calls)) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", i);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: the destructors in the other order.
std::uint32_t __fastcall WrongOstrstreamDestructor(std::uintptr_t self, void*) {
    CallThis(kIosDestroy, reinterpret_cast<const void*>(self + 8));
    return CallThis(kOstrstreamDestroy, reinterpret_cast<const void*>(self + 8));
}

}  // namespace

S3RE_TEST(Win32StructuredException_MatchOriginal) {
    CompareConstruct(ctx, &Win32_CStructuredException_Construct, 300);
    CompareCopy(ctx, &Win32_CStructuredException_CopyConstruct, 300);
    CompareDescribe(ctx, &Win32_CStructuredException_Describe, 500);
    CompareTranslate(ctx, &Win32_TranslateStructuredException, 200);
    CompareTrivialCopies(ctx, test::AnyFunction(&Win32_CObject_CopyConstruct), &CTrace_CopyConstruct, 50);
    CompareOstrstreamDtor(ctx, &OstrstreamCompleteDestructor, 50);
}

S3RE_TEST(Win32StructuredException_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareConstruct(probe, &WrongStructuredConstruct, 50) > 0);
    S3RE_EXPECT(CompareCopy(probe, &WrongStructuredCopy, 50) > 0);
    S3RE_EXPECT(CompareDescribe(probe, &WrongStructuredDescribe, 200) > 0);
    S3RE_EXPECT(CompareTranslate(probe, &WrongTranslateStructured, 50) > 0);
    S3RE_EXPECT(CompareTrivialCopies(probe, &WrongObjectCopy, &CTrace_CopyConstruct, 20) > 0);
    S3RE_EXPECT(CompareOstrstreamDtor(probe, &WrongOstrstreamDestructor, 20) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
