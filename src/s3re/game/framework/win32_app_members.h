#pragma once

// What win32_app_members.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint32_t DirectX_GetTimeout(std::uint32_t kind);
std::uint32_t Win32_GetTimeout(std::uint32_t kind);

}  // namespace s3re::game
