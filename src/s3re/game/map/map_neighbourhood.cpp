// Checks on a tile and its neighbourhood.
//
// Neighbours of (x, y) on the grid (see map_directions.cpp): (x+1, y),
// (x+1, y+1), (x, y+1), (x-1, y), (x-1, y-1), (x, y-1). In the tile array a
// step in x is 0x4800 bytes, in y 0x18 bytes. Tile byte +0xa is a terrain
// (or ground) type; 0x70 and 0xf0 are tested together below (0xf0 = 0x70
// with the top bit set), probably water. Tile byte +0x9 is not known; names
// are provisional. Settler type 41 (0x29) is the catapult (SettlerType);
// IsFreeOfCatapultsNearby was IsFreeOfSettlerType29Nearby.
//
// CGameData::ReplaceTerrainType (0x00519210): (old, new) sets byte +0xa to
// `new` on every tile with x and y in [1, mapSize - 2] whose byte +0xa equals
// `old` (compared as a full 32-bit value). Several callers return right
// after it, so its EAX reaches their callers: it is always mapSize - 1.
// CGameData::IsNeighbourhoodByte9Clear (0x00519860): (x, y) -> 1 if byte
// +0x9 is 0 on the tile and its six neighbours.
// CGameData::HasAtMostTwoType70Neighbours (0x005198d0): (x, y) -> 1 if at
// most two of the six neighbours have terrain 0x70 or 0xf0.
// CGameData::IsClearOfType70Nearby (0x00519960): (x, y) -> 1 if none of the
// tile, its six neighbours and (x, y+2), (x-1, y+1), (x+1, y+2) has terrain
// 0x70 (exactly).
// CGameData::IsFreeOfCatapultsNearby (0x005199e0): (x, y) -> 0 if the
// tile has an occupant (word +0x4); else 0 if any of 18 offsets from the
// table at world+0x110a598 (int32 dx, dy; 16-byte entries) lands on the map
// on a tile whose occupant is a catapult (settler type 41, 0x29); else 1.
// All five: thiscall (ECX = world), ret 8.
//
// CGameData::IsNeighbourhoodTerrain (0x0051b450): (x, y, terrain) -> 1 if
// byte +0xa is `terrain` (compared as int32) on the tile and its six
// neighbours, else 0. Order of the checks: tile, x+1, x-1, y+1, y-1,
// (x+1, y+1), (x-1, y-1). ret 0xc. Callers 0x51aed0, 0x51b010, 0x51b1a0
// (test EAX).
// CGameData::AreOffsetTilesClear (0x0051b3c0): (x, y, count) -> 1 if for
// each of the first `count` (unsigned) entries of the offset table at
// world+0x110a588 (int32 dx, dy; 16-byte entries) the tile (x+dx, y+dy) has
// byte +0xb == 0 and bit 0x1 of byte +0xe clear; 0 otherwise. No bounds
// check. ret 0xc. Callers 0x51b010, 0x51b1a0 (test EAX).
//
// The byte offsets above count from a tile base of 0x67440; with the real
// base 0x67444 (layout.h) they are 4 less: word +0x4 = Tile::settler, +0x9 =
// Tile::shade, +0xa = Tile::terrain, +0xb = Tile::object, +0xe =
// Tile::flags (bit 0x1 = kTileBlocked). The offset tables are
// world->offsets[] (0x110a588 = offsets[0], 0x110a598 = offsets[1]).

#include "game/enums/settler_types.h"
#include "game/enums/terrain.h"
#include "game/world.h"
#include "hooks.h"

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

// Tile (x, y), with the original's 32-bit arithmetic (neighbours of edge
// tiles lie outside the map).
Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}

std::uint16_t TileOccupant(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAt(world, x, y).settler;
}

// The six neighbours as (dx, dy).
constexpr int kNeighbours[6][2] = {{1, 0}, {1, 1}, {0, 1}, {-1, 0}, {-1, -1}, {0, -1}};

}  // namespace

using TileCheckFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x,
                                               std::uint32_t y);
using TileValueCheckFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x,
                                                    std::uint32_t y, std::uint32_t value);

// Purpose: Changes every tile of one terrain type into another. Used by map generation and by GrowTerrain.
std::uint32_t __fastcall CGameData_ReplaceTerrainType(CGameData* world, void* /*edx*/,
                                                      std::uint32_t oldType,
                                                      std::uint32_t newType) {
    // Signed loop bounds, as in the original.
    const auto last = static_cast<std::int32_t>(world->map_size) - 1;
    for (std::int32_t x = 1; x < last; ++x) {
        for (std::int32_t y = 1; y < last; ++y) {
            std::uint8_t& terrain =
                TileAt(world, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y)).terrain;
            if (terrain == oldType) {
                terrain = static_cast<std::uint8_t>(newType);
            }
        }
    }
    return static_cast<std::uint32_t>(last);
}

// Purpose: Whether a tile and its six neighbours all have a certain field clear (meaning unknown). Probably
// a building placement check.
std::uint32_t __fastcall CGameData_IsNeighbourhoodByte9Clear(CGameData* world, void* /*edx*/,
                                                             std::uint32_t x, std::uint32_t y) {
    if (TileAt(world, x, y).shade != 0) {
        return 0;
    }
    for (const auto& d : kNeighbours) {
        if (TileAt(world, x + d[0], y + d[1]).shade != 0) {
            return 0;
        }
    }
    return 1;
}

