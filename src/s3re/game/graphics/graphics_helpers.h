#pragma once

// What graphics_helpers.cpp offers the other files.

#include "game/graphics/drawer_layout.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t Render_PackColour(std::uint32_t c1, std::uint32_t c2, std::uint32_t c3);

}  // namespace s3re::game
