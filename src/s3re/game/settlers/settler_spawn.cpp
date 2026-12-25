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
#include "test/difftest.h"
#include "test/fake_graphics.h"
#include "test/world_buffer.h"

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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kTestSettlers = 0x400;
constexpr std::uint32_t kTestBuildings = 0x100;

template <typename Case>
void Compare(test::Context& ctx, int cases, int checkpointEvery, Case run) {
    test::WorldPair worlds(ctx, sizeof(CGameData));
    worlds.Both([&](CGameData* w) {
        // CreateSettler hands out the first free record: keep the free ones
        // (owner 0xff) at the start of the table.
        for (std::uint32_t s = 1; s < 32000; ++s) {
            w->settlers[s].owner = s < kTestSettlers && (s % 7) != 0 ? 0xff : 1;
        }
        w->settler_high_water = kTestSettlers;
    });
    for (int i = 0; i < cases; ++i) {
        std::uint32_t expected = 0, actual = 0;
        run(worlds, expected, actual);
        if (!S3RE_EXPECT_EQ(expected, actual) || ((i % checkpointEvery == checkpointEvery - 1 || i == cases - 1) &&
                                                  !worlds.Checkpoint(ctx))) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (or one of the %d before it)", i, checkpointEvery - 1);
            return;
        }
    }
}

// The game's offset table: all tiles by TileDistance from (0, 0), nearest first.
void FillOffsetSpiral(test::WorldPair& worlds, std::uint32_t entries) {
    std::uint32_t k = 0;
    for (std::int32_t r = 0; k < entries; ++r) {
        for (std::int32_t dx = -r; dx <= r && k < entries; ++dx) {
            for (std::int32_t dy = -r; dy <= r && k < entries; ++dy) {
                if (TileDistance(0, 0, static_cast<std::uint32_t>(dx), static_cast<std::uint32_t>(dy)) ==
                    static_cast<std::uint32_t>(r)) {
                    worlds.Both([&](CGameData* w) {
                        w->offsets[k].dx = dx;
                        w->offsets[k].dy = dy;
                    });
                    ++k;
                }
            }
        }
    }
}

// Frees the settler records the last case used (so CreateSettler keeps
// finding records below kTestSettlers).
void FreeSettlers(test::WorldPair& worlds) {
    worlds.Both([&](CGameData* w) {
        for (std::uint32_t s = 1; s < kTestSettlers; ++s) {
            if ((s % 7) != 0) {
                w->settlers[s].owner = 0xff;
            }
        }
    });
}

void CompareSpawn(test::Context& ctx, SpawnFn candidate, int cases) {
    Compare(ctx, cases, 16, [&](test::WorldPair& worlds, std::uint32_t&, std::uint32_t&) {
        FillOffsetSpiral(worlds, 400);
        FreeSettlers(worlds);
        const std::uint32_t size = ctx.rng().Chance(1, 4) ? 20 + ctx.rng().Below(40) : 384;
        const std::uint32_t x = ctx.rng().Below(size), y = ctx.rng().Below(size);
        const std::uint32_t player = ctx.rng().Below(4);
        const std::uint32_t type = ctx.rng().Chance(1, 10) ? ctx.rng().Below(0x40) : ctx.rng().Below(0x30);
        std::uint32_t usable = 0;
        for (std::int32_t dx = -10; dx <= 10; ++dx) {
            for (std::int32_t dy = -10; dy <= 10; ++dy) {
                const std::uint32_t tx = x + dx, ty = y + dy;
                if (tx >= size || ty >= size) {
                    continue;
                }
                Tile tile{};
                const bool good = ctx.rng().Chance(1, 2);
                tile.owner = static_cast<std::uint8_t>(good || ctx.rng().Chance(1, 2) ? player : ctx.rng().Below(4));
                tile.terrain = static_cast<std::uint8_t>(good || ctx.rng().Chance(1, 2) ? 0x10 + ctx.rng().Below(0x30)
                                                                                        : ctx.rng().Below(0x20));
                tile.flags = static_cast<std::uint8_t>(good ? ctx.rng().Next32() & 0xf0 : ctx.rng().Next32());
                tile.settler = static_cast<std::uint16_t>(good || ctx.rng().Chance(1, 2) ? 0 : 1 + ctx.rng().Below(100));
                if (TileDistance(0, 0, dx, dy) <= 6 && tile.owner == player && tile.terrain >= 0x10 &&  // noqa-style: terrain classes
                    (tile.flags & 0xf) == 0 && tile.settler == 0) {
                    ++usable;
                }
                worlds.Both([&](CGameData* w) {
                    Tile& t = w->tiles[tx][ty];
                    const std::uint8_t height = t.height;
                    t = tile;
                    t.height = height;
                });
            }
        }
        if (usable == 0) {
            return;
        }
        const std::uint32_t count = 1 + ctx.rng().Below(usable < 6 ? usable : 6);
        worlds.Both([&](CGameData* w) { w->map_size = size; });
        Original_CGameData_SpawnSettlersAround(worlds.original(), nullptr, count, type, player, x, y);
        candidate(worlds.ours(), nullptr, count, type, player, x, y);
    });
}

