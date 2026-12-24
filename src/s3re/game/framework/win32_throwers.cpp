// The framework's other exception classes and the functions that throw them
// (Win32\Classes.cpp, RTTI names; session 58, wip/framework-errors):
// Win32::CHResult (a Windows error or HRESULT), CTimeout, CMMException
// (winmm), CMCIException (the CD audio's MCI), and the destructors of every
// exception class whose only member is the message (one shape, compiled
// many times). Layouts: framework_layout.h (CException: +0 vtable, +4
// virtual-base pointer, +8 message; CHResult +0x18 code, +0x1c location;
// CCodeException +0x18 code). Constructors are thiscall with the hidden
// last argument `mostDerived` (see win32_exceptions.cpp).
//
// Win32::CHResult::CHResult (0x00613220): (msg, code, const string*
//   location, mostDerived) ret 10h: if mostDerived, +4 = 0x65d8e8;
//   CRunTimeError(msg, 0); +0x18 = code; +0x1c = an empty string whose
//   allocator byte is the low byte of mostDerived, then assign(location, 0,
//   -1); +0 = 0x65d8e0; Describe() into a temporary that is split, erased
//   and freed again (a removed log call, as in CAssertmentFailed). EAX = this.
// Win32::CHResult::Describe (0x006134d0, slot 1): (string* result) ret 4.
//   A Win32 HRESULT (facility bits (code & 0x1fff0000) == 0x70000):
//   FormatMessageA(ALLOCATE_BUFFER | FROM_SYSTEM, 0, code & 0xffff,
//   LANG_USER_DEFAULT, &text, 0, 0); on failure sprintf(buffer, "Windows
//   error #%x occurred at %s.", code, message); otherwise the system text
//   without its last two characters (the CR LF; string(text, al) then
//   string(that, 0, strlen - 2, al)) goes into sprintf(buffer, "Windows
//   error #%x (%s) occured at %s.", code, text, message), then LocalFree.
//   Any other code: FormatMessageA with the whole code, its result not
//   checked; the text is built with _Tidy + assign instead, then the same
//   sprintf and LocalFree. *result = string(buffer) (through two
//   temporaries); its allocator byte comes from an uninitialized local
//   (ours 0; never read). EAX = result.
// Win32::CHResult::~CHResult (0x00613340): location (+0x1c) and message
//   (+8) erased and freed, then ~CObject.
// Win32::ThrowWin32Error (0x00610de0) / ThrowHResult (0x00611050):
//   fastcall (ECX = expression, EDX = file, stack: line, code, const
//   string* location), never return: the message expression + ", file " +
//   file + ", line " + _itoa(line) (Win32_BuildPlaceMessage, the code of
//   ThrowOutOfMemory); new 0x2c bytes, CHResult(message, hr, location, 1)
//   (null if new fails), thrown with ThrowInfo 0x68ea98. ThrowWin32Error
//   makes the HRESULT from a GetLastError code: 0 stays 0, otherwise
//   (code & 0xffff) | 0x80070000; ThrowHResult passes the code as it is.
// Win32::CTimeout::CTimeout (0x00615120): (msg, mostDerived) ret 8: if
//   mostDerived, +4 = 0x65d938; CRunTimeError(msg, 0); +0 = 0x65d930.
// Win32::ThrowTimeout (0x00610ba0): (expression, file; line): message as
//   above, new 0x18 bytes, CTimeout(message, 1), ThrowInfo 0x674f38.
// Win32::CMMException::CMMException (0x00613a40) and
//   Win32::CMCIException::CMCIException (0x00613fc0): (msg, code,
//   mostDerived) ret 0Ch: virtual-base pointer 0x65d8fc / 0x65d910;
//   CRunTimeError(msg, 0); +0x18 = code; vtable 0x65d8f4 / 0x65d908; then
//   their Describe into a temporary that is split, erased and freed.
// Win32::CMMException::Describe (0x00613cd0): "Multimedia Error #" +
//   _ultoa(code) + " at " + message. EAX = result.
// Win32::CMCIException::Describe (0x00614250): mciGetErrorStringA(code,
//   text, 1024) (its result not checked; the buffer starts as the word at
//   0x7e9178, then zeros), then "MCI Error #" + _ultoa(code) + " (" + text
//   + ") at " + message. EAX = result.
// Win32::ThrowMMError (0x006112a0): (expression, file; line, code): message
//   as above, new 0x1c bytes, CMMException(message, code, 1), ThrowInfo
//   0x682f68.
// Win32::ThrowMCIError (0x006114f0): (expression, file; line, code): its
//   own message code: message = expression; then the strings _itoa(line),
//   ", line ", file and ", file " are constructed in this order and joined
//   as message + ", file " + file + ", line " + number with operator+
//   (0x4077f0); new 0x1c bytes, CMCIException(message, code, 1), ThrowInfo
//   0x68ec98.
// Destructors of the classes without members of their own (the inlined
//   ~string of the message, then ~CObject 0x610330; EAX not used):
//   CException 0x610830, CRunTimeError 0x5b93c0, COutOfMemory 0x612790,
//   CProgrammingError 0x612c80, CAssertmentFailed 0x612d80, CTimeout
//   0x615170, CMMException 0x613bd0, CStructuredException 0x60e490,
//   DirectX::CDirectInputException 0x5b94c0, CDirectDrawException 0x5be3e0,
//   CDirectPlayException 0x5c0010, Lobby::priv::CDataError 0x600400,
//   CSyncError 0x600770, CReparseError 0x600ae0 (and CDirectSoundException, CAppNotActiveException, CMCIException in
//   directx_sound_files.cpp).
//
// Allocator bytes: the temporaries' are uninitialized stack bytes in the
// original; all of them are freed before the functions return, so ours use
// 0. The results of the Describe functions keep theirs (a known,
// behaviour-irrelevant difference: MSVC 6.0's allocator is an empty class).
//
// The throwers destroy their message string while the exception unwinds,
// and free the object's block if its constructor throws, as the originals'
// EH frames do (framework::ThrowWithMessage, exception_strings.h).
//
// Known difference: CHResult::Describe of a non-Win32 code
// reads the pointer FormatMessageA left behind even when it failed; the
// original's is an uninitialized local (it would take strlen of garbage),
// ours starts as null and then skips the text. Both only happen on the
// way to a fatal error report.

