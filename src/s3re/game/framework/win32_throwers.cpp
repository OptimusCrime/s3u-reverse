// The framework's exceptions for a failed system call, a time-out, and multimedia and MCI errors, with the functions
// that throw them.

#include "game/framework/win32_errors.h"
#include "game/framework/win32_throwers.h"
#include "game/strings.h"
#include "game/framework/thread_layout.h"
#include "game/framework/win32_api_idioms.h"
#include "game/framework/framework_layout.h"
#include "game/framework/directx_input_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/format.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "msvc6/virtual_class.h"
#include "game/net/lobby_errors_layout.h"
#include "system/media.h"
#include "system/program.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kCodeExceptionBytes = sizeof(framework::CMMException);  // 0x1c, CMCIException's too
static_assert(sizeof(framework::CMCIException) == kCodeExceptionBytes);

// HRESULTs
constexpr std::uint32_t kFacilityMask = 0x1FFF0000;
constexpr std::uint32_t kFacilityWin32 = 7u << 16;     // FACILITY_WIN32 (7) in the facility bits
constexpr std::uint32_t kWin32ErrorBase = 0x80070000;  // HRESULT_FROM_WIN32's high word
constexpr std::uint32_t kWin32CodeMask = 0xFFFF;
// FormatMessageA
constexpr std::uint32_t kFormatFlags = 0x1100;         // FORMAT_MESSAGE_ALLOCATE_BUFFER | FROM_SYSTEM
constexpr std::uint32_t kUserDefaultLanguage = 0x400;  // LANG_USER_DEFAULT
constexpr std::uint32_t kLineEndLength = 2;            // the CR LF FormatMessageA ends its text with

constexpr std::uint32_t kDescribeBufferBytes = 0x1000;  // CHResult::Describe's sprintf buffer
constexpr std::uint32_t kMciTextBytes = 0x400;          // CMCIException::Describe's text buffer

}  // namespace

void Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                           const std::string* location);
void Win32_ThrowHResult(const char* text, const char* file, std::int32_t line, std::uint32_t hr,
                        const std::string* location);
void Win32_ThrowTimeout(const char* text, const char* file, std::int32_t line);
void Win32_ThrowMMError(const char* text, const char* file, std::int32_t line, std::uint32_t code);
void Win32_ThrowMCIError(const char* text, const char* file, std::int32_t line, std::uint32_t code);

// --- CHResult

S3RE_METHOD(0x00613220, framework::CHResult::CHResult);

// Constructor of the exception for a failed Windows call (the error code as an HRESULT, for the game's error report).
framework::CHResult::CHResult(const std::string& text, std::uint32_t code_, const std::string& place)
    : CRunTimeError(text), code(code_), location(place) {}

namespace {

// The system's text without the CR LF at its end.
std::string WithoutLineEnd(const char* text) {
    return text != nullptr ? std::string(text).substr(0, std::strlen(text) - kLineEndLength) : std::string();
}

std::uint32_t FormatSystemMessage(std::uint32_t id, char** text) {
    return ErrorText(kFormatFlags, nullptr, id, kUserDefaultLanguage, framework::AllocatedBufferArgument(text), 0,
                     nullptr);
}

}  // namespace

S3RE_METHOD(0x006134d0, framework::CHResult::Describe);

// The text of a Windows error for the error report: "Windows error #<code> (<the system's message>) occured at
// <where>".
std::string framework::CHResult::Describe() {
    char buffer[kDescribeBufferBytes];
    char* systemText = nullptr;  // uninitialized in the original (see the header)
    if ((code & kFacilityMask) == kFacilityWin32) {
        if (FormatSystemMessage(code & kWin32CodeMask, &systemText) == 0) {
            msvc6::Sprintf(buffer, texts::kWindowsError.c_str(), code, message.c_str());
            return buffer;
        }
    } else {
        FormatSystemMessage(code, &systemText);  // result not checked
    }
    msvc6::Sprintf(buffer, texts::kWindowsErrorText.c_str(), code, WithoutLineEnd(systemText).c_str(), message.c_str());
    FreeSystemMemory(systemText);
    return buffer;
}

