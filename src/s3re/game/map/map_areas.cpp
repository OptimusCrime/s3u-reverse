// The economy areas' tile counts and building lists. Tile::area is a tile's area number; kTileAreaWater (0x8000) marks the
// numbers of water bodies.

#include "game/world.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

using layout::Area;

// The value SetTileAreaMarked returns is the tile's index plus this.
constexpr std::uint32_t kTileAreaIndexBias = (offsetof(CGameData, tiles) + offsetof(layout::Tile, area)) / kTileBytes;
static_assert(kTileAreaIndexBias == 0x44d9);

std::uint16_t& TileArea(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y)).area;
}

std::uint32_t& AreaTileCount(CGameData* world, std::uint32_t area) { return world->areas[area].tile_count; }

// Area::buildings_a or Area::buildings_b.
using AreaBuildingList = std::uint16_t (Area::*)[layout::kGoodsTypes];

std::uint32_t SetAreaBuildingSlot(CGameData* world, std::uint32_t building, std::uint32_t slot, AreaBuildingList list) {
    const layout::Building& record = world->buildings[building];
    const std::uint32_t area = TileArea(world, record.door_x, record.door_y);
    // (Slots past 36 run into the following fields.)
    (world->areas[area].*list)[slot] = static_cast<std::uint16_t>(building);
    return slot;
}

}  // namespace

// 0x4e5450: Makes a tile part of an area. The map is divided into areas (probably the regions of connected land that
// make up a player's economy) and each area counts its tiles.
std::uint32_t CGameData::AssignTileToArea(std::uint32_t x, std::uint32_t y, std::uint32_t area) {
    std::uint32_t& count = AreaTileCount(this, area);
    count = count + 1;
    TileArea(this, x, y) = static_cast<std::uint16_t>(area);
    return area;
}

// 0x4e54a0: Takes a tile out of its area (the opposite of AssignTileToArea).
void CGameData::RemoveTileFromArea(std::uint32_t x, std::uint32_t y) {
    std::uint16_t& tileArea = TileArea(this, x, y);
    std::uint32_t& count = AreaTileCount(this, tileArea);
    count = count - 1;
    tileArea = 0;
}

// 0x5194b0: Writes a temporary marked area number into a tile, used while the game recomputes areas.
void CGameData::SetTileAreaMarked(std::uint32_t x, std::uint32_t y, std::uint32_t value) {
    TileArea(this, x, y) = static_cast<std::uint16_t>(value + layout::kTileAreaWater);
}

// 0x4ddfe0: Registers a building in one of its area's building lists (list A). Areas keep track of their buildings,
// probably so carriers and builders can find work nearby.
void CGameData::SetAreaBuildingSlotA(std::uint32_t building, std::uint32_t slot) {
    SetAreaBuildingSlot(this, building, slot, &Area::buildings_a);
}

// 0x4de040: Like SetAreaBuildingSlotA, for the area's second building list.
void CGameData::SetAreaBuildingSlotB(std::uint32_t building, std::uint32_t slot) {
    SetAreaBuildingSlot(this, building, slot, &Area::buildings_b);
}

S3RE_METHOD(0x004e5450, CGameData::AssignTileToArea);
S3RE_METHOD(0x004e54a0, CGameData::RemoveTileFromArea);
S3RE_METHOD(0x005194b0, CGameData::SetTileAreaMarked);
S3RE_METHOD(0x004ddfe0, CGameData::SetAreaBuildingSlotA);
S3RE_METHOD(0x004de040, CGameData::SetAreaBuildingSlotB);

}  // namespace s3re::game
