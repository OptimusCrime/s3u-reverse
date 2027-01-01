#pragma once

// What text_panels.cpp offers the other files.

#include "game/graphics/drawer_layout.h"

#include <cstdint>
#include <string>

namespace s3re::game {

void CDrawer_PanelString(CDrawer* self, std::int32_t row, std::int32_t lines, std::string text);

}  // namespace s3re::game
