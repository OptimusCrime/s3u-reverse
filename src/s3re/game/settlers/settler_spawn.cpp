// Creating settlers and placing them (UpdateSettlers callees, package B).
//
// CGameData::SpawnSettlersAround (0x0050cb20): (count, type, player, x, y):
//   walks the offset table from entry 0 (nearest first) until `count`
//   settlers are made: a tile on the map (signed compares with the map
//   size) without a settler, with terrain >= 0x10 (land), none of the tile
//   flags 0x0f and owned by `player` (byte compared with the full dword)
//   gets CreateSettler(tx, ty, type, player). For each one whose type
//   class (S3.EXE 0x658f64) is Civilian (0) or 10..29 the player's counter +0xcc
//   (Player::population_limit_base) grows by one. No limit on the walk (callers
//   make sure there is room). EAX: callers don't use it. ret 0x14.
//   Callers: UpdateSettlers, 0x506cf0.
// CGameData::EnterBuildingSlot (0x0050ccb0): (settler): the counterpart of
//   LeaveBuildingSlot 0x50cc10. Unless the settler is in a slot already
//   (flag 0x40 of +0x14), it takes the first tile without a settler in the
//   building's row (x + 1, x + 2, ... at the building's y): slot byte +0x15
//   = (tile x - building x - 1) + (building byte +0x7 << 5), plus 8 for
//   the large tower (type 16, 0x10) or 16 for the castle (18, 0x12) (small
//   tower 15, 0x0f: nothing added),
//   flag 0x40 set, position = that tile, dword +0x8 = 2, and the tile's
//   settler word = the settler. EAX: callers don't use it. ret 4.
//   Callers: UpdateSettlers, the map loader 0x4fd540.
// CGameData::CreateSevenTileUnit (0x0050dd20): (type, player, x, y): a
//   settler of `type` at (x, y) with slot byte +0x15 = 6, and six settlers
//   of type 42 (0x2a, parts) at (x+1, y), (x+1, y+1), (x, y+1), (x-1, y),
//   (x-1, y-1), (x, y-1), each with job 304 (0x130); word +0x20 of the main
//   settler and of each part but the last holds the next part (a chain).
//   Big units that cover seven tiles (the catapult, type 41, stands on
//   seven tiles in WalkSettler); the jobs CatapultProduction and
//   GongProduction and the map loader call it.
//   EAX: callers don't use it. ret 0x10.
// CGameData::SpawnSettlersOnWater (0x0050dc10): (count, type, player, x,
//   y): like SpawnSettlersAround, but on water: walks offset entries 0..19989
//   from (x, y) (no bounds check on the candidate tile itself) until `count`
//   settlers are made; a candidate whose tile area (+0x14) is a water body
//   (>= 0x8000) gets CreateSettler(tx, ty, type, player) unless one of the
//   neighbours at offset entries 0.. while their distance is below 10
//   (signed; none at all if entry 0's distance is 10 or more) is on the map
//   (unsigned compares) and holds a settler. count 0 makes nothing. No
//   population counter. EAX: the only caller (LoadMap, ship settler types
//   0x2b/0x2c) doesn't use it. ret 0x14.
// CGameData::SetSoldierAnimationInBuilding (0x0050e140): (settler):
//   SetSettlerAnimation(settler, kind) with kind 293 (0x125), or 294..301
//   (0x126..0x12d) for the soldier types Swordsman2, Swordsman3, Bowman1,
//   Bowman2, Bowman3, Pikeman1, Pikeman2, Pikeman3 (the others, e.g.
//   Swordsman1, get 293); +9 in a large tower (type 16), +18 in a castle
//   (18); +27 for building byte +0x7 (race) == 1 (Egyptian), +54 for 2
//   (Asian): 27 kinds per race.
//   EAX = SetSettlerAnimation's. ret 4.
// CGameData::SetSettlerSavedAnimation (0x0050e320): (settler, kind): like
//   SetSettlerAnimation, but into the saved pair: dword +0x1c = animation
//   id 0x6a8060[kind * 4 + race], word +0x20 = CGraphicsData_SequenceFrameCount(id) - 1
//   on the graphics object [0x7a8010]. EAX = FrameCount - 1. ret 8.
// All thiscall (ECX = world).

