// Map coordinate helpers: what is on the map, and where a tile lies in the isometric map image (in pixels).

#include "game/world.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

std::uint32_t MapSize(CGameData* world) { return world->map_size; }

}  // namespace

// 0x5194e0: Checks that a tile coordinate is inside the map at all. Guards almost every map access.
std::uint32_t CGameData::IsOnMap(std::uint32_t x, std::uint32_t y) {
    const std::uint32_t size = MapSize(this);
    return (x < size && y < size) ? 1 : 0;
}

// 0x519510: Checks that a tile is inside the map and not on its outermost ring, so that all six of its neighbours exist
// too.
std::uint32_t CGameData::IsInsideMapBorder(std::uint32_t x, std::uint32_t y) {
    const std::uint32_t last = MapSize(this) - 1;
    return (x >= 1 && x < last && y >= 1 && y < last) ? 1 : 0;
}

// 0x519610: Where a tile is drawn on screen horizontally (the map is drawn as a slanted grid). Used by drawing and
// mouse picking.
std::uint32_t CGameData::TileScreenX(std::uint32_t x, std::uint32_t y) {
    return (2u * x - y + MapSize(this) + 0x16u) << 3;
}

// 0x519640: Where a tile is drawn on screen vertically, raised by the tile's terrain height. Used by drawing and mouse
// picking.
std::uint32_t CGameData::TileScreenY(std::uint32_t x, std::uint32_t y) {
    const std::uint8_t height = TileAtOffset(this, TileOffset(x, y)).height;
    return 9u * y - height + 0xb6u;
}

S3RE_METHOD(0x005194e0, CGameData::IsOnMap);
S3RE_METHOD(0x00519510, CGameData::IsInsideMapBorder);
S3RE_METHOD(0x00519610, CGameData::TileScreenX);
S3RE_METHOD(0x00519640, CGameData::TileScreenY);

}  // namespace s3re::game
