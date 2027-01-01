#pragma once

// What ai_force_production.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint32_t AI_EnsureGoodsSupply(std::uint8_t goods, std::uint8_t player, std::uint16_t area);
void AI_OrderMissingTools(std::uint16_t player, std::uint16_t area);
void COMP_EmergencyPowersActWood(std::uint16_t player, std::uint16_t area, bool on);
void COMP_EmergencyPowersActStone(std::uint16_t player, std::uint16_t area, bool on);

}  // namespace s3re::game
