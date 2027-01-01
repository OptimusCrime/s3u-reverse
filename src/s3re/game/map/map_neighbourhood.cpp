// Checks on a tile and its neighbourhood.

#include "game/enums/settler_types.h"
#include "game/enums/terrain.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using layout::Tile;

constexpr std::uint8_t kTerrain70 = 0x70;
constexpr std::uint8_t kTerrainF0 = 0xf0;

// The 18 nearby offsets are world->offsets[1..18].
constexpr int kNearbyOffsetFirst = 1;
constexpr int kNearbyOffsetCount = 18;

constexpr SettlerType kCatapult = SettlerType::Catapult;

// Tile (x, y), wrapping (neighbours of edge tiles lie outside the map).
Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) { return TileAtOffset(world, TileOffset(x, y)); }

std::uint16_t TileOccupant(CGameData* world, std::uint32_t x, std::uint32_t y) { return TileAt(world, x, y).settler; }

// The six neighbours as (dx, dy).
constexpr int kNeighbours[6][2] = {{1, 0}, {1, 1}, {0, 1}, {-1, 0}, {-1, -1}, {0, -1}};

}  // namespace

// 0x519210: Changes every tile of one terrain type into another. Used by map generation and by GrowTerrain.
std::uint32_t CGameData::ReplaceTerrainType(std::uint32_t oldType, std::uint32_t newType) {
    const auto last = static_cast<std::int32_t>(map_size) - 1;
    for (std::int32_t x = 1; x < last; ++x) {
        for (std::int32_t y = 1; y < last; ++y) {
            std::uint8_t& terrain = TileAt(this, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y)).terrain;
            if (terrain == oldType) {
                terrain = static_cast<std::uint8_t>(newType);
            }
        }
    }
    return static_cast<std::uint32_t>(last);
}

// 0x519860: Whether a tile and its six neighbours all have a certain field clear (meaning unknown). Probably a building
// placement check.
std::uint32_t CGameData::IsNeighbourhoodByte9Clear(std::uint32_t x, std::uint32_t y) {
    if (TileAt(this, x, y).shade != 0) {
        return 0;
    }
    for (const auto& d : kNeighbours) {
        if (TileAt(this, x + d[0], y + d[1]).shade != 0) {
            return 0;
        }
    }
    return 1;
}

// 0x5198d0: Whether at most two of a tile's neighbours have a certain terrain (0x70/0xf0, probably mountain or rock).
// Probably a placement check.
std::uint32_t CGameData::HasAtMostTwoType70Neighbours(std::uint32_t x, std::uint32_t y) {
    int count = 0;
    for (const auto& d : kNeighbours) {
        const std::uint8_t terrain = TileAt(this, x + d[0], y + d[1]).terrain;
        if (terrain == kTerrain70 || terrain == kTerrainF0) {
            ++count;
        }
    }
    return count <= 2 ? 1 : 0;
}

// 0x519960: Whether no tile around a position has terrain 0x70 (probably mountain or rock). Probably a placement check.
std::uint32_t CGameData::IsClearOfType70Nearby(std::uint32_t x, std::uint32_t y) {
    static constexpr int kTiles[10][2] = {{0, 0}, {1, 0},   {-1, 0}, {0, 1},  {0, -1},
                                          {1, 1}, {-1, -1}, {0, 2},  {-1, 1}, {1, 2}};
    for (const auto& d : kTiles) {
        if (TileAt(this, x + d[0], y + d[1]).terrain == kTerrain70) {
            return 0;
        }
    }
    return 1;
}

// 0x5199e0: Whether a tile is free and no catapult stands on the tiles around it (a catapult covers seven tiles). Used
// before taking the seven extra tiles of a war machine workshop.
std::uint32_t CGameData::IsFreeOfCatapultsNearby(std::uint32_t x, std::uint32_t y) {
    if (TileOccupant(this, x, y) != 0) {
        return 0;
    }
    const std::uint32_t mapSize = map_size;
    std::uint32_t result = 1;
    for (int i = 0; i < kNearbyOffsetCount; ++i) {
        const layout::MapOffset& entry = offsets[kNearbyOffsetFirst + i];
        const std::uint32_t nx = x + static_cast<std::uint32_t>(entry.dx);
        const std::uint32_t ny = y + static_cast<std::uint32_t>(entry.dy);
        if (nx >= mapSize || ny >= mapSize) {
            continue;
        }
        const std::uint16_t occupant = TileOccupant(this, nx, ny);
        if (occupant != 0 && settlers[occupant].art == kCatapult) {
            result = 0;
        }
    }
    return result;
}

// 0x51b450: Whether a tile and its six neighbours all have the same given terrain. Used by map generation to place
// things only in the middle of suitable terrain.
std::uint32_t CGameData::IsNeighbourhoodTerrain(std::uint32_t x, std::uint32_t y, std::uint32_t terrain) {
    static constexpr int kTiles[7][2] = {{0, 0}, {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, -1}};
    for (const auto& d : kTiles) {
        if (TileAt(this, x + d[0], y + d[1]).terrain != terrain) {
            return 0;
        }
    }
    return 1;
}

// 0x51b3c0: Whether all tiles in a given radius around a position are free of objects and not blocked. Used by map
// generation before placing trees, stones and the like.
std::uint32_t CGameData::AreOffsetTilesClear(std::uint32_t x, std::uint32_t y, std::uint32_t count) {
    for (std::uint32_t i = 0; i < count; ++i) {
        // (not range-checked)
        const layout::MapOffset& entry = offsets[i];
        const std::uint32_t nx = x + static_cast<std::uint32_t>(entry.dx);
        const std::uint32_t ny = y + static_cast<std::uint32_t>(entry.dy);
        if (TileAt(this, nx, ny).object != 0 || (TileAt(this, nx, ny).flags & layout::kTileBlocked) != 0) {
            return 0;
        }
    }
    return 1;
}

S3RE_METHOD(0x0051b450, CGameData::IsNeighbourhoodTerrain);
S3RE_METHOD(0x0051b3c0, CGameData::AreOffsetTilesClear);
S3RE_METHOD(0x00519210, CGameData::ReplaceTerrainType);
S3RE_METHOD(0x00519860, CGameData::IsNeighbourhoodByte9Clear);
S3RE_METHOD(0x005198d0, CGameData::HasAtMostTwoType70Neighbours);
S3RE_METHOD(0x00519960, CGameData::IsClearOfType70Nearby);
S3RE_METHOD(0x005199e0, CGameData::IsFreeOfCatapultsNearby);

}  // namespace s3re::game
