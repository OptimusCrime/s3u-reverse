// The text functions of the framework's exception classes (vtable slot 1,
// Win32\Classes.cpp and DirectX\Gamebase.cpp; RTTI names) and the
// Win32::CFileNotFound exception (framework-r11). The error report shows
// these texts when an exception reaches the top of a thread.
//
// Layouts: framework_layout.h (CException: +0 vtable, +4 virtual-base
// pointer, +8 message). CFileNotFound (0x28 bytes): a CRunTimeError with
// +0x18 the file name (std::string).
//
// "<text>" + message, one shape compiled eight times ((string* result) ret
// 4; EAX = result):
//   Win32::CException::Describe (0x00611b90): "Unspecified exception
//     occured at " (0x7a4618).
//   Win32::CRunTimeError::Describe (0x00614c90): "CRunTimeError Runtime
//     Error! at: " (0x7a4990).
//   Win32::CProgrammingError::Describe (0x00614f00): "CProgrammingError A
//     programming error occurred at: " (0x7a49b4).
//   Win32::CTimeout::Describe (0x00615270): "CTimeout Timeout elapsed at: "
//     (0x7a4a08).
//   DirectX::CAppNotActiveException::GetDescription (0x005b89e0):
//     "CAppNotActiveException Application is not active at: " (0x79e730).
//   Lobby::priv::CDataError::Describe (0x00600500): "CDataError Data not
//     valid at: " (0x7a33f4).
//   Lobby::priv::CSyncError::Describe (0x00600870): "CSyncError Data not
//     valid or not synced at: " (0x7a343c).
//   Lobby::priv::CReparseError::Describe (0x00600be0): "CReparseError
//     Message should be reparsed at: " (0x7a3498).
//   The head string is built with _Tidy + assign through two temporaries,
//   head + message with operator+ (0x4077f0), the result constructed empty
//   and assigned that (0x401d60, length -1), then the sum and the head are
//   erased (inlined) and freed. Every allocator byte, the result's too, is
//   the low byte of the result pointer (the argument's stack slot).
// Win32::COutOfMemory::Describe (0x00612890): only the text "Not enough
//   memory! Please check/increase your virtual memory settings and disk
//   space!" (0x7a46ac), built the same way, no message.
// Win32::CFileNotFound::Describe (0x006121f0): "File " + name + " not
//   found!": both texts through constructed temporaries (0x407a50,
//   0x4078a0) into strings made empty first (" not found!" first), the two
//   sums with operator+, the result made empty and assigned (length -1),
//   then the sums, "File " and " not found!" erased (0x407b10) and freed.
//   The allocator bytes are uninitialized stack bytes (ours 0; the result's
//   is never read, MSVC 6.0's allocator is an empty class).
// Win32::CFileNotFound::CFileNotFound (0x00611db0): (const char* name,
//   mostDerived) ret 8: if mostDerived, +4 = 0x65d8ac; a message "" (0x7a7868,
//   through two temporaries) for CRunTimeError(message, 0) (0x614c60), the
//   message erased (0x407b10) and freed; +0x18 made empty, and with a name:
//   string(name) through _Tidy + assign and string(that, 0, -1) assigned to
//   it; +0 = 0x65d8a4; then Describe (called directly) into a temporary that
//   is split, erased and freed (the leftover of a removed log call). All
//   allocator bytes are the low byte of mostDerived. EAX = this.
// Win32::CFileNotFound::~CFileNotFound (0x00612060): the name (+0x18) and
//   the message (+8) split, erased and freed (both inlined), then ~CObject
//   (0x610330). Callers ignore EAX.

#include "game/framework/thread_layout.h"
#include "game/framework/exception_strings.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "game/call.h"
#include "msvc6/virtual_base.h"
#include "game/net/lobby_errors_layout.h"
#include "msvc6/allocator_byte.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using framework::CException;
using framework::CFileNotFound;
using msvc6::String;

constexpr std::uintptr_t kFileNotFoundDescribe = 0x006121f0;
constexpr std::uint32_t kWhole = 0xFFFFFFFFu;  // the length -1 the original pushes (not the npos member)