#include "game/framework/thread_layout.h"
#include "game/framework/win32_api_idioms.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/framework/directx_input_layout.h"
#include "game/framework/structured_exception.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/format.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "msvc6/virtual_base.h"
#include "game/net/lobby_errors_layout.h"

#include <cstdint>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
char* __cdecl Crt_itoa(std::uint32_t value, char* buffer, std::uint32_t radix);  // ../msvc6/crt_convert.cpp
char* __cdecl Crt_ultoa(std::uint32_t value, char* buffer, std::uint32_t radix);  // ../msvc6/crt_convert.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// win32_errors.cpp
void Win32_BuildPlaceMessage(msvc6::String* message, const char* text, const char* file, std::int32_t line);

namespace {

using framework::CHResult;
using msvc6::String;

// The constructors, called through their S3.EXE addresses (ours through the
// hooks) as the throwers call them.
constexpr std::uintptr_t kItoa = 0x00621380;
S3RE_CODE_CONSTANT std::uintptr_t kUltoa = S3RE_CODE(0x006213aa, Crt_ultoa);
S3RE_CODE_CONSTANT std::uintptr_t kSprintf = S3RE_CODE(0x0061f27e, Crt_sprintf);
constexpr std::int32_t kDecimal = 10;  // _itoa's radix

// Object sizes the throwers allocate.
constexpr std::uint32_t kHResultBytes = sizeof(framework::CHResult);  // 0x2c
constexpr std::uint32_t kTimeoutBytes = sizeof(framework::CTimeout);  // 0x18
constexpr std::uint32_t kCodeExceptionBytes = sizeof(framework::CMMException);  // 0x1c, CMCIException's too
static_assert(sizeof(framework::CMCIException) == kCodeExceptionBytes);

// HRESULTs
constexpr std::uint32_t kFacilityMask = 0x1FFF0000;
constexpr std::uint32_t kFacilityWin32 = 7u << 16;          // FACILITY_WIN32 (7) in the facility bits
constexpr std::uint32_t kWin32ErrorBase = 0x80070000;      // HRESULT_FROM_WIN32's high word
constexpr std::uint32_t kWin32CodeMask = 0xFFFF;
// FormatMessageA
constexpr std::uint32_t kFormatFlags = 0x1100;  // FORMAT_MESSAGE_ALLOCATE_BUFFER | FROM_SYSTEM
constexpr std::uint32_t kUserDefaultLanguage = 0x400;  // LANG_USER_DEFAULT
constexpr std::uint32_t kLineEndLength = 2;            // the CR LF FormatMessageA ends its text with

constexpr std::uint32_t kDescribeBufferBytes = 0x1000;  // CHResult::Describe's sprintf buffer
constexpr std::uint32_t kMciTextBytes = 0x400;           // CMCIException::Describe's text buffer


// _ultoa(value, digits, 10).
char* Number(std::uint32_t value, char* digits) {
    return S3RE_CALL(kUltoa, msvc6::Crt_ultoa)(value, digits, kDecimal);
}

}  // namespace

s3re::game::framework::CHResult* __fastcall Win32_CHResult_Construct(s3re::game::framework::CHResult* self, void* edx, const String* msg, std::uint32_t code,
                                          const String* location, std::uint32_t mostDerived);
