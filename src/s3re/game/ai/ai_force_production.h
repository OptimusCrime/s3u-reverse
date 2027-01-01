#pragma once

// What ai_force_production.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint32_t AI_EnsureGoodsSupply(const std::uint8_t* goods, const std::uint8_t* player, const std::uint16_t* area);
void AI_OrderMissingTools(const std::uint16_t* player, const std::uint16_t* area);
void COMP_EmergencyPowersActWood(const std::uint16_t* player, const std::uint16_t* area, const std::uint8_t* on);
void COMP_EmergencyPowersActStone(const std::uint16_t* player, const std::uint16_t* area, const std::uint8_t* on);

}  // namespace s3re::game
