#pragma once

// What ai_site_queries.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

void AI_CountNodeBuildingsByType(std::uint16_t player, std::uint16_t area);
std::uint32_t AI_CheckBasicEconomy(std::uint16_t player, ai::AiArea* data);
std::uint32_t AI_ResetUnitGroup(std::uint32_t player, std::uint32_t group);
ai::AiArmyState* AI_ArmyState_Reset(ai::AiArmyState* self);
std::uint32_t AI_HasBuildingNear(std::uint32_t type, std::uint32_t x, std::uint32_t y, std::uint32_t distance,
                                 std::uint32_t player);
std::uint16_t AI_NextGarrisonedMilitaryBuilding(std::uint32_t startArg, std::uint32_t playerArg);
std::uint32_t AI_HasSiteNoteInArea(std::uint16_t type, std::uint16_t area);
std::uint32_t AI_CountBuildingsNear(std::uint32_t type, std::uint32_t x, std::uint32_t y, std::uint32_t distance,
                                    std::uint32_t player);

}  // namespace s3re::game
