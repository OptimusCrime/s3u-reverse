// Tile references of buildings and settlers.
//
// Tile records (24 bytes, layout::Tile at world+0x67444):
//   uint16 +0x0 settler: settler number on the tile
//   uint16 +0x2 object_number: building number on the tile
//   uint8  +0x7 object: landscape object (cleared at a building's second tile)
//   uint8  +0xa flags: bit 0x20 is set where object_number holds a building
// Buildings: 0x3a-byte records at world+0x1499e64 (counting.cpp). uint8 +0x0
//   is the player (0xff = unused record); uint16 +0x2/+0x4 is one tile of the
//   building ("tile A", Building::x/y) and +0xa/+0xc a second one ("tile B",
//   Building::door_x/door_y; map_areas.cpp looks up the building's area
//   there). Which is the door is not settled.
// Settlers: 0x40-byte records at world+0x12a5e60 (counting.cpp): uint16
//   +0x4/+0x6 tile (x, y), uint32 +0x8 state (Settler::direction), uint8
//   +0x14 flags, uint8 +0x15 (low 3 bits: an x offset), uint16 +0x22 the
//   settler's building.
//
// CGameData::RemoveBuildingFromTiles (0x004d9940): (building) clears the
//   building number at tile A, byte +0x7 at tile B and flag 0x20 at tile A,
//   and marks the record unused (player = 0xff). ret 4; callers ignore EAX.
// CGameData::LeaveBuildingSlot (0x0050cc10): (settler) if settler flag 0x40
//   is set: clears the settler number at (A.x + (byte 0x11 & 7) + 1, A.y) of
//   its building, clears the flag, moves the settler to tile B of the
//   building and sets its state to 2. EAX = world + settler * 0x40 (one
//   caller keeps the upper half). ret 4.
// CGameData::MoveSettlerToBuildingTileA (0x0050de90) / ...TileB (0x0050df40):
//   (settler) moves the settler number from its tile to tile A / B of its
//   building and updates its position. EAX = new tile index * 3 (callers
//   ignore it). ret 4.
// All thiscall (ECX = world). Coordinates are 16-bit fields combined with
// the original's 32-bit arithmetic.

#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>

namespace s3re::game {

namespace {

using layout::Building;
using layout::Settler;
using layout::Tile;

constexpr std::uint8_t kUnusedRecord = 0xff;     // Building::owner of a free record
constexpr std::uint8_t kSettlerInSlot = 0x40;    // Settler::flags: inside one of its building's slots
constexpr std::uint8_t kSlotOffsetMask = 7;      // Settler::slot: low 3 bits are the slot's x offset
constexpr std::uint32_t kStateLeftSlot = 2;      // Settler::direction after leaving a slot (0x50cc10)

std::uint32_t TileIndex(std::uint32_t x, std::uint32_t y) {
    return x * static_cast<std::uint32_t>(layout::kMapRowTiles) + y;
}
// Tile (x, y) with the original's 32-bit arithmetic.
Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}

// One of a building's two tiles: A = (x, y), B = (door_x, door_y).
struct BuildingTile {
    std::uint16_t Building::*x;
    std::uint16_t Building::*y;
};
constexpr BuildingTile kTileA = {&Building::x, &Building::y};
constexpr BuildingTile kTileB = {&Building::door_x, &Building::door_y};

// 0x50de90 / 0x50df40: both functions are this body with tile A or B.
std::uint32_t MoveSettlerToBuildingTile(CGameData* world, std::uint32_t settlerId, BuildingTile tile) {
    Settler& settler = world->settlers[settlerId];
    TileAt(world, settler.x, settler.y).settler = 0;
    settler.x = world->buildings[settler.building].*tile.x;
    const std::uint16_t y = world->buildings[settler.building].*tile.y;  // re-reads the building number
    settler.y = y;
    const std::uint32_t index = TileIndex(settler.x, y);
    TileAtOffset(world, static_cast<std::uint32_t>(offsetof(CGameData, tiles)) + index * kTileBytes).settler =
        static_cast<std::uint16_t>(settlerId);
    return index * 3;  // the original's leftover EAX (callers ignore it)
}

}  // namespace

using IndexFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t index);

// Purpose: Removes a building from the map: its tiles no longer point to it and it no longer belongs to a
// player. Used when a building is destroyed or torn down. CGameData::RemoveBuildingFromTiles (0x4d9940).
void __fastcall CGameData_RemoveBuildingFromTiles(CGameData* world, void*,
                                                           std::uint32_t buildingId) {
    Building& building = world->buildings[buildingId];
    TileAt(world, building.x, building.y).object_number = 0;
    TileAt(world, building.door_x, building.door_y).object = 0;
    TileAt(world, building.x, building.y).flags &= static_cast<std::uint8_t>(~layout::kTileHasBuilding);
    building.owner = kUnusedRecord;
}

// Purpose: A settler that was inside a building (in one of its slots) leaves it and appears on the
// building's exit tile. CGameData::LeaveBuildingSlot (0x50cc10).
void __fastcall CGameData_LeaveBuildingSlot(CGameData* world, void*,
                                                     std::uint32_t settlerId) {
    Settler& settler = world->settlers[settlerId];
    if ((settler.flags & kSettlerInSlot) == 0) {
        return;
    }
    const Building& building = world->buildings[settler.building];
    const std::uint32_t slotX = building.x + (settler.slot & kSlotOffsetMask) + 1;
    TileAt(world, slotX, building.y).settler = 0;
    settler.flags &= static_cast<std::uint8_t>(~kSettlerInSlot);
    settler.x = building.door_x;
    settler.y = building.door_y;
    settler.direction = kStateLeftSlot;
}

// Purpose: Moves a settler onto the first of the two special tiles of its building (probably the building's
// main tile, where work happens). CGameData::MoveSettlerToBuildingTileA (0x50de90).
void __fastcall CGameData_MoveSettlerToBuildingTileA(CGameData* world, void*,
                                                              std::uint32_t settler) {
    MoveSettlerToBuildingTile(world, settler, kTileA);
}

// Purpose: Moves a settler onto the second special tile of its building (probably the door/flag tile).
// CGameData::MoveSettlerToBuildingTileB (0x50df40).
void __fastcall CGameData_MoveSettlerToBuildingTileB(CGameData* world, void*,
                                                              std::uint32_t settler) {
    MoveSettlerToBuildingTile(world, settler, kTileB);
}

S3RE_HOOK(0x004d9940, CGameData_RemoveBuildingFromTiles, decltype(&CGameData_RemoveBuildingFromTiles),
          Original_CGameData_RemoveBuildingFromTiles, CGameData_RemoveBuildingFromTiles);
S3RE_HOOK(0x0050cc10, CGameData_LeaveBuildingSlot, decltype(&CGameData_LeaveBuildingSlot), Original_CGameData_LeaveBuildingSlot,
          CGameData_LeaveBuildingSlot);
S3RE_HOOK(0x0050de90, CGameData_MoveSettlerToBuildingTileA, decltype(&CGameData_MoveSettlerToBuildingTileA),
          Original_CGameData_MoveSettlerToBuildingTileA, CGameData_MoveSettlerToBuildingTileA);
S3RE_HOOK(0x0050df40, CGameData_MoveSettlerToBuildingTileB, decltype(&CGameData_MoveSettlerToBuildingTileB),
          Original_CGameData_MoveSettlerToBuildingTileB, CGameData_MoveSettlerToBuildingTileB);

}  // namespace s3re::game