#include "game/enums/races.h"
#include "game/enums/settler_types.h"
#include "game/enums/buildings.h"
#include "game/enums/job_ids.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/raw.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <vector>

namespace s3re::game {

std::uint16_t __fastcall CGraphicsData_SequenceFrameCount(gfx::CGraphicsData* self, void* edx, std::uint32_t id);
void __fastcall CGameData_SetSettlerAnimation(CGameData* world, void* edx, std::uint32_t settler,
                                                       std::uint32_t kind);

namespace {

using layout::Building;
using layout::MapOffset;
using layout::Player;
using layout::Settler;
using layout::Tile;

using B = BuildingType;
using S = SettlerType;

constexpr std::uint8_t kSettlerInSlot = 0x40;  // Settler::flags

// Terrain values below 0x10 are water (re/structs.md "Tile").
constexpr std::uint8_t kFirstLandTerrain = 0x10;
// Tile flags that rule out a new settler: blocked, 0x02, 0x04, footprint.
constexpr std::uint8_t kTileFlagsNoSpawn = 0x0f;

// The classes SpawnSettlersAround counts as inhabitants: Civilian and 10..29
// (thief, geologist, pioneer, mage).
constexpr std::int32_t kFirstSpecialistClass = 10;
constexpr std::int32_t kLastSpecialistClass = 29;

// SpawnSettlersOnWater: how many offset entries it tries, and how near
// another settler may be.
constexpr std::uint32_t kWaterSpawnOffsets = 19990;
constexpr std::int32_t kWaterSpawnClearDistance = 10;

// A settler in its building's slot faces direction 2.
constexpr std::uint32_t kSlotDirection = 2;
// Slot byte: the building's race in bits 5..7, the row position below it,
// shifted by 8 in the large tower and 16 in the castle.
constexpr std::uint32_t kSlotRaceShift = 5;
constexpr std::uint8_t kLargeTowerSlotBase = 8;
constexpr std::uint8_t kCastleSlotBase = 16;

// The seven-tile unit: the main settler's slot byte and its six parts.
constexpr std::uint8_t kSevenTileMainSlot = 6;
constexpr std::uint32_t kPartType = Value(S::Type42);
constexpr SettlerJob kPartJob = SettlerJob::SevenTileUnitPart;

// SetSoldierAnimationInBuilding: animation kinds (index into 0x6a8060, four
// races each). 293 for other soldiers, then one per soldier type; the
// building's size and race add an offset.
constexpr std::uint32_t kSoldierInBuildingAnimation = 293;  // 0x125
constexpr S kSoldierAnimationOrder[] = {S::Swordsman2, S::Swordsman3, S::Bowman1, S::Bowman2,
                                        S::Bowman3,    S::Pikeman1,   S::Pikeman2, S::Pikeman3};
constexpr std::uint32_t kLargeTowerAnimationOffset = 9;
constexpr std::uint32_t kCastleAnimationOffset = 18;
constexpr std::uint32_t kAnimationsPerRace = 27;

// g_settlerAnimations holds one id per animation kind and race.
constexpr std::uint32_t kAnimationRaces = 4;

}  // namespace

using SpawnFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t count, std::uint32_t type,
                                           std::uint32_t player, std::uint32_t x, std::uint32_t y);
using SettlerFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t settler);
using SevenTileFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t type,
                                               std::uint32_t player, std::uint32_t x, std::uint32_t y);
using SettlerKindFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t settler,
                                                 std::uint32_t kind);

// Purpose: Creates a number of new settlers of one type for a player on free land of that player near a
// place (probably new inhabitants from a residence, or the start settlers).
void __fastcall CGameData_SpawnSettlersAround(CGameData* world, void*, std::uint32_t count,
                                                       std::uint32_t type, std::uint32_t player, std::uint32_t x,
                                                       std::uint32_t y) {
    std::uint32_t remaining = count;
    for (const MapOffset* offset = world->offsets; remaining != 0; ++offset) {
        const auto tx = static_cast<std::int32_t>(offset->dx + x);
        const auto ty = static_cast<std::int32_t>(offset->dy + y);
        const auto size = static_cast<std::int32_t>(world->map_size);
        if (tx < 0 || tx >= size || ty < 0 || ty >= size) {
            continue;
        }
        const Tile& tile = TileAtOffset(world, TileOffset(tx, ty));
        if (tile.settler != 0 || tile.terrain < kFirstLandTerrain || (tile.flags & kTileFlagsNoSpawn) != 0 ||
            tile.owner != player) {
            continue;
        }
        CGameData_CreateSettler(world, nullptr, tx, ty, type, player);
        --remaining;
        const std::int32_t typeClass = g_settlerTypeClass[type];
        if (typeClass == Value(SettlerClass::Civilian) ||
            (typeClass >= kFirstSpecialistClass && typeClass <= kLastSpecialistClass)) {
            ++world->players[player].population_limit_base;
        }
    }
}

