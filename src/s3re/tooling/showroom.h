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
std::uint32_t MakeBuilding(game::CGameData* world, std::uint32_t type, std::uint32_t stage);

// Up to `count` settlers of a type for the local player on free tiles around (x, y); how many.
std::uint32_t MakeUnits(game::CGameData* world, std::uint32_t type, std::uint32_t count, std::uint32_t x,
                        std::uint32_t y);

}  // namespace s3re::tooling
