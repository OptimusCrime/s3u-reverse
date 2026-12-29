// Map areas: every tile has a 16-bit area number, and every area a record
// that counts its tiles and lists buildings.
//
// Tile area word: uint16 at world + (x * 0x300 + y + 0x44d9) * 24, i.e.
//   tile(x, y) + 0x18 with tile records at 0x67440 (world.h). 130 places in
//   the code index it this way; it is the strongest hint that the 24-byte
//   tile records really start at 0x67444 (then this word is field +0x14,
//   and the neighbour accesses at 0x6742c.. are fields of tile y-1). That
//   is now settled (layout.h: Tile::area). The original's 32-bit wrap is
//   kept through TileOffset. Bit 0x8000 is set by 0x5194b0 (kTileAreaWater).
// Area records: 0x2e0 bytes (layout::Area at world+0xe145e8); the original
//   addresses them from world+0xe145ec = Area::tile_count (+0x4, number of
//   tiles in the area); uint16 slots at +0x96 and +0xde from there are
//   Area::buildings_a / buildings_b (+0x9a / +0xe2; two lists of 36).
// Buildings: 0x3a-byte records at world+0x1499e64 (see counting.cpp);
//   uint16 +0xa and +0xc are the building's tile (Building::door_x/door_y).
//
// CGameData::AssignTileToArea (0x004e5450): (x, y, area): count of `area`
//   += 1, then tile area word = area. EAX = area. ret 0xc.
// CGameData::RemoveTileFromArea (0x004e54a0): (x, y): count of the tile's
//   area -= 1, then tile area word = 0. EAX = address of that count. ret 8.
// CGameData::SetTileAreaMarked (0x005194b0): (x, y, value): tile area word =
//   value + 0x8000. EAX = (x * 0x300 + y + 0x44d9) * 3. ret 0xc.
// CGameData::SetAreaBuildingSlotA (0x004ddfe0) / SetAreaBuildingSlotB
//   (0x004de040): (building, slot): in the area record of the building's
//   tile, slot `slot` of list A (+0x96) / B (+0xde) = building. EAX = slot.
//   ret 8.
// All thiscall (ECX = world). EAX is reproduced exactly although only one
// caller (of SlotB) keeps part of it (it then overwrites AL).

#include "game/world.h"
#include "hooks.h"

#include <cstdint>

namespace s3re::game {

namespace {

using layout::Area;

// The tile area word is Tile::area, at world + TileOffset(x, y) + 0x14. The
// original computes its address as (x * 0x300 + y + 0x44d9) * 24 in 32 bits;
// the index in 24-byte units is also SetTileAreaMarked's return value.
constexpr std::uint32_t kTileAreaIndexBias =
    (offsetof(CGameData, tiles) + offsetof(layout::Tile, area)) / kTileBytes;
static_assert(sizeof(void*) != 4 || (offsetof(CGameData, tiles) + offsetof(layout::Tile, area)) % kTileBytes == 0);
static_assert(kTileAreaIndexBias == 0x44d9);

// Index of the tile area word in 24-byte units (32-bit wrap, as the original).
std::uint32_t TileAreaIndex(std::uint32_t x, std::uint32_t y) {
    return x * layout::kMapRowTiles + y + kTileAreaIndexBias;
}

std::uint16_t& TileArea(CGameData* world, std::uint32_t x, std::uint32_t y) {
    // TileOffset wraps at 2^32 like the original's index arithmetic.
    return TileAtOffset(world, TileOffset(x, y)).area;
}

std::uint32_t& AreaTileCount(CGameData* world, std::uint32_t area) {
    return world->areas[area].tile_count;
}

// Area::buildings_a or Area::buildings_b.
using AreaBuildingList = std::uint16_t (Area::*)[layout::kGoodsTypes];

std::uint32_t SetAreaBuildingSlot(CGameData* world, std::uint32_t building, std::uint32_t slot,
                                  AreaBuildingList list) {
    const layout::Building& record = world->buildings[building];
    const std::uint32_t area = TileArea(world, record.door_x, record.door_y);
    // The original computes ((area * 0x170 + slot) * 2) from the list's start;
    // slots past 36 run into the following fields, like this 32-bit indexing.
    (world->areas[area].*list)[slot] = static_cast<std::uint16_t>(building);
    return slot;
}

}  // namespace

using RemoveTileFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x,
                                                std::uint32_t y);
using BuildingSlotFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx,
                                                  std::uint32_t building, std::uint32_t slot);

// Purpose: Makes a tile part of an area. The map is divided into areas (probably the regions of connected
// land that make up a player's economy) and each area counts its tiles.
std::uint32_t __fastcall CGameData_AssignTileToArea(CGameData* world, void*, std::uint32_t x,
                                                    std::uint32_t y, std::uint32_t area) {
    std::uint32_t& count = AreaTileCount(world, area);
    count = count + 1;
    TileArea(world, x, y) = static_cast<std::uint16_t>(area);
    return area;
}

// Purpose: Takes a tile out of its area (the opposite of AssignTileToArea).
void __fastcall CGameData_RemoveTileFromArea(CGameData* world, void*, std::uint32_t x,
                                                      std::uint32_t y) {
    std::uint16_t& tileArea = TileArea(world, x, y);
    std::uint32_t& count = AreaTileCount(world, tileArea);
    count = count - 1;
    tileArea = 0;
}

// Purpose: Writes a temporary marked area number into a tile, used while the game recomputes areas.
void __fastcall CGameData_SetTileAreaMarked(CGameData* world, void*, std::uint32_t x,
                                                     std::uint32_t y, std::uint32_t value) {
    TileArea(world, x, y) = static_cast<std::uint16_t>(value + layout::kTileAreaWater);
}

// Purpose: Registers a building in one of its area's building lists (list A). Areas keep track of their
// buildings, probably so carriers and builders can find work nearby.
void __fastcall CGameData_SetAreaBuildingSlotA(CGameData* world, void*,
                                                        std::uint32_t building,
                                                        std::uint32_t slot) {
    SetAreaBuildingSlot(world, building, slot, &Area::buildings_a);
}

// Purpose: Like SetAreaBuildingSlotA, for the area's second building list.
void __fastcall CGameData_SetAreaBuildingSlotB(CGameData* world, void*,
                                                        std::uint32_t building,
                                                        std::uint32_t slot) {
    SetAreaBuildingSlot(world, building, slot, &Area::buildings_b);
}

using AssignTileFn = decltype(&CGameData_AssignTileToArea);
S3RE_HOOK(0x004e5450, CGameData_AssignTileToArea, AssignTileFn,
          Original_CGameData_AssignTileToArea, CGameData_AssignTileToArea);
S3RE_HOOK(0x004e54a0, CGameData_RemoveTileFromArea, decltype(&CGameData_RemoveTileFromArea),
          Original_CGameData_RemoveTileFromArea, CGameData_RemoveTileFromArea);
S3RE_HOOK(0x005194b0, CGameData_SetTileAreaMarked, decltype(&CGameData_SetTileAreaMarked),
          Original_CGameData_SetTileAreaMarked, CGameData_SetTileAreaMarked);
S3RE_HOOK(0x004ddfe0, CGameData_SetAreaBuildingSlotA, decltype(&CGameData_SetAreaBuildingSlotA),
          Original_CGameData_SetAreaBuildingSlotA, CGameData_SetAreaBuildingSlotA);
S3RE_HOOK(0x004de040, CGameData_SetAreaBuildingSlotB, decltype(&CGameData_SetAreaBuildingSlotB),
          Original_CGameData_SetAreaBuildingSlotB, CGameData_SetAreaBuildingSlotB);

}  // namespace s3re::game