// *result = text (+ message): the shape of the five Describe functions and
// COutOfMemory's.
String* DescribeAs(const CException* self, String* result, const char* text, bool withMessage) {
    const std::uint8_t allocator = msvc6::AllocatorByteFrom(result);  // the original reads it from the argument's slot
    String head;
    framework::MakeEmpty(&head, allocator);
    framework::AssignThroughAssigns(&head, text, allocator);
    if (!withMessage) {
        framework::MakeEmpty(result, allocator);
        msvc6::String_AssignSubstr(result, nullptr, &head, 0, kWhole);
        framework::EraseAndFree(&head);
        return result;
    }
    String sum;
    msvc6::String_ConcatString(&sum, &head, &self->message);
    framework::MakeEmpty(result, allocator);
    msvc6::String_AssignSubstr(result, nullptr, &sum, 0, kWhole);
    framework::EraseAndFree(&sum);
    framework::EraseAndFree(&head);
    return result;
}

}  // namespace

String* __fastcall Win32_CException_Describe(s3re::game::framework::CException* self, void* edx, String* result);
String* __fastcall Win32_CRunTimeError_Describe(s3re::game::framework::CRunTimeError* self, void* edx, String* result);
String* __fastcall Win32_CProgrammingError_Describe(s3re::game::framework::CProgrammingError* self, void* edx, String* result);
String* __fastcall Win32_CTimeout_Describe(s3re::game::framework::CTimeout* self, void* edx, String* result);
String* __fastcall DirectX_CAppNotActiveException_GetDescription(s3re::game::framework::CAppNotActiveException* self, void* edx, String* result);
String* __fastcall Lobby_CDataError_Describe(s3re::game::lobby::CDataError* self, void* edx, String* result);
String* __fastcall Lobby_CSyncError_Describe(s3re::game::lobby::CSyncError* self, void* edx, String* result);
String* __fastcall Lobby_CReparseError_Describe(s3re::game::lobby::CReparseError* self, void* edx, String* result);
String* __fastcall Win32_COutOfMemory_Describe(s3re::game::framework::COutOfMemory* self, void* edx, String* result);
String* __fastcall Win32_CFileNotFound_Describe(s3re::game::framework::CFileNotFound* self, void* edx, String* result);
s3re::game::framework::CFileNotFound* __fastcall Win32_CFileNotFound_Construct(s3re::game::framework::CFileNotFound* self, void* edx, const char* name, std::uint32_t mostDerived);
void __fastcall Win32_CFileNotFound_Destroy(s3re::game::framework::CFileNotFound* self, void* edx);

// The constructors under their second names, with the most-derived flag
// (S3RE_PART_FUNCTION).
extern "C" {
S3RE_CONSTRUCT_PART(framework::CFileNotFound, Win32_CFileNotFound_ConstructPart, const char* name,
                    std::uint32_t mostDerived);
}

S3RE_HOOK(0x00611b90, Win32_CException_Describe, decltype(&Win32_CException_Describe), Original_Win32_CException_Describe,
          Win32_CException_Describe);
S3RE_HOOK(0x00614c90, Win32_CRunTimeError_Describe, decltype(&Win32_CRunTimeError_Describe), Original_Win32_CRunTimeError_Describe,
          Win32_CRunTimeError_Describe);
S3RE_HOOK(0x00614f00, Win32_CProgrammingError_Describe, decltype(&Win32_CProgrammingError_Describe),
          Original_Win32_CProgrammingError_Describe, Win32_CProgrammingError_Describe);
S3RE_HOOK(0x00615270, Win32_CTimeout_Describe, decltype(&Win32_CTimeout_Describe), Original_Win32_CTimeout_Describe,
          Win32_CTimeout_Describe);
S3RE_HOOK(0x005b89e0, DirectX_CAppNotActiveException_GetDescription, decltype(&DirectX_CAppNotActiveException_GetDescription),
          Original_DirectX_CAppNotActiveException_GetDescription, DirectX_CAppNotActiveException_GetDescription);
S3RE_HOOK(0x00600500, Lobby_CDataError_Describe, decltype(&Lobby_CDataError_Describe), Original_Lobby_CDataError_Describe,
          Lobby_CDataError_Describe);
