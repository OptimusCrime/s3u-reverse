// The framework's exceptions with a message, and the lobby's errors for malformed data.

#include "game/framework/win32_exceptions.h"
#include "game/framework/exceptions.h"
#include "game/net/lobby_errors_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "msvc6/format.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "msvc6/virtual_class.h"
#include "system/compiler.h"

#include <cstdarg>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::size_t kFormatBufferBytes = 4096;  // the original's frame buffer (about 0xff8 bytes)

using framework::CException;

}  // namespace

void Lobby_ThrowDataError(const std::string* text, const std::string* file, std::int32_t line);
void Lobby_ThrowDataErrorFormatted(const std::string* text, const std::string* file, std::int32_t line,
                                   const char* format, ...);
void Lobby_ThrowSyncError(const std::string* text, const std::string* file, std::int32_t line);

framework::CException::CException(const std::string& text) : CObject(), message(text) {}

framework::CRunTimeError::CRunTimeError(const std::string& text) : CException(text) {}

lobby::CDataError::CDataError(const std::string& text) : CRunTimeError(text) {}

lobby::CSyncError::CSyncError(const std::string& text) : CRunTimeError(text) {}

S3RE_METHOD(0x00600a90, lobby::CReparseError::CReparseError);

// Constructor of the lobby's "message should be reparsed" exception.
lobby::CReparseError::CReparseError(const std::string& text) : CRunTimeError(text) {}

namespace {

// text + ", file " + file + ", line " + line.
std::string PlaceMessage(const std::string& text, const std::string& file, std::int32_t line) {
    return text + texts::kCommaFile.c_str() + file + texts::kCommaLine.c_str() + std::to_string(line);
}

// Both throwers: a new Exception with the place in its message.
template <class Exception>
[[noreturn]] void ThrowWithLocation(const std::string* text, const std::string* file, std::int32_t line) {
    throw new Exception(PlaceMessage(*text, *file, line));
}

}  // namespace

S3RE_FUNCTION(0x005ffcc0, Lobby_ThrowDataError);

// Throws the lobby's data error with a message naming the source file and line (an assertion for malformed data or
// messages).
void Lobby_ThrowDataError(const std::string* text, const std::string* file, std::int32_t line) {
    ThrowWithLocation<lobby::CDataError>(text, file, line);
}

S3RE_FUNCTION(0x00600170, Lobby_ThrowSyncError);

// Throws the lobby's sync error with a message naming the source file and line (lobby data that is invalid or out of
// sync).
void Lobby_ThrowSyncError(const std::string* text, const std::string* file, std::int32_t line) {
    ThrowWithLocation<lobby::CSyncError>(text, file, line);
}

S3RE_FUNCTION(0x005fff00, Lobby_ThrowDataErrorFormatted);

// Throws the lobby's data error after logging a printf-style description (the lobby message parser's checks of message
// fields).
void Lobby_ThrowDataErrorFormatted(const std::string* text, const std::string* file, std::int32_t line,
                                   const char* format, ...) {
    char buffer[kFormatBufferBytes];
    va_list arguments;
    va_start(arguments, format);
    msvc6::FormatText(buffer, format, arguments);
    va_end(arguments);
    DebugLog(buffer);
    ThrowWithLocation<lobby::CDataError>(text, file, line);
}

}  // namespace s3re::game
