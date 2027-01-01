#pragma once

// What ai_commands.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

void AI_SendSetAreaCondition(std::uint8_t player, std::uint16_t area, std::uint8_t kind, std::uint8_t value);
void AI_SendSetWorkArea(std::uint16_t building, std::uint8_t player, std::uint16_t x, std::uint16_t y);
void AI_SendDestroyBuilding(std::uint16_t building, std::uint8_t player);
void AI_SendChangeGarrison(std::uint32_t op, std::uint32_t building, std::uint32_t third);
void AI_SendPlaceBuilding(std::uint16_t x, std::uint16_t y, std::uint8_t type, std::uint8_t player);
void AI_SendClearGoodsSetting(std::uint8_t good, std::uint8_t player, std::uint16_t area);
void AI_SendSetBuildingWorking(std::uint8_t player, std::uint16_t building, bool working);
void AI_SendToolSetting10(std::uint8_t player, std::uint16_t area, std::uint8_t value);
void AI_SendChangeTransportOrder(std::uint8_t player, std::uint16_t area, std::uint8_t good, std::uint8_t op);
void AI_SendPromoteSoldiers(std::uint8_t player, std::uint8_t kind);
void AI_SendRaiseGoodsPriority(std::uint8_t good, std::uint8_t player, std::uint16_t area);
void AI_SendChangeToolSettings(std::uint8_t player, std::uint16_t area, std::uint8_t kind, std::uint8_t value);

void AI_SendPrioritizeSite(std::uint32_t building, std::uint8_t player);

}  // namespace s3re::game