String* __fastcall Win32_CHResult_Describe(s3re::game::framework::CHResult* self, void* edx, String* result);
void __fastcall Win32_CHResult_Destroy(s3re::game::framework::CHResult* self, void* edx);
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const String* location);
void __fastcall Win32_ThrowHResult(const char* text, const char* file, std::int32_t line, std::uint32_t hr,
                                   const String* location);
s3re::game::framework::CTimeout* __fastcall Win32_CTimeout_Construct(s3re::game::framework::CTimeout* self, void* edx, const String* msg, std::uint32_t mostDerived);
void __fastcall Win32_ThrowTimeout(const char* text, const char* file, std::int32_t line);
s3re::game::framework::CMMException* __fastcall Win32_CMMException_Construct(s3re::game::framework::CMMException* self, void* edx, const String* msg, std::uint32_t code,
                                              std::uint32_t mostDerived);
String* __fastcall Win32_CMMException_Describe(s3re::game::framework::CMMException* self, void* edx, String* result);
void __fastcall Win32_ThrowMMError(const char* text, const char* file, std::int32_t line, std::uint32_t code);
s3re::game::framework::CMCIException* __fastcall Win32_CMCIException_Construct(s3re::game::framework::CMCIException* self, void* edx, const String* msg, std::uint32_t code,
                                               std::uint32_t mostDerived);
String* __fastcall Win32_CMCIException_Describe(s3re::game::framework::CMCIException* self, void* edx, String* result);
void __fastcall Win32_ThrowMCIError(const char* text, const char* file, std::int32_t line, std::uint32_t code);
void __fastcall Win32_CException_Destroy(s3re::game::framework::CException* self, void* edx);
void __fastcall Win32_CRunTimeError_Destroy(s3re::game::framework::CRunTimeError* self, void* edx);
void __fastcall Win32_COutOfMemory_Destroy(s3re::game::framework::COutOfMemory* self, void* edx);
void __fastcall Win32_CProgrammingError_Destroy(s3re::game::framework::CProgrammingError* self, void* edx);
void __fastcall Win32_CAssertmentFailed_Destroy(s3re::game::framework::CAssertmentFailed* self, void* edx);
void __fastcall Win32_CTimeout_Destroy(s3re::game::framework::CTimeout* self, void* edx);
void __fastcall Win32_CMMException_Destroy(s3re::game::framework::CMMException* self, void* edx);
void __fastcall Win32_CStructuredException_Destroy(s3re::game::framework::CStructuredException* self, void* edx);
void __fastcall DirectX_CDirectInputException_Destroy(s3re::game::framework::CDirectInputException* self, void* edx);
void __fastcall DirectX_CDirectDrawException_Destroy(s3re::game::framework::CDirectDrawException* self, void* edx);
void __fastcall DirectX_CDirectPlayException_Destroy(s3re::game::framework::CDirectPlayException* self, void* edx);
void __fastcall Lobby_CDataError_Destroy(s3re::game::lobby::CDataError* self, void* edx);
void __fastcall Lobby_CSyncError_Destroy(s3re::game::lobby::CSyncError* self, void* edx);
void __fastcall Lobby_CReparseError_Destroy(s3re::game::lobby::CReparseError* self, void* edx);

// ---------------------------------------------------------------------------
// CHResult
// ---------------------------------------------------------------------------

// The constructors under their second names, with the most-derived flag
// (S3RE_PART_FUNCTION).
extern "C" {
framework::CHResult* __fastcall Win32_CHResult_ConstructPart(framework::CHResult* self, S3RE_PART_EDX(void* edx) const String* msg, std::uint32_t code, const String* location, std::uint32_t mostDerived) noexcept(false);
framework::CTimeout* __fastcall Win32_CTimeout_ConstructPart(framework::CTimeout* self, S3RE_PART_EDX(void* edx) const String* msg, std::uint32_t mostDerived) noexcept(false);
framework::CMMException* __fastcall Win32_CMMException_ConstructPart(framework::CMMException* self, S3RE_PART_EDX(void* edx) const String* msg, std::uint32_t code, std::uint32_t mostDerived) noexcept(false);
framework::CMCIException* __fastcall Win32_CMCIException_ConstructPart(framework::CMCIException* self, S3RE_PART_EDX(void* edx) const String* msg, std::uint32_t code, std::uint32_t mostDerived) noexcept(false);
}

S3RE_HOOK(0x00613220, Win32_CHResult_Construct, decltype(&Win32_CHResult_Construct), Original_Win32_CHResult_Construct,
          Win32_CHResult_Construct);

// Purpose: constructor of the exception for a failed Windows call (the
// error code as an HRESULT, for the game's error report).
framework::CHResult* __fastcall Win32_CHResult_Construct(framework::CHResult* self, void* edx, const String* msg, std::uint32_t code, const String* location, std::uint32_t mostDerived) {
    Win32_CHResult_ConstructPart(self, S3RE_PART_EDX(edx) msg, code, location, mostDerived);
    self->location.allocator = static_cast<std::uint8_t>(mostDerived);
    return self;
}

