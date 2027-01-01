#pragma once

// What ai_building_orders.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

void AI_ClearToolGoodsSettings(std::uint16_t building);
void AI_SetForestersWorking(std::uint16_t area, std::uint16_t player);
std::uint32_t AI_NoSmallTowerNear(std::uint32_t x, std::uint32_t y, std::uint32_t player);
std::uint32_t AI_OrderPlaceBuilding(std::uint16_t x, std::uint16_t y, std::uint8_t type, std::uint8_t player);

}  // namespace s3re::game
