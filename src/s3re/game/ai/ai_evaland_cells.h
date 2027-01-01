#pragma once

// What ai_evaland_cells.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint32_t AI_MarkBuildingTypesInLandGrid();
void AI_DiscountExploitedResources(std::uint32_t player);
std::uint32_t AI_FewUnownedTilesNear(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t AI_HasForeignCellAround(const std::uint16_t* x, const std::uint16_t* y);

}  // namespace s3re::game
