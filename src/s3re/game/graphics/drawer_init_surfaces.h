#pragma once

// What drawer_init_surfaces.cpp offers the other files.

#include "game/class_types.h"
#include "game/graphics/drawer_layout.h"

#include <string>

namespace s3re::game {

void CDrawer_ShowTextScreen(CDrawer* self, framework::CSurface* surface, std::string text);

}  // namespace s3re::game
