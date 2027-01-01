#pragma once

// What win32_throwers.cpp offers the other files.

#include <cstdint>
#include <string>

namespace s3re::game {

void Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                           const std::string* location);
void Win32_ThrowMCIError(const char* text, const char* file, std::int32_t line, std::uint32_t code);
void Win32_ThrowHResult(const char* text, const char* file, std::int32_t line, std::uint32_t hr,
                        const std::string* location);
void Win32_ThrowTimeout(const char* text, const char* file, std::int32_t line);
void Win32_ThrowMMError(const char* text, const char* file, std::int32_t line, std::uint32_t code);

}  // namespace s3re::game