framework::CHResult::CHResult(const String* text, std::uint32_t code_, const String* place)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCHResult)), CRunTimeError(text), code(code_) {
    S3RE_PART_FUNCTION(Win32_CHResult_ConstructPart, 24);
    framework::MakeEmpty(&location, 0);  // (the hooked constructor's allocator byte is its flag's low byte)
    msvc6::String_AssignSubstr(&location, nullptr, place, 0, 0xFFFFFFFFu);
    S3RE_ORIGINAL_VTABLE(this, kCHResult);
    framework::DropDescription(this, S3RE_CALL(0x006134d0, Win32_CHResult_Describe));
}

namespace {

// The system text without the CR LF at its end, as the facility-Win32 branch
// builds it (0x61357a..0x6135ec): string(text, al), string(that, 0, n - 2, al).
void TrimmedByConstructors(String* described, const char* text, std::uint32_t trimmed) {
    const std::uint8_t allocator = 0;
    String fromText;
    String copy;
    msvc6::String_FromText(&fromText, nullptr, text, &allocator);
    msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, trimmed, &allocator);
    msvc6::String_AssignSubstr(described, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
}

// The same in the other branch (0x6136ce..0x613765): _Tidy + assign(text, n).
void TrimmedByAssign(String* described, const char* text, std::uint32_t trimmed) {
    const std::uint8_t allocator = 0;
    String chars;
    framework::MakeEmpty(&chars, allocator);
    msvc6::String_AssignChars(&chars, nullptr, text, msvc6::detail::Length(text));
    String copy;
    msvc6::String_FromSubstr(&copy, nullptr, &chars, 0, trimmed, &allocator);
    msvc6::String_AssignSubstr(described, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&chars, nullptr, 1);
}

std::uint32_t FormatSystemMessage(std::uint32_t id, char** text) {
    return g_importFormatMessageA.get()(kFormatFlags, nullptr, id, kUserDefaultLanguage, framework::AllocatedBufferArgument(text),
                                        0, nullptr);
}

}  // namespace

S3RE_HOOK(0x006134d0, Win32_CHResult_Describe, decltype(&Win32_CHResult_Describe), Original_Win32_CHResult_Describe,
          Win32_CHResult_Describe);

// Purpose: the text of a Windows error for the error report: "Windows error
// #<code> (<the system's message>) occured at <where>".
String* __fastcall Win32_CHResult_Describe(framework::CHResult* self, void* /*edx*/, String* result) {
    return self->CHResult::Describe(result);
}

String* framework::CHResult::Describe(String* result) {
    const auto sprintf = S3RE_CALL(kSprintf, msvc6::Crt_sprintf);
    char buffer[kDescribeBufferBytes];
    char* systemText = nullptr;  // uninitialized in the original (see the header)
    const std::uint8_t allocator = 0;
    if ((code & kFacilityMask) == kFacilityWin32) {
        if (FormatSystemMessage(code & kWin32CodeMask, &systemText) == 0) {
            sprintf(buffer, texts::kWindowsError.c_str(), code, msvc6::detail::CStr(&message));
        } else {
            const char* const at = msvc6::detail::CStr(&message);
            String described;
            framework::MakeEmpty(&described, allocator);
            if (systemText != nullptr) {
                TrimmedByConstructors(&described, systemText, msvc6::detail::Length(systemText) - kLineEndLength);
            }
            sprintf(buffer, texts::kWindowsErrorText.c_str(), code, msvc6::detail::CStr(&described), at);
            framework::CallEraseAndFree(&described);
            g_importLocalFree.get()(systemText);
        }
    } else {
        FormatSystemMessage(code, &systemText);  // result not checked
        const char* const at = msvc6::detail::CStr(&message);
        String described;
        framework::MakeEmpty(&described, allocator);
        if (systemText != nullptr) {
            TrimmedByAssign(&described, systemText, msvc6::detail::Length(systemText) - kLineEndLength);
        }
        sprintf(buffer, texts::kWindowsErrorText.c_str(), code, msvc6::detail::CStr(&described), at);
        msvc6::String_Split(&described, nullptr);
        framework::EraseAndFree(&described);
        g_importLocalFree.get()(systemText);
    }
    framework::MakeEmpty(result, allocator);  // the original's allocator byte is uninitialized
    framework::AssignThroughAssigns(result, buffer, allocator);
    return result;
}

S3RE_HOOK(0x00613340, Win32_CHResult_Destroy,decltype(&Win32_CHResult_Destroy), Original_Win32_CHResult_Destroy,
          Win32_CHResult_Destroy);

// Purpose: destructor of the Windows-error exception (frees its strings).
void __fastcall Win32_CHResult_Destroy(CHResult* self, void* /*edx*/) {
    self->CHResult::~CHResult();
}

framework::CHResult::~CHResult() noexcept(false) {
    framework::DestroyMember(&location);
}

