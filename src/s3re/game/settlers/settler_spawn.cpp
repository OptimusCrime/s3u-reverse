// Creating settlers and placing them.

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
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <vector>

namespace s3re::game {

namespace {

using layout::Building;
using layout::MapOffset;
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
constexpr S kSoldierAnimationOrder[] = {S::Swordsman2, S::Swordsman3, S::Bowman1,  S::Bowman2,
                                        S::Bowman3,    S::Pikeman1,   S::Pikeman2, S::Pikeman3};
constexpr std::uint32_t kLargeTowerAnimationOffset = 9;
constexpr std::uint32_t kCastleAnimationOffset = 18;
constexpr std::uint32_t kAnimationsPerRace = 27;

// g_settlerAnimations holds one id per animation kind and race.
constexpr std::uint32_t kAnimationRaces = 4;

}  // namespace

// 0x50cb20: Creates a number of new settlers of one type for a player on free land of that player near a place
// (probably new inhabitants from a residence, or the start settlers).
void CGameData::SpawnSettlersAround(std::uint32_t count, std::uint32_t type, std::uint32_t player, std::uint32_t x,
                                    std::uint32_t y) {
    std::uint32_t remaining = count;
    for (const MapOffset* offset = offsets; remaining != 0; ++offset) {
        const auto tx = static_cast<std::int32_t>(offset->dx + x);
        const auto ty = static_cast<std::int32_t>(offset->dy + y);
        const auto size = static_cast<std::int32_t>(map_size);
        if (tx < 0 || tx >= size || ty < 0 || ty >= size) {
            continue;
        }
        const Tile& tile = TileAtOffset(this, TileOffset(tx, ty));
        if (tile.settler != 0 || tile.terrain < kFirstLandTerrain || (tile.flags & kTileFlagsNoSpawn) != 0 ||
            tile.owner != player) {
            continue;
        }
        this->CreateSettler(tx, ty, type, player);
        --remaining;
        const std::int32_t typeClass = g_settlerTypeClass[type];
        if (typeClass == Value(SettlerClass::Civilian) ||
            (typeClass >= kFirstSpecialistClass && typeClass <= kLastSpecialistClass)) {
            ++players[player].population_limit_base;
        }
    }
}

namespace {

// 0x50dc76: whether a settler stands on a map tile within the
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

// 0x50dc10: Places a map's ships (and other water units) when a map is loaded: creates settlers of one type on free
// water tiles near a place, none next to another settler.
void CGameData::SpawnSettlersOnWater(std::uint32_t count, std::uint32_t type, std::uint32_t player, std::uint32_t x,
                                     std::uint32_t y) {
    std::uint32_t remaining = count;
    for (std::uint32_t k = 0; remaining != 0 && k != kWaterSpawnOffsets; ++k) {
        const MapOffset& offset = offsets[k];
        const std::uint32_t tx = offset.dx + x;
        const std::uint32_t ty = offset.dy + y;
        // The candidate itself is not bounds-checked.
        if (TileAtOffset(this, TileOffset(tx, ty)).area < layout::kTileAreaWater || HasSettlerNear(this, tx, ty)) {
            continue;
        }
        this->CreateSettler(tx, ty, type, player);
        --remaining;
    }
}

// 0x50ccb0: A worker takes its place inside its building: the first free tile of the building's row becomes its spot,
// and the slot number tells where it is drawn.
void CGameData::EnterBuildingSlot(std::uint32_t settler) {
    Settler& worker = settlers[settler];
    if ((worker.flags & kSettlerInSlot) != 0) {
        return;
    }
    const Building& building = buildings[worker.building];
    const std::uint32_t y = building.y;
    std::uint32_t x = building.x + 1u;
    while (TileAtOffset(this, TileOffset(x, y)).settler != 0) {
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
    TileAtOffset(this, TileOffset(x, y)).settler = static_cast<std::uint16_t>(settler);
}

// 0x50dd20: Creates a unit that covers seven tiles: a main settler and six part settlers around it, linked in a chain
// (the catapult, and probably what the gong workshop makes).
void CGameData::CreateSevenTileUnit(std::uint32_t type, std::uint32_t player, std::uint32_t x, std::uint32_t y) {
    const std::uint32_t main = CreateSettler(x, y, type, player);
    settlers[main].slot = kSevenTileMainSlot;
    struct Step {
        std::int32_t dx, dy;
    };
    static constexpr Step kParts[] = {{1, 0}, {1, 1}, {0, 1}, {-1, 0}, {-1, -1}, {0, -1}};
    std::uint32_t previous = main;
    for (const Step& step : kParts) {
        const std::uint32_t part = CreateSettler(x + step.dx, y + step.dy, kPartType, player);
        settlers[previous].saved_counter = static_cast<std::uint16_t>(part);  // +0x20: the next part
        settlers[part].job = kPartJob;
        previous = part;
    }
}

// 0x50e140: Shows a soldier inside a military building with the animation for its kind of soldier, the building's size
// and the race.
void CGameData::SetSoldierAnimationInBuilding(std::uint32_t settler) {
    const Settler& soldier = settlers[settler];
    std::uint32_t kind = kSoldierInBuildingAnimation;
    for (std::uint32_t k = 0; k < std::size(kSoldierAnimationOrder); ++k) {
        if (soldier.art == kSoldierAnimationOrder[k]) {
            kind = kSoldierInBuildingAnimation + 1 + k;
        }
    }
    const Building& building = buildings[soldier.building];
    if (building.art == B::LargeTower) {
        kind += kLargeTowerAnimationOffset;
    }
    if (building.art == B::Castle) {
        kind += kCastleAnimationOffset;
    }
    // (Values above 3 add nothing.)
    if (building.race == Race::Egyptian) {
        kind += kAnimationsPerRace;
    }
    if (building.race == Race::Asian) {
        kind += 2 * kAnimationsPerRace;
    }
    SetSettlerAnimation(settler, kind);
}

// 0x50e320: Prepares the animation a settler goes back to after an interruption (e.g. after a pause in its work): the
// animation id and its frame count are stored in the saved fields.
void CGameData::SetSettlerSavedAnimation(std::uint32_t settler, std::uint32_t kind) {
    Settler& record = settlers[settler];
    // The original reads the table twice.
    record.saved_animation = g_settlerAnimations[Value(record.race) + kind * kAnimationRaces];
    record.saved_counter = static_cast<std::uint16_t>(
        g_gfxData.get()->SequenceFrameCount(g_settlerAnimations[Value(record.race) + kind * kAnimationRaces]) - 1);
}

S3RE_METHOD(0x0050cb20, CGameData::SpawnSettlersAround);
S3RE_METHOD(0x0050ccb0, CGameData::EnterBuildingSlot);
S3RE_METHOD(0x0050dd20, CGameData::CreateSevenTileUnit);
S3RE_METHOD(0x0050dc10, CGameData::SpawnSettlersOnWater);
S3RE_METHOD(0x0050e140, CGameData::SetSoldierAnimationInBuilding);
S3RE_METHOD(0x0050e320, CGameData::SetSettlerSavedAnimation);

}  // namespace s3re::game
