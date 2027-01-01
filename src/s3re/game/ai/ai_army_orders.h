#pragma once

// What ai_army_orders.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint32_t AI_WeakestFrontierMilitaryBuilding(void*, std::uint32_t, std::uint32_t player, std::int32_t region);
std::uint32_t AI_NearestInteriorMilitaryBuilding(void*, std::uint32_t player, std::uint32_t x, std::uint32_t y);
void AI_Mission56FinalAssault(void*);
void AI_Army_CheckGroupTargets(std::uint32_t player, float ratio);
void AI_SendThieves(std::uint32_t player);
void AI_SendGeologists(std::uint32_t player);
std::uint32_t AI_FreeInteriorMilitaryBuildingNear_AlwaysNone(void*, std::uint32_t player, std::uint32_t x,
                                                             std::uint32_t y);
std::uint32_t AI_NearestFreeInteriorMilitaryBuilding(void*, std::uint32_t player, std::uint32_t x, std::uint32_t y);
std::uint32_t AI_FirstUnassignedMilitaryBuilding(void*, std::uint32_t player);

}  // namespace s3re::game