namespace {

void ThrowHResultObject(const char* text, const char* file, std::int32_t line, std::uint32_t hr,
                        const String* location) {
    String message;  // destroyed while the exception unwinds (ThrowWithMessage)
    Win32_BuildPlaceMessage(&message, text, file, line);
    framework::ThrowWithMessage(
        &message, kHResultBytes,
        [&](void* block) {
            return S3RE_CALL(0x00613220, Win32_CHResult_Construct)(static_cast<s3re::game::framework::CHResult*>(block), nullptr, &message, hr,
                                                                                     location, 1);
        },
        throw_info::kCHResultPointer);
}

}  // namespace

S3RE_HOOK(0x00610de0, Win32_ThrowWin32Error, decltype(&Win32_ThrowWin32Error),
          Original_Win32_ThrowWin32Error, Win32_ThrowWin32Error);

// Purpose: the framework's check of a Windows call: throws CHResult with the
// GetLastError code (as an HRESULT) and the place of the call.
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const String* location) {
    const std::uint32_t hr = error == 0 ? 0 : (error & kWin32CodeMask) | kWin32ErrorBase;
    ThrowHResultObject(text, file, line, hr, location);
}

S3RE_HOOK(0x00611050, Win32_ThrowHResult, decltype(&Win32_ThrowHResult), Original_Win32_ThrowHResult, Win32_ThrowHResult);

// Purpose: the same for a call that returns an HRESULT itself.
void __fastcall Win32_ThrowHResult(const char* text, const char* file, std::int32_t line, std::uint32_t hr,
                                   const String* location) {
    ThrowHResultObject(text, file, line, hr, location);
}

// ---------------------------------------------------------------------------
// CTimeout
// ---------------------------------------------------------------------------

S3RE_HOOK(0x00615120, Win32_CTimeout_Construct, decltype(&Win32_CTimeout_Construct), Original_Win32_CTimeout_Construct,
          Win32_CTimeout_Construct);

// Purpose: constructor of the exception thrown when a wait for a thread or
// event takes too long.
framework::CTimeout* __fastcall Win32_CTimeout_Construct(framework::CTimeout* self, void* edx, const String* msg, std::uint32_t mostDerived) {
    return Win32_CTimeout_ConstructPart(self, S3RE_PART_EDX(edx) msg, mostDerived);
}

framework::CTimeout::CTimeout(const String* text)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCTimeout)), CRunTimeError(text) {
    S3RE_PART_FUNCTION(Win32_CTimeout_ConstructPart, 16);
    S3RE_ORIGINAL_VTABLE(this, kCTimeout);
}

using ThrowPlaceFn = decltype(&Win32_ThrowTimeout);
S3RE_HOOK(0x00610ba0, Win32_ThrowTimeout, ThrowPlaceFn, Original_Win32_ThrowTimeout, Win32_ThrowTimeout);

// Purpose: throws CTimeout with the place of the wait that timed out.
void __fastcall Win32_ThrowTimeout(const char* text, const char* file, std::int32_t line) {
    String message;  // destroyed while the exception unwinds
    Win32_BuildPlaceMessage(&message, text, file, line);
    framework::ThrowWithMessage(
        &message, kTimeoutBytes,
        [&](void* block) {
            return S3RE_CALL(0x00615120, Win32_CTimeout_Construct)(static_cast<framework::CTimeout*>(block), nullptr, &message, 1);
        },
        throw_info::kCTimeoutPointer);
}

// ---------------------------------------------------------------------------
// CMMException, CMCIException
// ---------------------------------------------------------------------------

S3RE_HOOK(0x00613a40, Win32_CMMException_Construct, decltype(&Win32_CMMException_Construct), Original_Win32_CMMException_Construct,
          Win32_CMMException_Construct);

// Purpose: constructor of the exception for a failed multimedia (winmm)
// timer call.
framework::CMMException* __fastcall Win32_CMMException_Construct(framework::CMMException* self, void* edx, const String* msg, std::uint32_t code, std::uint32_t mostDerived) {
    return Win32_CMMException_ConstructPart(self, S3RE_PART_EDX(edx) msg, code, mostDerived);
}

framework::CMMException::CMMException(const String* text, std::uint32_t code_)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCMMException)), CRunTimeError(text), code(code_) {
    S3RE_PART_FUNCTION(Win32_CMMException_ConstructPart, 20);
    S3RE_ORIGINAL_VTABLE(this, kCMMException);
    framework::DropDescription(this, S3RE_CALL(0x00613cd0, Win32_CMMException_Describe));
}

S3RE_HOOK(0x00613cd0, Win32_CMMException_Describe, decltype(&Win32_CMMException_Describe), Original_Win32_CMMException_Describe,
          Win32_CMMException_Describe);

// Purpose: the text of a multimedia error: "Multimedia Error #<code> at
// <where>".
String* __fastcall Win32_CMMException_Describe(framework::CMMException* self, void* /*edx*/, String* result) {
    return self->CMMException::Describe(result);
}