namespace {

// 0x50dc76..0x50dccd: whether a settler stands on a map tile within the
// clear distance of (x, y). Every entry is checked (no early end).
bool HasSettlerNear(CGameData* world, std::uint32_t x, std::uint32_t y) {
    if (world->offsets[0].distance >= kWaterSpawnClearDistance) {
        return false;
    }
    const std::uint32_t size = world->map_size;
    bool found = false;
    for (const MapOffset* offset = world->offsets;; ++offset) {
        const std::uint32_t nx = offset->dx + x;
        const std::uint32_t ny = offset->dy + y;
        if (nx < size && ny < size && TileAtOffset(world, TileOffset(nx, ny)).settler != 0) {
            found = true;
        }
        if (offset[1].distance >= kWaterSpawnClearDistance) {
            return found;
        }
    }
}

}  // namespace

// Purpose: Places a map's ships (and other water units) when a map is loaded: creates settlers of one type
// on free water tiles near a place, none next to another settler.
void __fastcall CGameData_SpawnSettlersOnWater(CGameData* world, void*, std::uint32_t count,
                                                        std::uint32_t type, std::uint32_t player, std::uint32_t x,
                                                        std::uint32_t y) {
    std::uint32_t remaining = count;
    for (std::uint32_t k = 0; remaining != 0 && k != kWaterSpawnOffsets; ++k) {
        const MapOffset& offset = world->offsets[k];
        const std::uint32_t tx = offset.dx + x;
        const std::uint32_t ty = offset.dy + y;
        // The candidate itself is not bounds-checked (0x50dc45).
        if (TileAtOffset(world, TileOffset(tx, ty)).area < layout::kTileAreaWater || HasSettlerNear(world, tx, ty)) {
            continue;
        }
        CGameData_CreateSettler(world, nullptr, tx, ty, type, player);
        --remaining;
    }
}

// Purpose: A worker takes its place inside its building: the first free tile of the building's row
// becomes its spot, and the slot number tells where it is drawn.
void __fastcall CGameData_EnterBuildingSlot(CGameData* world, void*, std::uint32_t settler) {
    Settler& worker = world->settlers[settler];
    if ((worker.flags & kSettlerInSlot) != 0) {
        return;
    }
    const Building& building = world->buildings[worker.building];
    const std::uint32_t y = building.y;
    std::uint32_t x = building.x + 1u;
    while (TileAtOffset(world, TileOffset(x, y)).settler != 0) {
        ++x;
    }
    const auto position = static_cast<std::uint8_t>(x - building.x - 1);
    std::uint8_t slot = static_cast<std::uint8_t>((Value(building.race) << kSlotRaceShift) + position);
    if (building.art == B::LargeTower) {
        slot = static_cast<std::uint8_t>(slot + kLargeTowerSlotBase);
    } else if (building.art == B::Castle) {
        slot = static_cast<std::uint8_t>(slot + kCastleSlotBase);
    }
    worker.slot = slot;
    worker.flags |= kSettlerInSlot;
    worker.x = static_cast<std::uint16_t>(x);
    worker.y = static_cast<std::uint16_t>(y);
    worker.direction = kSlotDirection;
    TileAtOffset(world, TileOffset(x, y)).settler = static_cast<std::uint16_t>(settler);
}

