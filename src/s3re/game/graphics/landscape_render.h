#pragma once

// What landscape_render.cpp offers the other files.

#include "game/class_types.h"

namespace s3re::game {

void CLandscapeSurface_RenderTerrain(framework::CLandscapeSurface* self, const DrawDataView* data);

}  // namespace s3re::game