S3RE_HOOK(0x00600870, Lobby_CSyncError_Describe, decltype(&Lobby_CSyncError_Describe), Original_Lobby_CSyncError_Describe,
          Lobby_CSyncError_Describe);
S3RE_HOOK(0x00600be0, Lobby_CReparseError_Describe, decltype(&Lobby_CReparseError_Describe), Original_Lobby_CReparseError_Describe,
          Lobby_CReparseError_Describe);
S3RE_HOOK(0x00612890, Win32_COutOfMemory_Describe, decltype(&Win32_COutOfMemory_Describe), Original_Win32_COutOfMemory_Describe,
          Win32_COutOfMemory_Describe);
S3RE_HOOK(0x006121f0, Win32_CFileNotFound_Describe, decltype(&Win32_CFileNotFound_Describe), Original_Win32_CFileNotFound_Describe,
          Win32_CFileNotFound_Describe);
using FileNotFoundCtorFn = decltype(&Win32_CFileNotFound_Construct);
S3RE_HOOK(0x00611db0, Win32_CFileNotFound_Construct, FileNotFoundCtorFn, Original_Win32_CFileNotFound_Construct,
          Win32_CFileNotFound_Construct);
S3RE_HOOK(0x00612060, Win32_CFileNotFound_Destroy, decltype(&Win32_CFileNotFound_Destroy), Original_Win32_CFileNotFound_Destroy,
          Win32_CFileNotFound_Destroy);

// Purpose: the error report's text for an exception of the framework's base
// class: "Unspecified exception occured at " and the message.
String* __fastcall Win32_CException_Describe(framework::CException* self, void* /*edx*/, String* result) {
    return self->CException::Describe(result);
}

String* framework::CException::Describe(String* result) {
    return DescribeAs(this, result, texts::kUnspecifiedExceptionAt.c_str(), true);
}

// Purpose: the error report's text for a run-time error.
String* __fastcall Win32_CRunTimeError_Describe(framework::CRunTimeError* self, void* /*edx*/, String* result) {
    return self->CRunTimeError::Describe(result);
}

String* framework::CRunTimeError::Describe(String* result) {
    return DescribeAs(this, result, texts::kRunTimeErrorAt.c_str(), true);
}

// Purpose: the error report's text for a programming error.
String* __fastcall Win32_CProgrammingError_Describe(framework::CProgrammingError* self, void* /*edx*/, String* result) {
    return self->CProgrammingError::Describe(result);
}

String* framework::CProgrammingError::Describe(String* result) {
    return DescribeAs(this, result, texts::kProgrammingErrorAt.c_str(), true);
}

// Purpose: the error report's text for an elapsed wait (CTimeout).
String* __fastcall Win32_CTimeout_Describe(framework::CTimeout* self, void* /*edx*/, String* result) {
    return self->CTimeout::Describe(result);
}

String* framework::CTimeout::Describe(String* result) {
    return DescribeAs(this, result, texts::kTimeoutAt.c_str(), true);
}

// Purpose: the error report's text for "the application is not active"
// (thrown by the drawing code while the game is in the background).
String* __fastcall DirectX_CAppNotActiveException_GetDescription(framework::CAppNotActiveException* self, void* /*edx*/, String* result) {
    return self->CAppNotActiveException::Describe(result);
}

String* framework::CAppNotActiveException::Describe(String* result) {
    return DescribeAs(this, result, texts::kAppNotActiveAt.c_str(), true);
}

// Purpose: the error report's text for the lobby's data error (malformed
// data files or messages).
String* __fastcall Lobby_CDataError_Describe(lobby::CDataError* self, void* /*edx*/, String* result) {
    return self->CDataError::Describe(result);
}

String* lobby::CDataError::Describe(String* result) {
    return DescribeAs(this, result, texts::kDataErrorAt.c_str(), true);
}

// Purpose: the error report's text for the lobby's sync error.
String* __fastcall Lobby_CSyncError_Describe(lobby::CSyncError* self, void* /*edx*/, String* result) {
    return self->CSyncError::Describe(result);
}

String* lobby::CSyncError::Describe(String* result) {
    return DescribeAs(this, result, texts::kSyncErrorAt.c_str(), true);
}