// Purpose: Whether at most two of a tile's neighbours have a certain terrain (0x70/0xf0, probably mountain
// or rock). Probably a placement check.
std::uint32_t __fastcall CGameData_HasAtMostTwoType70Neighbours(CGameData* world, void* /*edx*/,
                                                                std::uint32_t x, std::uint32_t y) {
    int count = 0;
    for (const auto& d : kNeighbours) {
        const std::uint8_t terrain = TileAt(world, x + d[0], y + d[1]).terrain;
        if (terrain == kTerrain70 || terrain == kTerrainF0) {
            ++count;
        }
    }
    return count <= 2 ? 1 : 0;
}

// Purpose: Whether no tile around a position has terrain 0x70 (probably mountain or rock). Probably a
// placement check.
std::uint32_t __fastcall CGameData_IsClearOfType70Nearby(CGameData* world, void* /*edx*/,
                                                         std::uint32_t x, std::uint32_t y) {
    static constexpr int kTiles[10][2] = {{0, 0},  {1, 0},  {-1, 0}, {0, 1},  {0, -1},
                                          {1, 1},  {-1, -1}, {0, 2}, {-1, 1}, {1, 2}};
    for (const auto& d : kTiles) {
        if (TileAt(world, x + d[0], y + d[1]).terrain == kTerrain70) {
            return 0;
        }
    }
    return 1;
}

// Purpose: Whether a tile is free and no catapult stands on the tiles around it (a catapult covers seven
// tiles). Used before taking the seven extra tiles of a war machine workshop.
std::uint32_t __fastcall CGameData_IsFreeOfCatapultsNearby(CGameData* world, void* /*edx*/,
                                                               std::uint32_t x, std::uint32_t y) {
    if (TileOccupant(world, x, y) != 0) {
        return 0;
    }
    const std::uint32_t mapSize = world->map_size;
    std::uint32_t result = 1;
    for (int i = 0; i < kNearbyOffsetCount; ++i) {
        const layout::MapOffset& entry = world->offsets[kNearbyOffsetFirst + i];
        const std::uint32_t nx = x + static_cast<std::uint32_t>(entry.dx);
        const std::uint32_t ny = y + static_cast<std::uint32_t>(entry.dy);
        if (nx >= mapSize || ny >= mapSize) {
            continue;
        }
        const std::uint16_t occupant = TileOccupant(world, nx, ny);
        if (occupant != 0 && world->settlers[occupant].art == kCatapult) {
            result = 0;
        }
    }
    return result;
}

// Purpose: Whether a tile and its six neighbours all have the same given terrain. Used by map generation to
// place things only in the middle of suitable terrain.
std::uint32_t __fastcall CGameData_IsNeighbourhoodTerrain(CGameData* world, void* /*edx*/,
                                                         std::uint32_t x, std::uint32_t y,
                                                         std::uint32_t terrain) {
    static constexpr int kTiles[7][2] = {{0, 0}, {1, 0},  {-1, 0}, {0, 1},
                                         {0, -1}, {1, 1}, {-1, -1}};
    for (const auto& d : kTiles) {
        if (TileAt(world, x + d[0], y + d[1]).terrain != terrain) {
            return 0;
        }
    }
    return 1;
}

// Purpose: Whether all tiles in a given radius around a position are free of objects and not blocked. Used
// by map generation before placing trees, stones and the like.
std::uint32_t __fastcall CGameData_AreOffsetTilesClear(CGameData* world, void* /*edx*/,
                                                       std::uint32_t x, std::uint32_t y,
                                                       std::uint32_t count) {
    for (std::uint32_t i = 0; i < count; ++i) {
        // No bounds check on i (count is unsigned), like the original.
        const layout::MapOffset& entry = world->offsets[i];
        const std::uint32_t nx = x + static_cast<std::uint32_t>(entry.dx);
        const std::uint32_t ny = y + static_cast<std::uint32_t>(entry.dy);
        if (TileAt(world, nx, ny).object != 0 ||
            (TileAt(world, nx, ny).flags & layout::kTileBlocked) != 0) {
            return 0;
        }
    }
    return 1;
}

S3RE_HOOK(0x0051b450, CGameData_IsNeighbourhoodTerrain, decltype(&CGameData_IsNeighbourhoodTerrain),
          Original_CGameData_IsNeighbourhoodTerrain, CGameData_IsNeighbourhoodTerrain);
S3RE_HOOK(0x0051b3c0, CGameData_AreOffsetTilesClear, decltype(&CGameData_AreOffsetTilesClear),
          Original_CGameData_AreOffsetTilesClear, CGameData_AreOffsetTilesClear);
using ReplaceTerrainFn = decltype(&CGameData_ReplaceTerrainType);
S3RE_HOOK(0x00519210, CGameData_ReplaceTerrainType, ReplaceTerrainFn,
          Original_CGameData_ReplaceTerrainType, CGameData_ReplaceTerrainType);
S3RE_HOOK(0x00519860, CGameData_IsNeighbourhoodByte9Clear, decltype(&CGameData_IsNeighbourhoodByte9Clear),
          Original_CGameData_IsNeighbourhoodByte9Clear, CGameData_IsNeighbourhoodByte9Clear);
S3RE_HOOK(0x005198d0, CGameData_HasAtMostTwoType70Neighbours, decltype(&CGameData_HasAtMostTwoType70Neighbours),
          Original_CGameData_HasAtMostTwoType70Neighbours,
          CGameData_HasAtMostTwoType70Neighbours);
S3RE_HOOK(0x00519960, CGameData_IsClearOfType70Nearby, decltype(&CGameData_IsClearOfType70Nearby),
          Original_CGameData_IsClearOfType70Nearby, CGameData_IsClearOfType70Nearby);
S3RE_HOOK(0x005199e0, CGameData_IsFreeOfCatapultsNearby, decltype(&CGameData_IsFreeOfCatapultsNearby),
          Original_CGameData_IsFreeOfCatapultsNearby, CGameData_IsFreeOfCatapultsNearby);

}  // namespace s3re::game
