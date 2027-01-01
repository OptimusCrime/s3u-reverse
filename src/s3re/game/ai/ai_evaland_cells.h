#pragma once

// What ai_evaland_cells.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint32_t AI_MarkBuildingTypesInLandGrid();
void AI_DiscountExploitedResources(std::uint32_t player);
bool AI_FewUnownedTilesNear(std::uint16_t x, std::uint16_t y);
bool AI_HasForeignCellAround(std::uint16_t x, std::uint16_t y);

}  // namespace s3re::game
