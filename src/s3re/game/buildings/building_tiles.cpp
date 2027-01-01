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

// Tile (x, y) (wrapping).
Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) { return TileAtOffset(world, TileOffset(x, y)); }

void MoveSettler(CGameData* world, std::uint32_t number, std::uint16_t x, std::uint16_t y) {
    Settler& settler = world->settlers[number];
    TileAt(world, settler.x, settler.y).settler = 0;
    settler.x = x;
    settler.y = y;
    TileAt(world, x, y).settler = static_cast<std::uint16_t>(number);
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

// 0x50de90: Puts a settler onto the main tile of its building.
void CGameData::MoveSettlerIntoBuilding(std::uint32_t settler) {
    const Building& building = buildings[settlers[settler].building];
    MoveSettler(this, settler, building.x, building.y);
}

// 0x50df40: Puts a settler onto the door tile of its building.
void CGameData::MoveSettlerToDoor(std::uint32_t settler) {
    const Building& building = buildings[settlers[settler].building];
    MoveSettler(this, settler, building.door_x, building.door_y);
}

S3RE_METHOD(0x004d9940, CGameData::RemoveBuildingFromTiles);
S3RE_METHOD(0x0050cc10, CGameData::LeaveBuildingSlot);
S3RE_METHOD(0x0050de90, CGameData::MoveSettlerIntoBuilding);
S3RE_METHOD(0x0050df40, CGameData::MoveSettlerToDoor);

}  // namespace s3re::game
