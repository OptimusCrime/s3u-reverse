#pragma once

// What win32_detach.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint32_t Win32_GetSectionDetachFlag(const std::uint8_t* section, const std::uint8_t* ntHeaders);
std::uint32_t Win32_DetachMemory(void* start, std::uint32_t size);

}  // namespace s3re::game
