#pragma once

#include <cstdint>

namespace s3re::game {

std::uint32_t DirectX_GetTimeout(int kind);
std::uint32_t Win32_GetTimeout(int kind);

}  // namespace s3re::game
