#pragma once

// What ai_map_queries.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t AI_CountSitesInArea(const std::uint8_t* player, const std::uint16_t* area);
std::uint32_t AI_TeamHasActivePlayer(std::uint32_t player);
std::uint32_t AI_StoneAmountAt(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t AI_IsTreeAt(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t AI_ResourceKindAt(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t AI_ResourceAmountAt(const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t AI_BuildingRecordArea(const layout::Building* building);
std::uint32_t AI_AreaAt(const std::uint16_t* x, const std::uint16_t* y);
void AI_TakeBestCandidate(std::uint32_t typeArg);
std::uint32_t AI_CountAreaSettlersOfType(const std::uint8_t* type, const std::uint16_t* area);
std::uint32_t AI_WalkRegionAlongRow(std::uint32_t xArg, std::uint32_t yArg);
std::uint32_t AI_AreaInDirection(const std::uint16_t* x, const std::uint16_t* y, const std::uint16_t* direction);
std::uint32_t AI_TerritoryRadius(const std::uint16_t* type);
std::uint32_t AI_BuildingAt(const std::uint16_t* x, const std::uint16_t* y);

}  // namespace s3re::game
