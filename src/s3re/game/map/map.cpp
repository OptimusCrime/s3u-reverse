// Map coordinate helpers.
//
// CGameData::IsOnMap (0x005194e0): (x, y) -> 1 if both are below mapSize
// (unsigned), else 0.
// CGameData::IsInsideMapBorder (0x00519510): (x, y) -> 1 if both are in
// [1, mapSize - 1) (unsigned), i.e. on the map and not on its outer edge.
// CGameData::TileScreenX (0x00519610): (x, y) -> 8 * (2x - y + mapSize + 22),
// the tile's horizontal position in the isometric map image (32-bit wrap).
// CGameData::TileScreenY (0x00519640): (x, y) -> 9y - height + 0xb6, with
// the height from tile byte +0x8 (tile base 0x67440; Tile::height at the
// real base 0x67444).
// All: thiscall (ECX = world), two stack arguments, ret 8, full EAX result.

#include "game/world.h"
#include "hooks.h"

#include <cstdint>

namespace s3re::game {

namespace {

std::uint32_t MapSize(CGameData* world) {
    return world->map_size;
}

}  // namespace

using MapXYFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x,
                                           std::uint32_t y);

// Purpose: Checks that a tile coordinate is inside the map at all. Guards almost every map access.
std::uint32_t __fastcall CGameData_IsOnMap(CGameData* world, void* /*edx*/, std::uint32_t x,
                                           std::uint32_t y) {
    const std::uint32_t size = MapSize(world);
    return (x < size && y < size) ? 1 : 0;
}

// Purpose: Checks that a tile is inside the map and not on its outermost ring, so that all six of its
// neighbours exist too.
std::uint32_t __fastcall CGameData_IsInsideMapBorder(CGameData* world, void* /*edx*/,
                                                     std::uint32_t x, std::uint32_t y) {
    const std::uint32_t last = MapSize(world) - 1;
    return (x >= 1 && x < last && y >= 1 && y < last) ? 1 : 0;
}

// Purpose: Where a tile is drawn on screen horizontally (the map is drawn as a slanted grid). Used by
// drawing and mouse picking.
std::uint32_t __fastcall CGameData_TileScreenX(CGameData* world, void* /*edx*/, std::uint32_t x,
                                               std::uint32_t y) {
    return (2u * x - y + MapSize(world) + 0x16u) << 3;
}

// Purpose: Where a tile is drawn on screen vertically, raised by the tile's terrain height. Used by drawing
// and mouse picking.
std::uint32_t __fastcall CGameData_TileScreenY(CGameData* world, void* /*edx*/, std::uint32_t x,
                                               std::uint32_t y) {
    // Tile offset in 32-bit arithmetic, like the original.
    const std::uint8_t height = TileAtOffset(world, TileOffset(x, y)).height;
    return 9u * y - height + 0xb6u;
}

S3RE_HOOK(0x005194e0, CGameData_IsOnMap, decltype(&CGameData_IsOnMap), Original_CGameData_IsOnMap, CGameData_IsOnMap);
S3RE_HOOK(0x00519510, CGameData_IsInsideMapBorder, decltype(&CGameData_IsInsideMapBorder), Original_CGameData_IsInsideMapBorder,
          CGameData_IsInsideMapBorder);
S3RE_HOOK(0x00519610, CGameData_TileScreenX, decltype(&CGameData_TileScreenX), Original_CGameData_TileScreenX,
          CGameData_TileScreenX);
S3RE_HOOK(0x00519640, CGameData_TileScreenY, decltype(&CGameData_TileScreenY), Original_CGameData_TileScreenY,
          CGameData_TileScreenY);

}  // namespace s3re::game
