#pragma once

// Functions of the game that several files call. Declarations only; each is defined and documented in the file
// named next to it.

#include "game/framework/win32_errors.h"
#include "game/world.h"

#include <cstdint>

namespace s3re::game {

// map_directions.cpp
std::uint32_t NeighbourX(std::uint32_t x, std::uint32_t direction);
std::uint32_t NeighbourY(std::uint32_t y, std::uint32_t direction);

// world_search.cpp
std::uint32_t TileDistance(std::uint32_t x0, std::uint32_t y0, std::uint32_t x1, std::uint32_t y1);

}  // namespace s3re::game