// Wrong: counts every settler type for the player's counter.
std::uint32_t __fastcall WrongSpawnSettlersAround(CGameData* world, void* edx, std::uint32_t count, std::uint32_t type,
                                                  std::uint32_t player, std::uint32_t x, std::uint32_t y) {
    const std::uint32_t before = world->players[player].population_limit_base;
    CGameData_SpawnSettlersAround(world, edx, count, type, player, x, y);
    world->players[player].population_limit_base = before + count;
    return 0;
}

// Water bodies near (x, y), settlers here and there, offset entries with
// their real distances (the spiral; sometimes a short table: distance 10 from
// some entry on, or already at entry 0).
void CompareSpawnOnWater(test::Context& ctx, SpawnFn candidate, int cases) {
    Compare(ctx, cases, 16, [&](test::WorldPair& worlds, std::uint32_t&, std::uint32_t&) {
        FillOffsetSpiral(worlds, 400);
        const std::uint32_t cut = ctx.rng().Chance(1, 8) ? ctx.rng().Below(40) : 400;
        std::int32_t distances[400];
        for (std::uint32_t k = 0; k < 400; ++k) {
            const MapOffset& o = worlds.original()->offsets[k];
            distances[k] = k >= cut ? 10 + static_cast<std::int32_t>(ctx.rng().Below(3))
                                    : static_cast<std::int32_t>(TileDistance(
                                          0, 0, static_cast<std::uint32_t>(o.dx), static_cast<std::uint32_t>(o.dy)));
        }
        worlds.Both([&](CGameData* w) {
            for (std::uint32_t k = 0; k < 400; ++k) {
                w->offsets[k].distance = distances[k];
            }
        });
        FreeSettlers(worlds);
        const std::uint32_t size = ctx.rng().Chance(1, 4) ? 20 + ctx.rng().Below(40) : 384;
        const std::uint32_t x = ctx.rng().Below(size), y = ctx.rng().Below(size);
        const std::uint32_t player = ctx.rng().Below(4);
        const std::uint32_t type = ctx.rng().Chance(1, 2) ? 0x2b + ctx.rng().Below(2) : ctx.rng().Below(0x30);
        const std::uint32_t waterChance = 1 + ctx.rng().Below(6);
        // No settlers elsewhere on the map (the neighbour checks reach 9
        // tiles past the candidates).
        worlds.Both([&](CGameData* w) {
            for (std::uint32_t tx = 0; tx < size; ++tx) {
                for (std::uint32_t ty = 0; ty < size; ++ty) {
                    w->tiles[tx][ty].settler = 0;
                }
            }
        });
        for (std::int32_t dx = -14; dx <= 14; ++dx) {
            for (std::int32_t dy = -14; dy <= 14; ++dy) {
                const std::uint32_t tx = x + dx, ty = y + dy;
                if (tx >= size || ty >= size) {
                    continue;
                }
                const bool water = ctx.rng().Below(8) < waterChance;
                const auto area = static_cast<std::uint16_t>(water ? 0x8000 + ctx.rng().Below(0x8000)
                                                                   : ctx.rng().Below(0x8000));
                const auto settler =
                    static_cast<std::uint16_t>(ctx.rng().Chance(1, 300) ? 1 + ctx.rng().Below(100) : 0);
                worlds.Both([&](CGameData* w) {
                    w->tiles[tx][ty].area = area;
                    w->tiles[tx][ty].settler = settler;
                });
            }
        }
        const std::uint32_t count = ctx.rng().Chance(1, 10) ? 0 : 1 + ctx.rng().Below(5);
        worlds.Both([&](CGameData* w) { w->map_size = size; });
        Original_CGameData_SpawnSettlersOnWater(worlds.original(), nullptr, count, type, player, x, y);
        candidate(worlds.ours(), nullptr, count, type, player, x, y);
    });
}

