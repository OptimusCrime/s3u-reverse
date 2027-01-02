#pragma once

#include <cstdint>
#include <string>

namespace s3re::game {

void Win32_ThrowOutOfMemory(const char* text, const char* file, int line);
std::string Win32_PlaceMessage(const char* text, const char* file, int line);
[[noreturn]] void Win32_ThrowAssertmentFailed(const char* expression, const char* file, int line);

}  // namespace s3re::game