framework::CHResult::~CHResult() noexcept(false) = default;

namespace {

void ThrowHResultObject(const char* text, const char* file, std::int32_t line, std::uint32_t hr,
                        const std::string* location) {
    throw new framework::CHResult(Win32_PlaceMessage(text, file, line), hr, *location);
}

}  // namespace

S3RE_FUNCTION(0x00610de0, Win32_ThrowWin32Error);

// The framework's check of a Windows call: throws CHResult with the GetLastError code (as an HRESULT) and the place of
// the call.
void Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                           const std::string* location) {
    const std::uint32_t hr = error == 0 ? 0 : (error & kWin32CodeMask) | kWin32ErrorBase;
    ThrowHResultObject(text, file, line, hr, location);
}

S3RE_FUNCTION(0x00611050, Win32_ThrowHResult);

// The same for a call that returns an HRESULT itself.
void Win32_ThrowHResult(const char* text, const char* file, std::int32_t line, std::uint32_t hr,
                        const std::string* location) {
    ThrowHResultObject(text, file, line, hr, location);
}

// --- CTimeout

S3RE_METHOD(0x00615120, framework::CTimeout::CTimeout);

// Constructor of the exception thrown when a wait for a thread or event takes too long.
framework::CTimeout::CTimeout(const std::string& text) : CRunTimeError(text) {}

S3RE_FUNCTION(0x00610ba0, Win32_ThrowTimeout);

// Throws CTimeout with the place of the wait that timed out.
void Win32_ThrowTimeout(const char* text, const char* file, std::int32_t line) {
    throw new framework::CTimeout(Win32_PlaceMessage(text, file, line));
}

// --- CMMException, CMCIException

S3RE_METHOD(0x00613a40, framework::CMMException::CMMException);

// Constructor of the exception for a failed multimedia (winmm) timer call.
framework::CMMException::CMMException(const std::string& text, std::uint32_t code_)
    : CRunTimeError(text), code(code_) {}

S3RE_METHOD(0x00613cd0, framework::CMMException::Describe);

// The text of a multimedia error: "Multimedia Error #<code> at <where>".
std::string framework::CMMException::Describe() {
    return std::string(texts::kMultimediaError.c_str()) + std::to_string(code) + texts::kSpaceAt.c_str() + message;
}

S3RE_FUNCTION(0x006112a0, Win32_ThrowMMError);

// Throws CMMException for a failed multimedia timer call.
void Win32_ThrowMMError(const char* text, const char* file, std::int32_t line, std::uint32_t code) {
    throw new framework::CMMException(Win32_PlaceMessage(text, file, line), code);
}

S3RE_METHOD(0x00613fc0, framework::CMCIException::CMCIException);

// Constructor of the exception for a failed MCI command (the CD music).
framework::CMCIException::CMCIException(const std::string& text, std::uint32_t code_)
    : CRunTimeError(text), code(code_) {}

S3RE_METHOD(0x00614250, framework::CMCIException::Describe);

// The text of an MCI error: "MCI Error #<code> (<MCI's message>) at <where>".
std::string framework::CMCIException::Describe() {
    char mciText[kMciTextBytes] = {};
    PlayerErrorText(code, mciText, kMciTextBytes);  // result not checked
    return std::string(texts::kMciError.c_str()) + std::to_string(code) + texts::kOpenParenthesis.c_str() + mciText +
           texts::kCloseParenthesisAt.c_str() + message;
}

S3RE_FUNCTION(0x006114f0, Win32_ThrowMCIError);

// Throws CMCIException for a failed MCI command of the CD music.
void Win32_ThrowMCIError(const char* text, const char* file, std::int32_t line, std::uint32_t code) {
    throw new framework::CMCIException(Win32_PlaceMessage(text, file, line), code);
}

framework::CException::~CException() noexcept(false) = default;

S3RE_METHOD(0x00610800, framework::CObject::CObject);

}  // namespace s3re::game
