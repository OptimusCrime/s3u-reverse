#pragma once

// What ai_map_queries.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint16_t AI_CountSitesInArea(std::uint8_t player, std::uint16_t area);
bool AI_TeamHasActivePlayer(std::uint32_t player);
std::uint16_t AI_StoneAmountAt(std::uint16_t x, std::uint16_t y);
bool AI_IsTreeAt(std::uint16_t x, std::uint16_t y);
std::uint16_t AI_ResourceKindAt(std::uint16_t x, std::uint16_t y);
std::uint16_t AI_ResourceAmountAt(std::uint16_t x, std::uint16_t y);
std::uint16_t AI_BuildingRecordArea(const layout::Building* building);
std::uint16_t AI_AreaAt(std::uint16_t x, std::uint16_t y);
void AI_TakeBestCandidate(std::uint32_t typeArg);
std::uint32_t AI_CountAreaSettlersOfType(std::uint8_t type, std::uint16_t area);
std::uint16_t AI_WalkRegionAlongRow(std::uint16_t x, std::uint16_t y);
std::uint16_t AI_AreaInDirection(std::uint16_t x, std::uint16_t y, std::uint16_t direction);
std::uint16_t AI_TerritoryRadius(std::uint16_t type);
std::uint16_t AI_BuildingAt(std::uint16_t x, std::uint16_t y);

}  // namespace s3re::game
