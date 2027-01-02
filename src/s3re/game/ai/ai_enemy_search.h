#pragma once

// What ai_enemy_search.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

int AI_CountEnemySoldiersNear(int x, int y, int distance, int player);
int AI_CountEnemyBowmenOnTerritoryNear(int x, int y, int distance, int player);

}  // namespace s3re::game