// Wrong: ignores the settlers at distance 9 (checks only up to 8).
std::uint32_t __fastcall WrongSpawnSettlersOnWater(CGameData* world, void* edx, std::uint32_t count,
                                                   std::uint32_t type, std::uint32_t player, std::uint32_t x,
                                                   std::uint32_t y) {
    std::int32_t saved[400];
    for (std::uint32_t k = 0; k < 400; ++k) {
        saved[k] = world->offsets[k].distance;
        if (saved[k] == 9) {
            world->offsets[k].distance = 10;
        }
    }
    CGameData_SpawnSettlersOnWater(world, edx, count, type, player, x, y);
    for (std::uint32_t k = 0; k < 400; ++k) {
        world->offsets[k].distance = saved[k];
    }
    return 0;
}

void CompareEnterSlot(test::Context& ctx, SettlerFn candidate, int cases) {
    Compare(ctx, cases, 64, [&](test::WorldPair& worlds, std::uint32_t&, std::uint32_t&) {
        const std::uint32_t settler = 1 + ctx.rng().Below(kTestSettlers);
        const std::uint32_t building = 1 + ctx.rng().Below(kTestBuildings);
        const std::uint32_t bx = 1 + ctx.rng().Below(370), by = 1 + ctx.rng().Below(380);
        static constexpr std::uint8_t kArts[] = {
            Value(B::SmallTower), Value(B::LargeTower), Value(B::Castle), Value(B::Mill), Value(B::Forester)};
        const std::uint8_t art = kArts[ctx.rng().Below(5)];
        const auto race = static_cast<std::uint8_t>(ctx.rng().Chance(1, 8) ? ctx.rng().Next32() : ctx.rng().Below(4));
        const auto flags = static_cast<std::uint8_t>(ctx.rng().Next32() & (ctx.rng().Chance(1, 4) ? 0xff : ~0x40));
        const std::uint32_t taken = ctx.rng().Below(6);
        worlds.Both([&](CGameData* w) {
            Settler& s = w->settlers[settler];
            s.flags = flags;
            s.building = static_cast<std::uint16_t>(building);
            Building& b = w->buildings[building];
            b.x = static_cast<std::uint16_t>(bx);
            b.y = static_cast<std::uint16_t>(by);
            b.art = static_cast<BuildingType>(art);
            b.race = static_cast<Race>(race);
            for (std::uint32_t k = 1; k <= 7; ++k) {
                w->tiles[bx + k][by].settler = static_cast<std::uint16_t>(k <= taken ? 1 + k : 0);
            }
        });
        Original_CGameData_EnterBuildingSlot(worlds.original(), nullptr, settler);
        candidate(worlds.ours(), nullptr, settler);
    });
}

// Wrong: adds 8 for the small tower too.
std::uint32_t __fastcall WrongEnterBuildingSlot(CGameData* world, void* edx, std::uint32_t settler) {
    Building& b = world->buildings[world->settlers[settler].building];
    const std::uint8_t art = Value(b.art);
    if (art == Value(B::SmallTower)) {
        b.art = B::LargeTower;
    }
    CGameData_EnterBuildingSlot(world, edx, settler);
    b.art = static_cast<BuildingType>(art);
    return 0;
}

