#pragma once

// What ai_enemy_search.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

int AI_CountEnemySoldiersNear(std::uint32_t x, std::uint32_t y, std::uint32_t distance, std::uint32_t player);
int AI_CountEnemyBowmenOnTerritoryNear(std::uint32_t x, std::uint32_t y, std::uint32_t distance, std::uint32_t player);

}  // namespace s3re::game
