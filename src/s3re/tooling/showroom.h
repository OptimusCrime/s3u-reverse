#pragma once

#include <cstdint>

namespace s3re::game {
struct CGameData;
}

namespace s3re::tooling {

// For the input script's actions make-building and make-unit (showroom.cpp).

// A building of the local player on the first allowed place around its home: finished for
// `stage` 0, else a construction site: 1 levelled, 2 before building, more: per cent built. Its number,
// 0 if there is no place.
int MakeBuilding(game::CGameData* world, int type, int stage);

// Up to `count` settlers of a type for the local player on free tiles around (x, y); how many.
int MakeUnits(game::CGameData* world, int type, int count, int x, int y);

}  // namespace s3re::tooling