String* framework::CMMException::Describe(String* result) {
    const std::uint8_t allocator = 0;
    String at;
    framework::MakeEmpty(&at, allocator);
    framework::AssignThroughConstructors(&at, texts::kSpaceAt.c_str(), &allocator);
    String head;
    framework::MakeEmpty(&head, allocator);
    framework::AssignThroughConstructors(&head, texts::kMultimediaError.c_str(), &allocator);
    char digits[16];
    String withNumber, withAt, whole;
    msvc6::String_ConcatChars(&withNumber, &head, Number(code, digits));
    msvc6::String_ConcatString(&withAt, &withNumber, &at);
    msvc6::String_ConcatString(&whole, &withAt, &message);
    msvc6::String_FromSubstr(result, nullptr, &whole, 0, 0xFFFFFFFFu, &allocator);
    String* const destroyed[] = {&whole, &withAt, &withNumber, &head, &at};
    for (String* s : destroyed) {
        framework::CallEraseAndFree(s);
    }
    return result;
}

S3RE_HOOK(0x006112a0, Win32_ThrowMMError, decltype(&Win32_ThrowMMError), Original_Win32_ThrowMMError, Win32_ThrowMMError);

// Purpose: throws CMMException for a failed multimedia timer call.
void __fastcall Win32_ThrowMMError(const char* text, const char* file, std::int32_t line, std::uint32_t code) {
    String message;  // destroyed while the exception unwinds
    Win32_BuildPlaceMessage(&message, text, file, line);
    framework::ThrowWithMessage(
        &message, kCodeExceptionBytes,
        [&](void* block) {
            return S3RE_CALL(0x00613a40, Win32_CMMException_Construct)(static_cast<framework::CMMException*>(block), nullptr, &message, code,
                                                                                      1);
        },
        throw_info::kCMMExceptionPointer);
}

S3RE_HOOK(0x00613fc0, Win32_CMCIException_Construct, decltype(&Win32_CMCIException_Construct), Original_Win32_CMCIException_Construct,
          Win32_CMCIException_Construct);

// Purpose: constructor of the exception for a failed MCI command (the CD
// music).
framework::CMCIException* __fastcall Win32_CMCIException_Construct(framework::CMCIException* self, void* edx, const String* msg, std::uint32_t code, std::uint32_t mostDerived) {
    return Win32_CMCIException_ConstructPart(self, S3RE_PART_EDX(edx) msg, code, mostDerived);
}

framework::CMCIException::CMCIException(const String* text, std::uint32_t code_)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCMCIException)), CRunTimeError(text), code(code_) {
    S3RE_PART_FUNCTION(Win32_CMCIException_ConstructPart, 20);
    S3RE_ORIGINAL_VTABLE(this, kCMCIException);
    framework::DropDescription(this, S3RE_CALL(0x00614250, Win32_CMCIException_Describe));
}

S3RE_HOOK(0x00614250, Win32_CMCIException_Describe, decltype(&Win32_CMCIException_Describe), Original_Win32_CMCIException_Describe,
          Win32_CMCIException_Describe);

// Purpose: the text of an MCI error: "MCI Error #<code> (<MCI's message>)
// at <where>".
String* __fastcall Win32_CMCIException_Describe(framework::CMCIException* self, void* /*edx*/, String* result) {
    return self->CMCIException::Describe(result);
}

String* framework::CMCIException::Describe(String* result) {
    char mciText[kMciTextBytes] = {};
    const std::uint16_t start = g_emptyTextWord;
    mciText[0] = static_cast<char>(start & 0xFF);
    mciText[1] = static_cast<char>(start >> 8);
    g_importMciGetErrorStringA.get()(code, mciText, kMciTextBytes);  // result not checked
    const std::uint8_t allocator = 0;
    String closeAt;
    framework::MakeEmpty(&closeAt, allocator);
    framework::AssignThroughConstructors(&closeAt, texts::kCloseParenthesisAt.c_str(), &allocator);
    String open;
    framework::ConstructFromText(&open, texts::kOpenParenthesis.c_str(), &allocator);
    String head;
    framework::ConstructFromText(&head, texts::kMciError.c_str(), &allocator);
    char digits[16];
    String withNumber, withOpen, withText, withClose, whole;
    msvc6::String_ConcatChars(&withNumber, &head, Number(code, digits));
    msvc6::String_ConcatString(&withOpen, &withNumber, &open);
    msvc6::String_ConcatChars(&withText, &withOpen, mciText);
    msvc6::String_ConcatString(&withClose, &withText, &closeAt);
    msvc6::String_ConcatString(&whole, &withClose, &message);
    msvc6::String_FromSubstr(result, nullptr, &whole, 0, 0xFFFFFFFFu, &allocator);
    framework::CallEraseAndFree(&whole);
    String* const destroyed[] = {&withClose, &withText, &withOpen, &withNumber, &head, &open, &closeAt};
    for (String* s : destroyed) {
        msvc6::String_Destroy(s, nullptr);
    }
    return result;
}

