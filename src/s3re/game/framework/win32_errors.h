#pragma once

// What win32_errors.cpp offers the other files.

#include <cstdint>
#include <string>

namespace s3re::game {

void Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
std::string Win32_PlaceMessage(const char* text, const char* file, std::int32_t line);
[[noreturn]] void Win32_ThrowAssertmentFailed(const char* expression, const char* file, std::int32_t line);

}  // namespace s3re::game
