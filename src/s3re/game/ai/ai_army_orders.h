#pragma once

// What ai_army_orders.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

int AI_WeakestFrontierMilitaryBuilding(int player, int region);
int AI_NearestInteriorMilitaryBuilding(int player, int x, int y);
void AI_Mission56FinalAssault();
void AI_Army_CheckGroupTargets(int player, float ratio);
void AI_SendThieves(int player);
void AI_SendGeologists(int player);
int AI_FreeInteriorMilitaryBuildingNear_AlwaysNone(int player, int x, int y);
int AI_NearestFreeInteriorMilitaryBuilding(int player, int x, int y);
int AI_FirstUnassignedMilitaryBuilding(int player);

}  // namespace s3re::game
