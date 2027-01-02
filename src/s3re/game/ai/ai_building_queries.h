#pragma once

// What ai_building_queries.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

int AI_FirstMilitaryBuildingInArea(int player, int area);
int AI_FirstBuildingInArea(int player, int area);
int AI_MineSuccessPercent(std::uint16_t id);
std::uint16_t AI_CountSitesOfType(std::uint8_t player, std::uint8_t type, std::uint16_t area);

}  // namespace s3re::game
