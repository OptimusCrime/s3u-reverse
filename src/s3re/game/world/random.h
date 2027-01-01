#pragma once

// The simulation's random number generator (see random.cpp).

#include "game/class_types.h"
#include <cstdint>

namespace s3re::game {

// The seed most recently given to CGameData::SeedRandom (after --seed was
// applied), i.e. once a game runs, the seed it started from; -1 before any
// call. Only the low 16 bits are used by the game.
std::int32_t LastSeed();

}  // namespace s3re::game

namespace s3re::game {

void CGameData_SeedRandom(CGameData* world, std::uint32_t seed);

}  // namespace s3re::game