// Purpose: the error report's text for the lobby's "message should be
// reparsed" exception.
String* __fastcall Lobby_CReparseError_Describe(lobby::CReparseError* self, void* /*edx*/, String* result) {
    return self->CReparseError::Describe(result);
}

String* lobby::CReparseError::Describe(String* result) {
    return DescribeAs(this, result, texts::kReparseErrorAt.c_str(), true);
}

// Purpose: the error report's text for an out-of-memory error (a fixed
// hint about virtual memory and disk space).
String* __fastcall Win32_COutOfMemory_Describe(framework::COutOfMemory* self, void* /*edx*/, String* result) {
    return self->COutOfMemory::Describe(result);
}

String* framework::COutOfMemory::Describe(String* result) {
    return DescribeAs(this, result, texts::kNotEnoughMemory.c_str(), false);
}

// Purpose: the error report's text for a missing file: "File <name> not
// found!".
String* __fastcall Win32_CFileNotFound_Describe(framework::CFileNotFound* self, void* /*edx*/, String* result) {
    return self->CFileNotFound::Describe(result);
}

String* framework::CFileNotFound::Describe(String* result) {
    const std::uint8_t allocator = 0;  // the original's are uninitialized stack bytes
    String tail;
    framework::MakeEmpty(&tail, allocator);
    framework::AssignThroughConstructors(&tail, texts::kNotFound.c_str(), &allocator);
    String head;
    framework::MakeEmpty(&head, allocator);
    framework::AssignThroughConstructors(&head, texts::kFileTextHead.c_str(), &allocator);
    String withName, whole;
    msvc6::String_ConcatString(&withName, &head, &name);
    msvc6::String_ConcatString(&whole, &withName, &tail);
    framework::MakeEmpty(result, allocator);
    msvc6::String_AssignSubstr(result, nullptr, &whole, 0, kWhole);
    framework::CallEraseAndFree(&whole);
    framework::CallEraseAndFree(&withName);
    framework::CallEraseAndFree(&head);
    framework::CallEraseAndFree(&tail);
    return result;
}

// Purpose: constructor of the exception thrown when a file can't be opened
// (keeps the file name for the report).
framework::CFileNotFound* __fastcall Win32_CFileNotFound_Construct(framework::CFileNotFound* self, void* edx, const char* name, std::uint32_t mostDerived) {
    Win32_CFileNotFound_ConstructPart(self, S3RE_PART_EDX(edx) name, mostDerived);
    self->name.allocator = static_cast<std::uint8_t>(mostDerived);
    return self;
}

framework::CFileNotFound::CFileNotFound(const char* fileName)
    : CTrace(S3RE_ORIGINAL_VBTABLE(this, 4, kCFileNotFound)), CRunTimeError(framework::TextMessage(texts::kEmpty.c_str()).get()) {
    S3RE_PART_FUNCTION(Win32_CFileNotFound_ConstructPart, 16);
    const std::uint8_t allocator = 0;  // (the hooked constructor's is its flag's low byte)
    framework::MakeEmpty(&name, allocator);
    if (fileName != nullptr) {
        String fromName;
        framework::MakeEmpty(&fromName, allocator);
        msvc6::String_AssignChars(&fromName, nullptr, fileName, msvc6::detail::Length(fileName));
        String copy;
        msvc6::String_FromSubstr(&copy, nullptr, &fromName, 0, kWhole, &allocator);
        msvc6::String_AssignSubstr(&name, nullptr, &copy, 0, msvc6::detail::Npos());
        msvc6::String_Tidy(&copy, nullptr, 1);
        msvc6::String_Tidy(&fromName, nullptr, 1);
    }
    S3RE_ORIGINAL_VTABLE(this, kCFileNotFound);
    framework::DropDescription(this, S3RE_CALL(kFileNotFoundDescribe, Win32_CFileNotFound_Describe));
}

// Purpose: destructor of the missing-file exception (frees the file name and
// the message).
void __fastcall Win32_CFileNotFound_Destroy(framework::CFileNotFound* self, void* /*edx*/) {
    self->CFileNotFound::~CFileNotFound();
}

framework::CFileNotFound::~CFileNotFound() noexcept(false) {
    framework::DestroyMember(&name);
}

}  // namespace s3re::game
