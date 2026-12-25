#pragma once

// Films, voices and music through the system's player commands.

#include <cstdint>

namespace s3re {

// Functions (Windows' own names: system/media.cpp).

// A command as a text; 0: done.
std::uint32_t SendPlayerText(const char* command, char* returnString, std::uint32_t returnLength, void* callbackWindow);
// A command as numbers.
std::uint32_t SendPlayerCommand(std::uint32_t device, std::uint32_t message, std::uintptr_t flags, void* parameters);
// The text for an error of these.
int PlayerErrorText(std::uint32_t error, char* text, std::uint32_t size);

}  // namespace s3re
