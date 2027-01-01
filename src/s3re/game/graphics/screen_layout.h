#pragma once

// What screen_layout.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint32_t Render_IsNearView(std::int32_t x, std::int32_t y);
std::uint32_t Render_SetScreenLayout(std::uint32_t mode);

}  // namespace s3re::game
