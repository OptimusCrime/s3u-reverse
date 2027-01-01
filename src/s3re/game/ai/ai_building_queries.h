#pragma once

// What ai_building_queries.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint32_t AI_FirstMilitaryBuildingInArea(std::uint32_t player, std::uint32_t area);
std::uint32_t AI_FirstBuildingInArea(std::uint32_t player, std::uint32_t area);
std::uint32_t AI_MineSuccessPercent(const std::uint16_t* id);
std::uint32_t AI_CountSitesOfType(const std::uint8_t* player, const std::uint8_t* type, const std::uint16_t* area);

}  // namespace s3re::game
