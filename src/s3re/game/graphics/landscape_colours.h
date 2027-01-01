#pragma once

// What landscape_colours.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t Landscape_FindOrAddColour(framework::CLandscapeSurface* self, std::uint32_t colour);

}  // namespace s3re::game
