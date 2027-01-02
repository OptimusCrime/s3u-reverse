#pragma once

// What ai_cell_resources.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint16_t AI_CountResourceInOwnersLand(int cellX, int cellY, int player, int goods);
int AI_CountPlayersResourcesAround(std::uint16_t cellX, std::uint16_t cellY, std::uint16_t player, std::uint16_t goods);
bool AI_FindTreesNearOwnFields(std::uint16_t* x, std::uint16_t* y);
bool AI_FindStonesNearOwnFields(std::uint16_t* x, std::uint16_t* y);
bool AI_WorkCellHasTrees(const layout::Building* building);
bool AI_WorkCellHasStones(const layout::Building* building);
bool AI_OwnersLandHasResource(int cellX, int cellY, int player, int goods);

}  // namespace s3re::game
