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
//   erased (inlined) and freed.
// Win32::COutOfMemory::Describe (0x00612890): only the text "Not enough
//   memory! Please check/increase your virtual memory settings and disk
//   space!" (0x7a46ac), built the same way, no message.
// Win32::CFileNotFound::Describe (0x006121f0): "File " + name + " not
//   found!": both texts through constructed temporaries (0x407a50,
//   0x4078a0) into strings made empty first (" not found!" first), the two
//   sums with operator+, the result made empty and assigned (length -1),
//   then the sums, "File " and " not found!" erased (0x407b10) and freed.
// Win32::CFileNotFound::CFileNotFound (0x00611db0): (const char* name,
//   mostDerived) ret 8: if mostDerived, +4 = 0x65d8ac; a message "" (0x7a7868,
//   through two temporaries) for CRunTimeError(message, 0) (0x614c60), the
//   message erased (0x407b10) and freed; +0x18 made empty, and with a name:
//   string(name) through _Tidy + assign and string(that, 0, -1) assigned to
//   it; +0 = 0x65d8a4; then Describe (called directly) into a temporary that
//   is split, erased and freed (the leftover of a removed log call). EAX = this.
// Win32::CFileNotFound::~CFileNotFound (0x00612060): the name (+0x18) and
//   the message (+8) split, erased and freed (both inlined), then ~CObject
//   (0x610330). Callers ignore EAX.

#include "game/framework/exceptions.h"
#include "game/framework/thread_layout.h"
#include "game/strings.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "msvc6/virtual_class.h"
#include "game/net/lobby_errors_layout.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using framework::CException;
using framework::CFileNotFound;

}  // namespace

// The constructors under their second names, with the most-derived flag
S3RE_METHOD(0x006121f0, framework::CFileNotFound::Describe);
S3RE_METHOD(0x00611db0, framework::CFileNotFound::CFileNotFound);

std::string framework::CException::Describe() { return texts::kUnspecifiedExceptionAt.c_str() + message; }

std::string framework::CRunTimeError::Describe() { return texts::kRunTimeErrorAt.c_str() + message; }

std::string framework::CProgrammingError::Describe() { return texts::kProgrammingErrorAt.c_str() + message; }

std::string framework::CTimeout::Describe() { return texts::kTimeoutAt.c_str() + message; }

std::string framework::CAppNotActiveException::Describe() { return texts::kAppNotActiveAt.c_str() + message; }

std::string lobby::CDataError::Describe() { return texts::kDataErrorAt.c_str() + message; }

std::string lobby::CSyncError::Describe() { return texts::kSyncErrorAt.c_str() + message; }

std::string lobby::CReparseError::Describe() { return texts::kReparseErrorAt.c_str() + message; }

std::string framework::COutOfMemory::Describe() { return texts::kNotEnoughMemory.c_str(); }

// Purpose: the error report's text for a missing file: "File <name> not
// found!".
std::string framework::CFileNotFound::Describe() {
    return texts::kFileTextHead.c_str() + name + texts::kNotFound.c_str();
}

// Purpose: constructor of the exception thrown when a file can't be opened
// (keeps the file name for the report).
framework::CFileNotFound::CFileNotFound(const char* fileName) : CRunTimeError(texts::kEmpty.c_str()) {
    if (fileName != nullptr) {
        name = fileName;
    }
}

framework::CFileNotFound::~CFileNotFound() noexcept(false) {}

}  // namespace s3re::game