void CompareSevenTile(test::Context& ctx, SevenTileFn candidate, int cases) {
    Compare(ctx, cases, 16, [&](test::WorldPair& worlds, std::uint32_t&, std::uint32_t&) {
        FreeSettlers(worlds);
        const std::uint32_t x = 1 + ctx.rng().Below(380), y = 1 + ctx.rng().Below(380);
        const std::uint32_t type = ctx.rng().Below(0x40), player = ctx.rng().Below(4);
        Original_CGameData_CreateSevenTileUnit(worlds.original(), nullptr, type, player, x, y);
        candidate(worlds.ours(), nullptr, type, player, x, y);
    });
}

// Wrong: the last part also links to itself.
std::uint32_t __fastcall WrongCreateSevenTileUnit(CGameData* world, void* edx, std::uint32_t type, std::uint32_t player,
                                                  std::uint32_t x, std::uint32_t y) {
    CGameData_CreateSevenTileUnit(world, edx, type, player, x, y);
    const std::uint32_t last = world->tiles[x][y - 1].settler;
    world->settlers[last].saved_counter = static_cast<std::uint16_t>(last);
    return 0;
}

void CompareSavedAnimation(test::Context& ctx, SettlerKindFn candidate, int cases) {
    test::FakeGraphics gfx;
    Compare(ctx, cases, 64, [&](test::WorldPair& worlds, std::uint32_t& expected, std::uint32_t& actual) {
        const std::uint32_t settler = ctx.rng().Below(0x7d00);
        const std::uint32_t race = ctx.rng().Below(4);
        const std::uint32_t kind = ctx.rng().Below(0x180);
        if (!gfx.PrepareSprite(ctx, g_settlerAnimations[kind * 4 + race])) {
            return;
        }
        worlds.Both([&](CGameData* w) { w->settlers[settler].race = static_cast<Race>(race); });
        expected = (Original_CGameData_SetSettlerSavedAnimation(worlds.original(), nullptr, settler, kind), 0u);
        actual = candidate(worlds.ours(), nullptr, settler, kind);
    });
}

// Wrong: stores the frame count without the -1.
std::uint32_t __fastcall WrongSetSettlerSavedAnimation(CGameData* world, void* edx, std::uint32_t settler,
                                                       std::uint32_t kind) {
    CGameData_SetSettlerSavedAnimation(world, edx, settler, kind);
    const std::uint32_t result = 0;
    ++world->settlers[settler].saved_counter;
    return result;
}

void CompareSoldierAnimation(test::Context& ctx, SettlerFn candidate, int cases) {
    test::FakeGraphics gfx;
    Compare(ctx, cases, 64, [&](test::WorldPair& worlds, std::uint32_t& expected, std::uint32_t& actual) {
        const std::uint32_t settler = 1 + ctx.rng().Below(kTestSettlers);
        const std::uint32_t building = 1 + ctx.rng().Below(kTestBuildings);
        static constexpr std::uint8_t kTypes[] = {
            Value(S::Swordsman2), Value(S::Swordsman3), Value(S::Bowman1),  Value(S::Bowman2),
            Value(S::Bowman3),    Value(S::Pikeman1),   Value(S::Pikeman2), Value(S::Pikeman3),
            Value(S::Swordsman1), 0x30 /* past the last type */};
        static constexpr std::uint8_t kArts[] = {Value(B::LargeTower), Value(B::Castle), Value(B::Mill),
                                                 Value(B::SmallTower)};
        const std::uint8_t type = kTypes[ctx.rng().Below(10)];
        const std::uint8_t art = kArts[ctx.rng().Below(4)];
        const auto race = static_cast<std::uint8_t>(ctx.rng().Below(3));
        const std::uint8_t settlerRace = static_cast<std::uint8_t>(ctx.rng().Below(4));
        worlds.Both([&](CGameData* w) {
            Settler& s = w->settlers[settler];
            s.art = static_cast<SettlerType>(type);
            s.race = static_cast<Race>(settlerRace);
            s.building = static_cast<std::uint16_t>(building);
            w->buildings[building].art = static_cast<BuildingType>(art);
            w->buildings[building].race = static_cast<Race>(race);
        });
        // The kind the original will use, to prepare the graphics data.
        std::uint32_t kind = kSoldierInBuildingAnimation;
        for (std::uint32_t k = 0; k < std::size(kSoldierAnimationOrder); ++k) {
            if (Value(kSoldierAnimationOrder[k]) == type) {
                kind = kSoldierInBuildingAnimation + 1 + k;
            }
        }
        kind += art == Value(B::LargeTower) ? kLargeTowerAnimationOffset
                : art == Value(B::Castle)   ? kCastleAnimationOffset
                                            : 0;
        kind += race == 1 ? kAnimationsPerRace : race == 2 ? 2 * kAnimationsPerRace : 0;
        if (!gfx.PrepareSprite(ctx, g_settlerAnimations[kind * 4 + settlerRace])) {
            return;
        }
        expected = (Original_CGameData_SetSoldierAnimationInBuilding(worlds.original(), nullptr, settler), 0u);
        actual = candidate(worlds.ours(), nullptr, settler);
    });
}

