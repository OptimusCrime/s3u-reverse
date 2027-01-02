#pragma once

// Functions of the game that several files call. Declarations only; each is defined and documented in the file
// named next to it.

#include "game/framework/win32_errors.h"
#include "game/world.h"

#include <cstdint>

namespace s3re::game {

// map_directions.cpp
int NeighbourX(int x, int direction);
int NeighbourY(int y, int direction);

// world_search.cpp
int TileDistance(int x0, int y0, int x1, int y1);

}  // namespace s3re::game
