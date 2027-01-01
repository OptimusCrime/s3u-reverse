#pragma once

// What value_bar.cpp offers the other files.

#include "game/graphics/drawer_layout.h"

#include <cstdint>

namespace s3re::game {

void Render_DrawValueBar(CDrawer* self, std::uint32_t left, std::uint32_t top, std::uint32_t right,
                         std::uint32_t bottom, std::uint32_t value, std::uint32_t limit);

}  // namespace s3re::game
