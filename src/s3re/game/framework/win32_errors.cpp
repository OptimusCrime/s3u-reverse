// The framework's assertion and out-of-memory errors.

#include "game/framework/win32_errors.h"
#include "game/strings.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using framework::CException;

}  // namespace

void Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);
void Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);

framework::CProgrammingError::CProgrammingError(const std::string& text) : CException(text) {}

S3RE_METHOD(0x00612e80, framework::CAssertmentFailed::Describe);

// The text of a failed assertion for the error report: "Assertment failed: <expression>, file <file>, line <line>" and
// a newline.
std::string framework::CAssertmentFailed::Describe() {
    return std::string(texts::kAssertmentFailed.c_str()) + OrEmpty(expression) + texts::kCommaFile.c_str() +
           OrEmpty(file) + texts::kCommaLine.c_str() + std::to_string(line) + texts::kNewline.c_str();
}

S3RE_METHOD(0x00612a20, framework::CAssertmentFailed::CAssertmentFailed);

// Constructor of the exception thrown by a failed assertion in the framework: keeps the expression, source file and
// line for the report.
framework::CAssertmentFailed::CAssertmentFailed(const char* expression_, const char* file_, std::uint32_t line_)
    : CProgrammingError(texts::kEmpty.c_str()), expression(expression_), file(file_), line(line_) {}

S3RE_FUNCTION(0x006119b0, Win32_ThrowAssertmentFailed);

// The framework's assert: throws CAssertmentFailed with the failed expression, source file and line (ends in the game's
// error report).
void Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line) {
    throw new framework::CAssertmentFailed(expression, file, static_cast<std::uint32_t>(line));
}

S3RE_METHOD(0x006124a0, framework::COutOfMemory::COutOfMemory);

// Constructor of the framework's out-of-memory exception (its message names where the allocation failed).
framework::COutOfMemory::COutOfMemory(const std::string& text) : CRunTimeError(text) {}

// The message the throwers build: text + ", file " + file + ", line " + line.
std::string Win32_PlaceMessage(const char* text, const char* file, std::int32_t line) {
    return std::string(OrEmpty(text)) + texts::kCommaFile.c_str() + OrEmpty(file) + texts::kCommaLine.c_str() +
           std::to_string(line);
}

S3RE_FUNCTION(0x00610960, Win32_ThrowOutOfMemory);

// Throws the out-of-memory exception after operator new returned null, with the place (text, source file, line) in its
// message.
void Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line) {
    throw new framework::COutOfMemory(Win32_PlaceMessage(text, file, line));
}

}  // namespace s3re::game