S3RE_HOOK(0x006114f0, Win32_ThrowMCIError, decltype(&Win32_ThrowMCIError), Original_Win32_ThrowMCIError, Win32_ThrowMCIError);

// Purpose: throws CMCIException for a failed MCI command of the CD music.
void __fastcall Win32_ThrowMCIError(const char* text, const char* file, std::int32_t line, std::uint32_t code) {
    const std::uint8_t allocator = 0;  // the original's are uninitialized
    String message;                    // destroyed while the exception unwinds
    framework::MakeEmpty(&message, allocator);
    if (text != nullptr) {
        framework::AssignThroughConstructors(&message, text, &allocator);
    }
    char digits[16];
    const char* const number = S3RE_CALL(kItoa, msvc6::Crt_itoa)(line, digits, kDecimal);
    String lineNumber, lineText, fileName, fileText;
    msvc6::String_Default(&lineNumber, nullptr, &allocator);
    if (number != nullptr) {
        framework::AssignThroughConstructors(&lineNumber, number, &allocator);
    }
    framework::ConstructFromText(&lineText, texts::kCommaLine.c_str(), &allocator);
    msvc6::String_Default(&fileName, nullptr, &allocator);
    if (file != nullptr) {
        framework::AssignThroughConstructors(&fileName, file, &allocator);
    }
    framework::ConstructFromText(&fileText, texts::kCommaFile.c_str(), &allocator);
    String withFileText, withFile, withLineText, whole;
    msvc6::String_ConcatString(&withFileText, &message, &fileText);
    msvc6::String_ConcatString(&withFile, &withFileText, &fileName);
    msvc6::String_ConcatString(&withLineText, &withFile, &lineText);
    msvc6::String_ConcatString(&whole, &withLineText, &lineNumber);
    msvc6::String_AssignSubstr(&message, nullptr, &whole, 0, msvc6::detail::Npos());
    String* const destroyed[] = {&whole,     &withLineText, &withFile,   &withFileText,
                                 &fileText, &fileName,     &lineText, &lineNumber};
    for (String* s : destroyed) {
        msvc6::String_Destroy(s, nullptr);
    }
    framework::ThrowWithMessage(
        &message, kCodeExceptionBytes,
        [&](void* block) {
            return S3RE_CALL(0x00613fc0, Win32_CMCIException_Construct)(static_cast<framework::CMCIException*>(block), nullptr, &message, code,
                                                                                       1);
        },
        throw_info::kCMCIExceptionPointer);
}

// ---------------------------------------------------------------------------
// The destructors of the exceptions without members of their own: ~CException
// frees the message
// ---------------------------------------------------------------------------

S3RE_HOOK(0x00610830, Win32_CException_Destroy,decltype(&Win32_CException_Destroy),
          Original_Win32_CException_Destroy, Win32_CException_Destroy);

// Purpose: destructor of the framework's base exception (frees its message).
void __fastcall Win32_CException_Destroy(s3re::game::framework::CException* self, void* /*edx*/) {
    self->CException::~CException();
}

framework::CException::~CException() noexcept(false) {
    framework::DestroyMember(&message);
}

S3RE_HOOK(0x005b93c0, Win32_CRunTimeError_Destroy,decltype(&Win32_CRunTimeError_Destroy),
          Original_Win32_CRunTimeError_Destroy, Win32_CRunTimeError_Destroy);

// Purpose: destructor of the run-time error (frees its message).
void __fastcall Win32_CRunTimeError_Destroy(s3re::game::framework::CRunTimeError* self, void* /*edx*/) {
    self->CRunTimeError::~CRunTimeError();
}

S3RE_HOOK(0x00612790, Win32_COutOfMemory_Destroy,decltype(&Win32_COutOfMemory_Destroy),
          Original_Win32_COutOfMemory_Destroy, Win32_COutOfMemory_Destroy);

// Purpose: destructor of the out-of-memory exception (frees its message).
void __fastcall Win32_COutOfMemory_Destroy(s3re::game::framework::COutOfMemory* self, void* /*edx*/) {
    self->COutOfMemory::~COutOfMemory();
}

S3RE_HOOK(0x00612c80, Win32_CProgrammingError_Destroy,decltype(&Win32_CProgrammingError_Destroy),
          Original_Win32_CProgrammingError_Destroy, Win32_CProgrammingError_Destroy);

// Purpose: destructor of the programming-error exception (frees its message).
void __fastcall Win32_CProgrammingError_Destroy(s3re::game::framework::CProgrammingError* self, void* /*edx*/) {
    self->CProgrammingError::~CProgrammingError();
}