// Wrong: the race byte 2 of the building adds 27 (as race 1) instead
// of 54. (The graphics data is only prepared for the right kind, so the
// mistake is applied to the result: kind 0x1b lower means a different id.)
std::uint32_t __fastcall WrongSetSoldierAnimationInBuilding(CGameData* world, void* edx, std::uint32_t settler) {
    CGameData_SetSoldierAnimationInBuilding(world, edx, settler);
    const std::uint32_t result = 0;
    Settler& s = world->settlers[settler];
    if (world->buildings[s.building].race == Race::Asian) {
        s.animation = g_settlerAnimations[Value(s.race) + (s.direction == 0 ? 0 : 0)];  // some other id
    }
    return result;
}

}  // namespace

S3RE_TEST(CGameData_SpawnSettlersAround_MatchesOriginal) {
    CompareSpawn(ctx, test::AnyFunction(&CGameData_SpawnSettlersAround), 2000);
}
S3RE_TEST(CGameData_SpawnSettlersAround_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareSpawn(probe, &WrongSpawnSettlersAround, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
S3RE_TEST(CGameData_SpawnSettlersOnWater_MatchesOriginal) {
    CompareSpawnOnWater(ctx, test::AnyFunction(&CGameData_SpawnSettlersOnWater), 1500);
}
S3RE_TEST(CGameData_SpawnSettlersOnWater_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareSpawnOnWater(probe, &WrongSpawnSettlersOnWater, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
S3RE_TEST(CGameData_EnterBuildingSlot_MatchesOriginal) {
    CompareEnterSlot(ctx, test::AnyFunction(&CGameData_EnterBuildingSlot), 10000);
}
S3RE_TEST(CGameData_EnterBuildingSlot_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareEnterSlot(probe, &WrongEnterBuildingSlot, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}
S3RE_TEST(CGameData_CreateSevenTileUnit_MatchesOriginal) {
    CompareSevenTile(ctx, test::AnyFunction(&CGameData_CreateSevenTileUnit), 2000);
}
S3RE_TEST(CGameData_CreateSevenTileUnit_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareSevenTile(probe, &WrongCreateSevenTileUnit, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
S3RE_TEST(CGameData_SetSoldierAnimationInBuilding_MatchesOriginal) {
    CompareSoldierAnimation(ctx, test::AnyFunction(&CGameData_SetSoldierAnimationInBuilding), 5000);
}
S3RE_TEST(CGameData_SetSoldierAnimationInBuilding_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareSoldierAnimation(probe, &WrongSetSoldierAnimationInBuilding, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}
S3RE_TEST(CGameData_SetSettlerSavedAnimation_MatchesOriginal) {
    CompareSavedAnimation(ctx, test::AnyFunction(&CGameData_SetSettlerSavedAnimation), 5000);
}
S3RE_TEST(CGameData_SetSettlerSavedAnimation_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareSavedAnimation(probe, &WrongSetSettlerSavedAnimation, 2000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
