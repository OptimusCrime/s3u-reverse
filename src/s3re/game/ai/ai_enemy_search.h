#pragma once

// What ai_enemy_search.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::int32_t AI_CountEnemySoldiersNear(void*, std::uint32_t x, std::uint32_t y, std::uint32_t distance,
                                       std::uint32_t player);
std::int32_t AI_CountEnemyBowmenOnTerritoryNear(void*, std::uint32_t x, std::uint32_t y, std::uint32_t distance,
                                                std::uint32_t player);

}  // namespace s3re::game
