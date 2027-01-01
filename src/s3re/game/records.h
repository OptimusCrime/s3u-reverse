#pragma once

// The world's records by number, and its tiles by position. Nothing is checked: a number that is too large or a tile outside
// the map reads what lies there, as in the original.

#include "game/world.h"

#include <cstdint>

namespace s3re::game {

inline layout::Settler& SettlerAt(CGameData* world, std::uint32_t number) { return *(world->settlers + number); }
inline layout::Building& BuildingAt(CGameData* world, std::uint32_t number) { return *(world->buildings + number); }
inline layout::Pile& PileAt(CGameData* world, std::uint32_t number) { return *(world->piles + number); }
inline layout::Player& PlayerAt(CGameData* world, std::uint32_t number) { return *(world->players + number); }
inline layout::Area& AreaAt(CGameData* world, std::uint32_t number) { return *(world->areas + number); }
inline const layout::Settler& SettlerAt(const CGameData* world, std::uint32_t number) {
    return *(world->settlers + number);
}
inline const layout::Building& BuildingAt(const CGameData* world, std::uint32_t number) {
    return *(world->buildings + number);
}
inline const layout::Player& PlayerAt(const CGameData* world, std::uint32_t number) {
    return *(world->players + number);
}

inline std::int32_t TeamOf(const CGameData* world, std::uint32_t player) { return PlayerAt(world, player).team; }
inline bool OnSameTeam(const CGameData* world, std::uint32_t player, std::uint32_t other) {
    return TeamOf(world, player) == TeamOf(world, other);
}

struct TilePosition {
    std::uint32_t x, y;
};

// The position of entry `k` of CGameData::offsets (the tiles around a middle, near ones first) around (x, y). May lie
// outside the map.
inline TilePosition TileAround(const CGameData* world, std::uint32_t x, std::uint32_t y, std::uint32_t k) {
    const layout::MapOffset& offset = *(world->offsets + k);
    return {x + static_cast<std::uint32_t>(offset.dx), y + static_cast<std::uint32_t>(offset.dy)};
}

// Wraps in 32 bits (a neighbour of a tile at the map's edge lies outside the map).
inline layout::Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}
inline const layout::Tile& TileAt(const CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAt(const_cast<CGameData*>(world), x, y);
}

// The tile dx, dy steps from a tile offset.
inline layout::Tile& TileNear(CGameData* world, std::uint32_t offset, std::int32_t dx, std::int32_t dy) {
    return TileAtOffset(
        world, offset + static_cast<std::uint32_t>(dx) * kTileRowBytes + static_cast<std::uint32_t>(dy) * kTileBytes);
}

}  // namespace s3re::game