// Purpose: Creates a unit that covers seven tiles: a main settler and six part settlers around it, linked
// in a chain (the catapult, and probably what the gong workshop makes).
void __fastcall CGameData_CreateSevenTileUnit(CGameData* world, void*, std::uint32_t type,
                                                       std::uint32_t player, std::uint32_t x, std::uint32_t y) {
    const std::uint32_t main = CGameData_CreateSettler(world, nullptr, x, y, type, player);
    world->settlers[main].slot = kSevenTileMainSlot;
    struct Step {
        std::int32_t dx, dy;
    };
    static constexpr Step kParts[] = {{1, 0}, {1, 1}, {0, 1}, {-1, 0}, {-1, -1}, {0, -1}};
    std::uint32_t previous = main;
    for (const Step& step : kParts) {
        const std::uint32_t part = CGameData_CreateSettler(world, nullptr, x + step.dx, y + step.dy, kPartType, player);
        world->settlers[previous].saved_counter = static_cast<std::uint16_t>(part);  // +0x20: the next part
        world->settlers[part].job = kPartJob;
        previous = part;
    }
}

// Purpose: Shows a soldier inside a military building with the animation for its kind of soldier, the
// building's size and the race.
void __fastcall CGameData_SetSoldierAnimationInBuilding(CGameData* world, void*, std::uint32_t settler) {
    const Settler& soldier = world->settlers[settler];
    std::uint32_t kind = kSoldierInBuildingAnimation;
    for (std::uint32_t k = 0; k < std::size(kSoldierAnimationOrder); ++k) {
        if (soldier.art == kSoldierAnimationOrder[k]) {
            kind = kSoldierInBuildingAnimation + 1 + k;
        }
    }
    const Building& building = world->buildings[soldier.building];
    if (building.art == B::LargeTower) {
        kind += kLargeTowerAnimationOffset;
    }
    if (building.art == B::Castle) {
        kind += kCastleAnimationOffset;
    }
    // The byte compares of the original: values above 3 add nothing.
    if (building.race == Race::Egyptian) {
        kind += kAnimationsPerRace;
    }
    if (building.race == Race::Asian) {
        kind += 2 * kAnimationsPerRace;
    }
    CGameData_SetSettlerAnimation(world, nullptr, settler, kind);
}

// Purpose: Prepares the animation a settler goes back to after an interruption (e.g. after a pause in
// its work): the animation id and its frame count are stored in the saved fields.
void __fastcall CGameData_SetSettlerSavedAnimation(CGameData* world, void*, std::uint32_t settler,
                                                            std::uint32_t kind) {
    Settler& record = world->settlers[settler];
    // The original reads the table twice.
    record.saved_animation = g_settlerAnimations[Value(record.race) + kind * kAnimationRaces];
    record.saved_counter = static_cast<std::uint16_t>(
        CGraphicsData_SequenceFrameCount(g_gfxData.get(), nullptr, g_settlerAnimations[Value(record.race) + kind * kAnimationRaces]) - 1);
}

S3RE_HOOK(0x0050cb20, CGameData_SpawnSettlersAround, decltype(&CGameData_SpawnSettlersAround), Original_CGameData_SpawnSettlersAround,
          CGameData_SpawnSettlersAround);
S3RE_HOOK(0x0050ccb0, CGameData_EnterBuildingSlot, decltype(&CGameData_EnterBuildingSlot), Original_CGameData_EnterBuildingSlot,
          CGameData_EnterBuildingSlot);
S3RE_HOOK(0x0050dd20, CGameData_CreateSevenTileUnit, decltype(&CGameData_CreateSevenTileUnit), Original_CGameData_CreateSevenTileUnit,
          CGameData_CreateSevenTileUnit);
S3RE_HOOK(0x0050dc10, CGameData_SpawnSettlersOnWater, decltype(&CGameData_SpawnSettlersOnWater), Original_CGameData_SpawnSettlersOnWater,
          CGameData_SpawnSettlersOnWater);
S3RE_HOOK(0x0050e140, CGameData_SetSoldierAnimationInBuilding, decltype(&CGameData_SetSoldierAnimationInBuilding),
          Original_CGameData_SetSoldierAnimationInBuilding, CGameData_SetSoldierAnimationInBuilding);
S3RE_HOOK(0x0050e320, CGameData_SetSettlerSavedAnimation, decltype(&CGameData_SetSettlerSavedAnimation), Original_CGameData_SetSettlerSavedAnimation,
          CGameData_SetSettlerSavedAnimation);

}  // namespace s3re::game
