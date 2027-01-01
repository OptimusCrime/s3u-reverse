#pragma once

// What ai_building_orders.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

void AI_ClearToolGoodsSettings(const std::uint16_t* building);
void AI_SetForestersWorking(const std::uint16_t* area, const std::uint16_t* player);
std::uint32_t AI_NoSmallTowerNear(std::uint32_t x, std::uint32_t y, std::uint32_t player);
std::uint32_t AI_OrderPlaceBuilding(const void* x, const void* y, const void* type, const void* player);

}  // namespace s3re::game