S3RE_HOOK(0x00612d80, Win32_CAssertmentFailed_Destroy,decltype(&Win32_CAssertmentFailed_Destroy),
          Original_Win32_CAssertmentFailed_Destroy, Win32_CAssertmentFailed_Destroy);

// Purpose: destructor of the failed-assertion exception (frees its message).
void __fastcall Win32_CAssertmentFailed_Destroy(s3re::game::framework::CAssertmentFailed* self, void* /*edx*/) {
    self->CAssertmentFailed::~CAssertmentFailed();
}

S3RE_HOOK(0x00615170, Win32_CTimeout_Destroy,decltype(&Win32_CTimeout_Destroy),
          Original_Win32_CTimeout_Destroy, Win32_CTimeout_Destroy);

// Purpose: destructor of the timeout exception (frees its message).
void __fastcall Win32_CTimeout_Destroy(s3re::game::framework::CTimeout* self, void* /*edx*/) {
    self->CTimeout::~CTimeout();
}

S3RE_HOOK(0x00613bd0, Win32_CMMException_Destroy, decltype(&Win32_CMMException_Destroy),
          Original_Win32_CMMException_Destroy, Win32_CMMException_Destroy);

// Purpose: destructor of the multimedia-error exception (frees its message).
void __fastcall Win32_CMMException_Destroy(s3re::game::framework::CMMException* self, void* /*edx*/) {
    self->CMMException::~CMMException();
}

S3RE_HOOK(0x0060e490, Win32_CStructuredException_Destroy,decltype(&Win32_CStructuredException_Destroy),
          Original_Win32_CStructuredException_Destroy, Win32_CStructuredException_Destroy);

// Purpose: destructor of the structured (Windows) exception (frees its message).
void __fastcall Win32_CStructuredException_Destroy(s3re::game::framework::CStructuredException* self, void* /*edx*/) {
    self->CStructuredException::~CStructuredException();
}

S3RE_HOOK(0x005b94c0, DirectX_CDirectInputException_Destroy,decltype(&DirectX_CDirectInputException_Destroy),
          Original_DirectX_CDirectInputException_Destroy, DirectX_CDirectInputException_Destroy);

// Purpose: destructor of the DirectInput exception (frees its message).
void __fastcall DirectX_CDirectInputException_Destroy(s3re::game::framework::CDirectInputException* self, void* /*edx*/) {
    self->CDirectInputException::~CDirectInputException();
}

S3RE_HOOK(0x005be3e0, DirectX_CDirectDrawException_Destroy, decltype(&DirectX_CDirectDrawException_Destroy),
          Original_DirectX_CDirectDrawException_Destroy, DirectX_CDirectDrawException_Destroy);

// Purpose: destructor of the DirectDraw exception (frees its message).
void __fastcall DirectX_CDirectDrawException_Destroy(s3re::game::framework::CDirectDrawException* self, void* /*edx*/) {
    self->CDirectDrawException::~CDirectDrawException();
}

S3RE_HOOK(0x005c0010, DirectX_CDirectPlayException_Destroy, decltype(&DirectX_CDirectPlayException_Destroy),
          Original_DirectX_CDirectPlayException_Destroy, DirectX_CDirectPlayException_Destroy);

// Purpose: destructor of the DirectPlay exception (frees its message).
void __fastcall DirectX_CDirectPlayException_Destroy(s3re::game::framework::CDirectPlayException* self, void* /*edx*/) {
    self->CDirectPlayException::~CDirectPlayException();
}

S3RE_HOOK(0x00600400, Lobby_CDataError_Destroy,decltype(&Lobby_CDataError_Destroy),
          Original_Lobby_CDataError_Destroy, Lobby_CDataError_Destroy);

// Purpose: destructor of the data-error exception (malformed data files;
// frees its message).
void __fastcall Lobby_CDataError_Destroy(s3re::game::lobby::CDataError* self, void* /*edx*/) {
    self->CDataError::~CDataError();
}

S3RE_HOOK(0x00600770, Lobby_CSyncError_Destroy,decltype(&Lobby_CSyncError_Destroy),
          Original_Lobby_CSyncError_Destroy, Lobby_CSyncError_Destroy);

// Purpose: destructor of the lobby's sync-error exception (frees its
// message).
void __fastcall Lobby_CSyncError_Destroy(s3re::game::lobby::CSyncError* self, void* /*edx*/) {
    self->CSyncError::~CSyncError();
}

S3RE_HOOK(0x00600ae0, Lobby_CReparseError_Destroy,decltype(&Lobby_CReparseError_Destroy),
          Original_Lobby_CReparseError_Destroy, Lobby_CReparseError_Destroy);

// Purpose: destructor of the lobby's "reparse the message" exception
// (frees its message).
void __fastcall Lobby_CReparseError_Destroy(s3re::game::lobby::CReparseError* self, void* /*edx*/) {
    self->CReparseError::~CReparseError();
}

}  // namespace s3re::game
