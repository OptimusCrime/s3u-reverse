// Tile references of buildings and settlers: a building has its own tile (x, y; "tile A") and its door (door_x, door_y; "tile
// B").

#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <initializer_list>

namespace s3re::game {

namespace {

using layout::Building;
using layout::Settler;
using layout::Tile;

constexpr std::uint8_t kUnusedRecord = 0xff;   // Building::owner of a free record
constexpr std::uint8_t kSettlerInSlot = 0x40;  // Settler::flags: inside one of its building's slots
constexpr std::uint8_t kSlotOffsetMask = 7;    // Settler::slot: low 3 bits are the slot's x offset
constexpr std::uint32_t kStateLeftSlot = 2;    // Settler::direction after leaving a slot

std::uint32_t TileIndex(std::uint32_t x, std::uint32_t y) {
    return x * static_cast<std::uint32_t>(layout::kMapRowTiles) + y;
}
// Tile (x, y) (wrapping).
Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) { return TileAtOffset(world, TileOffset(x, y)); }

// One of a building's two tiles: A = (x, y), B = (door_x, door_y).
struct BuildingTile {
    std::uint16_t Building::* x;
    std::uint16_t Building::* y;
};
constexpr BuildingTile kTileA = {&Building::x, &Building::y};
constexpr BuildingTile kTileB = {&Building::door_x, &Building::door_y};

// 0x50de90 / CGameData::MoveSettlerToBuildingTileB: both functions are this body with tile A or B.
std::uint32_t MoveSettlerToBuildingTile(CGameData* world, std::uint32_t settlerId, BuildingTile tile) {
    Settler& settler = world->settlers[settlerId];
    TileAt(world, settler.x, settler.y).settler = 0;
    settler.x = world->buildings[settler.building].*tile.x;
    const std::uint16_t y = world->buildings[settler.building].*tile.y;  // re-reads the building number
    settler.y = y;
    const std::uint32_t index = TileIndex(settler.x, y);
    TileAtOffset(world, static_cast<std::uint32_t>(offsetof(CGameData, tiles)) + index * kTileBytes).settler =
        static_cast<std::uint16_t>(settlerId);
    return index * 3;
}

}  // namespace

// 0x4d9940: Removes a building from the map: its tiles no longer point to it and it no longer belongs to a player. Used
// when a building is destroyed or torn down.
void CGameData::RemoveBuildingFromTiles(std::uint32_t buildingId) {
    Building& building = buildings[buildingId];
    TileAt(this, building.x, building.y).object_number = 0;
    TileAt(this, building.door_x, building.door_y).object = 0;
    TileAt(this, building.x, building.y).flags &= static_cast<std::uint8_t>(~layout::kTileHasBuilding);
    building.owner = kUnusedRecord;
}

// 0x50cc10: A settler that was inside a building (in one of its slots) leaves it and appears at the building's door.
void CGameData::LeaveBuildingSlot(std::uint32_t settlerId) {
    Settler& settler = settlers[settlerId];
    if ((settler.flags & kSettlerInSlot) == 0) {
        return;
    }
    const Building& building = buildings[settler.building];
    const std::uint32_t slotX = building.x + (settler.slot & kSlotOffsetMask) + 1;
    TileAt(this, slotX, building.y).settler = 0;
    settler.flags &= static_cast<std::uint8_t>(~kSettlerInSlot);
    settler.x = building.door_x;
    settler.y = building.door_y;
    settler.direction = kStateLeftSlot;
}

// 0x50de90: Moves a settler onto the first of the two special tiles of its building (probably the building's main tile,
// where work happens).
void CGameData::MoveSettlerToBuildingTileA(std::uint32_t settler) { MoveSettlerToBuildingTile(this, settler, kTileA); }

// 0x50df40: Moves a settler onto the door tile of its building.
void CGameData::MoveSettlerToBuildingTileB(std::uint32_t settler) { MoveSettlerToBuildingTile(this, settler, kTileB); }

S3RE_METHOD(0x004d9940, CGameData::RemoveBuildingFromTiles);
S3RE_METHOD(0x0050cc10, CGameData::LeaveBuildingSlot);
S3RE_METHOD(0x0050de90, CGameData::MoveSettlerToBuildingTileA);
S3RE_METHOD(0x0050df40, CGameData::MoveSettlerToBuildingTileB);

}  // namespace s3re::game
