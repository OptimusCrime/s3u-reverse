#pragma once

// What ai_cell_resources.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t AI_CountResourceInOwnersLand(std::uint32_t cellX, std::uint32_t cellY, std::uint32_t player,
                                           std::uint32_t goods);
std::uint32_t AI_CountPlayersResourcesAround(const std::uint16_t* cellX, const std::uint16_t* cellY,
                                             const std::uint16_t* player, const std::uint16_t* goods);
std::uint32_t AI_FindTreesNearOwnFields(std::uint16_t* x, std::uint16_t* y);
std::uint32_t AI_FindStonesNearOwnFields(std::uint16_t* x, std::uint16_t* y);
std::uint32_t AI_WorkCellHasTrees(const layout::Building* building);
std::uint32_t AI_WorkCellHasStones(const layout::Building* building);
std::uint32_t AI_OwnersLandHasResource(std::uint32_t cellX, std::uint32_t cellY, std::uint32_t player,
                                       std::uint32_t goods);

}  // namespace s3re::game
