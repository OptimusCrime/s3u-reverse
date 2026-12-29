// Building sites: where a building may go, how much the ground has to be
// levelled for it, and putting down a new construction site.
//
// Building layouts. S3.EXE's data holds one layout per race and building
// type at 0x6aa170 + (race * 57 + type) * 2400 (600 int32 each; types 1..56
// are filled for all four races). A layout is a header followed by lists of
// (dx, dy) tile offsets from the building's position, each list ended by a
// marker:
//   [0]          a small number (copied to building +0x1c when a site is placed)
//   [1]          construction materials: high byte -> building +0x19, low
//                byte -> +0x1a (compared with the amounts of the site's piles 1
//                and 2, probably boards and stones)
//   0x80000005   (a list not used here)
//   0x80000004   door offset (dx, dy), then more offsets whose object byte
//                is cleared to 0xff for some types (see AddBuildingSite)
//   0x80000000   footprint: the tiles the building stands on; they are
//                levelled to one height. A 0x80000001 inside the list ends
//                the part whose outermost tile per direction gets a stake
//                when the site is placed.
//   0x80000002   border: tiles around the footprint that must be free but
//                keep their height
//   0x80000003   end
//
// CGameData::CheckBuildingSite (0x004d99e0): (x, y, type, player, mode):
//   mode 0 only checks, mode 1 also places the construction site; mode + 2
//   does the same for unowned land (the tiles must belong to nobody, 0xff,
//   instead of the player; used for the start castle). Returns 0 if the
//   building cannot go there, else a size class 1..10 of the earth to move
//   (1: flat; thresholds 30, 70, 120, 180, 250, 330, 420, 510, 600).
//   Checks: x and y in 15..mapSize-16; every footprint and border tile owned,
//   free (flags 0x1/0x4/0x8 clear, object word +0x2 0) and in the same
//   economy area as the building's tile; ground class (terrain high nibble)
//   0x10 for the race group 0 (Romans, Amazons), 0x10/0x40 for the
//   Egyptians, 0x10/0x90 for the Asians. Mines (types 7, 8, 9, 0x1d, 0x25,
//   0x38) only need mountain (0x20) under the building's own tile and are
//   never levelled. The shipyard (0x20) and the harbour (0x21) also need a
//   water tile (terrain byte 4) within distance 20. The levelling plan (PlanSiteLevelling) for the
//   rounded mean height of the footprint must exist.
//   A border tile off the map is only logged (DebugLog "illegal building
//   offset"), as in the original.
//   Placing (mode 1): needs a free levelling slot of the player (30 per
//   player, the site cache at world+0x1196024); AddBuildingSite creates the
//   record; QueuePendingEvent(2, building, 0); every footprint and border
//   tile gets the footprint flag 0x08; per direction sector the outermost
//   stake tile gets object 0x71, the building's tile object 0x70. Mines get
//   buildup 2 (no levelling). Others: building +0x22 = slot, +0x30 = earth
//   amount, +0x1b = min(8, (amount + 16) / 32 + 2) (8-bit arithmetic); the
//   cache slot is marked used and receives the 31x31 target heights (0 where
//   the height stays); tiles whose height changes get flag 0x04 ("being
//   levelled") and building word +0x28 sums |height - target|. ret 0x14.
// CGameData::PlanSiteLevelling (0x004da440): (x, y, type, player, height)
//   plans the levelling in a 31x31 window centred on (x, y): grid H
//   (world+0x1222ed4, cell [i][j] = i * 31 + j for tile (x-15+i, y-15+j))
//   gets the current heights, grid S (world+0x1223295) a state per cell:
//   0 free, 1 to propagate, 2 changed in this round, 100 fixed. Fixed: the
//   window edge, tiles off the map, blocked/footprint tiles (flags 0x1/0x8),
//   tiles not owned by `player`, ground class 0x30, and a tile with flag 0x04
//   together with five of its neighbours. The footprint cells get the target
//   height and state 1. Then rounds over the inner 29x29 cells: a state-1
//   cell becomes fixed and pulls four of its neighbours ((i-1, j-1) and
//   (i, j-1) at most 5 below / 7 above it, (i+1, j+1) and (i, j+1) at most 7
//   below / 5 above) into range; a free neighbour is moved and propagates
//   in the next round, a neighbour in state 1, 2 or 100 that would have to
//   move makes the plan fail. EAX = 0 on failure, else the sum of
//   |planned - current| over the inner cells, or 1 if that is 0. The grids
//   stay as computed (CheckBuildingSite copies H when it places a site).
//   ret 0x14.
// CGameData::AddBuildingSite (0x004dd280): (x, y, player, type): takes the
//   first free building record 1..0xf9e (owner byte 0xff; 0xf9f counts as
//   "none": EAX = 0), raises the high-water mark (world+0x1499e60), and
//   fills it as a construction site: owner, x, y, type, race, buildup 1,
//   +0x18 = 1, materials from the layout (+0x19, +0x1a, their sum +0x1f),
//   +0x32 = the player's countdown +0x84 (decremented; at 60000 or below
//   it restarts at 0xffff), door position +0xa/+0xc, everything else 0.
//   The tile gets the building number (word +0x2, flag 0x20). For some types
//   the object byte of the tiles listed after the door becomes 0xff. Two
//   empty construction piles (goods 1 left of the door, goods 2 right of it,
//   kind 0xfd, CreatePile) go to +0x10/+0x12. +0x0e/+0x14 (work centre):
//   0xff for type 1; the position for types 2, 3, 5, 0x19, 0x1e, 0x33; the
//   position + (4, 8) / (5, 10) / (6, 12) clamped to the map for types 0xe /
//   0x18 / 0x24. EAX = the building. ret 0x10.
// CGameData::IsFreeSmallTowerSite (0x00508420): (player, x, y): 1 if
//   CheckBuildingSite(x, y, 0xf, player, mode 2) is non-zero, else 0. Type
//   0xf is the small tower (250 hit points in BuildingDone; the castle is
//   0x12), so the name "castle site" is probably too narrow: the check uses
//   the small tower's footprint.
//   ret 0xc.
// CGameData::IsGoodStartPosition (0x005081a0): (player, x, y, attempts):
//   0 unless a castle fits (as above); then counts over the offset table
//   (world+0x110a588) around (x, y), tiles off the map skipped: within the
//   first 3000 entries grass (ground class 0x10), trees (objects
//   0x44..0x53), stone (sum of 0x7f - object for 0x73..0x7e) and unowned
//   tiles; within the first 9995 the resource kinds (tile +0x11 high
//   nibble 1 coal, 2 iron, 3 gold, 4 gems, 5 sulfur). Demands by attempts:
//   < 30000: unowned >= 2900, grass >= 2000, trees 20..30, stone 50..100,
//   coal >= 40, iron >= 20, gold >= 10, sulfur >= 5, gems >= 5; < 60000:
//   2500, 1500, trees >= 12, stone >= 30, 30, 15, 5; < 100000: 1500, 1000,
//   5, 15, 20, 10; otherwise anything. EAX 1 or 0. ret 0x10.

#include "game/debug_log.h"
#include "game/enums/buildings.h"
#include "game/enums/directions.h"
#include "game/enums/goods.h"
#include "game/enums/objects.h"
#include "game/enums/piles.h"
#include "game/enums/races.h"
#include "game/enums/resources.h"
#include "game/enums/terrain.h"
#include "game/raw.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/world.h"
#include "hooks.h"
#include "log.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::game {

namespace {

using layout::Building;
using layout::MapOffset;
using layout::PlayerSiteCache;
using layout::Tile;

using B = BuildingType;

constexpr std::uint8_t kFlagBlocked = layout::kTileBlocked;
constexpr std::uint8_t kFlagLevelling = 0x04;  // "being levelled" by a construction site
constexpr std::uint8_t kFlagFootprint = layout::kTileBuildingFootprint;
constexpr std::uint8_t kFlagBuilding = layout::kTileHasBuilding;

constexpr std::uint8_t kNobody = 0xff;  // Tile::owner of unowned land, Building::owner of a free record

// The shipyard and the harbour need kTerrainHarbourWater within this distance.
constexpr std::int32_t kWaterDistance = 20;

// The pending event a new site queues (QueuePendingEvent(2, building, 0)).
constexpr std::uint32_t kEventSitePlaced = 2;

constexpr std::uint32_t kSiteSlots = 30;
// Sites keep this border to the map edge (x and y in 15..mapSize-16).
constexpr std::uint32_t kMapMargin = 15;

// The levelling window: two 31 x 31 byte grids in CGameData::digger_footprints
// (heights at world+0x1222ed4, states at world+0x1223295).
constexpr std::int32_t kGrid = 31;
constexpr std::int32_t kGridCentre = 15;

constexpr std::uint32_t kBuildingLimit = 3999;  // 0xf9f: records 1..3998

constexpr std::uint32_t kLayoutTypes = kBuildingTypeCount;
constexpr std::uint32_t kMarkFootprint = 0x80000000;
constexpr std::uint32_t kMarkNoStakes = 0x80000001;
constexpr std::uint32_t kMarkBorder = 0x80000002;
constexpr std::uint32_t kMarkEnd = 0x80000003;
constexpr std::uint32_t kMarkDoor = 0x80000004;

// The building type IsFreeSmallTowerSite and IsGoodStartPosition check: 0xf is the small tower, not the
// castle (0x12); kept as the original has it.
constexpr std::uint32_t kStartSiteType = Value(B::SmallTower);
constexpr std::uint32_t kModeCheck = 0;
constexpr std::uint32_t kModePlace = 1;
constexpr std::uint32_t kModeUnowned = 2;  // added to the mode: the land must belong to nobody

// The size classes CheckBuildingSite returns.
constexpr std::uint32_t kEarthClasses = 10;

// Ground requirements (CheckBuildingSite).
enum class SiteGroup { kPlain, kEgyptian, kAsian, kMine };

// Tile (x, y); the index wraps in 32 bits like the original's.
Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}

std::uint32_t PlayerRace(CGameData* world, std::uint32_t player) {
    return static_cast<std::uint32_t>(world->players[player].race);
}

// Whether the type argument (a dword; all 32 bits are compared, as in the original) is one of `types`.
bool IsType(std::uint32_t type, std::initializer_list<B> types) {
    for (const B candidate : types) {
        if (type == static_cast<std::uint32_t>(Value(candidate))) {
            return true;
        }
    }
    return false;
}

// The types whose tiles listed after the door lose their landscape object (AddBuildingSite).
bool ClearsObjectsAfterDoor(std::uint32_t type) {
    // 41..50: the Egyptian, Roman and Asian temples, the ballista and cannon workshops, the donkey farm and
    // the large gong.
    if (type >= static_cast<std::uint32_t>(Value(B::Pyramid)) && type <= static_cast<std::uint32_t>(Value(B::LargeGong))) {
        return true;
    }
    return IsType(type, {B::Storehouse, B::Forester, B::LookoutTower, B::SmallTower, B::LargeTower, B::Castle,
                         B::Barracks, B::SmallResidence, B::MediumResidence, B::LargeResidence, B::CatapultWorkshop,
                         B::Shipyard, B::Harbour, B::AmazonSmallTemple, B::AmazonLargeTemple});
}

const std::uint32_t* Layout(std::uint32_t race, std::uint32_t type) {
    return g_buildingLayouts[race * kLayoutTypes + type];
}

// The entry after the first `marker` of the layout.
const std::uint32_t* After(const std::uint32_t* p, std::uint32_t marker) {
    while (*p++ != marker) {
    }
    return p;
}

bool IsMine(std::uint32_t type) {
    return IsType(type, {B::CoalMine, B::IronMine, B::GoldMine, B::GemMine, B::SulfurMine, B::AmazonSulfurMine});
}

// The levelling window: cell [i][j] (index i * 31 + j) is tile
// (x - 15 + i, y - 15 + j). The index may lie outside 0..960 for odd
// layouts; the original's address arithmetic is the same.
std::uint8_t& HeightCell(CGameData* world, std::int32_t cell) {
    return world->digger_footprints[0][cell];
}
std::uint8_t& StateCell(CGameData* world, std::int32_t cell) {
    return world->digger_footprints[1][cell];
}
std::uint8_t& HeightCell(CGameData* world, std::int32_t i, std::int32_t j) {
    return HeightCell(world, i * kGrid + j);
}
std::uint8_t& StateCell(CGameData* world, std::int32_t i, std::int32_t j) {
    return StateCell(world, i * kGrid + j);
}

constexpr std::uint8_t kCellFree = 0;
constexpr std::uint8_t kCellPending = 1;
constexpr std::uint8_t kCellChanged = 2;
constexpr std::uint8_t kCellFixed = 100;

// Height limits between neighbouring cells of the plan.
constexpr std::int32_t kSteep = 5;
constexpr std::int32_t kGentle = 7;

// One neighbour of a cell at height `h` must lie within [h - maxBelow,
// h + maxAbove]. A free neighbour is moved to the limit and propagates in
// the next round; a pending, changed or fixed one fails the plan.
void PullNeighbour(CGameData* world, std::int32_t i, std::int32_t j, std::int32_t h, std::int32_t maxBelow,
                   std::int32_t maxAbove, bool& changed, bool& failed) {
    std::uint8_t& height = HeightCell(world, i, j);
    std::uint8_t& state = StateCell(world, i, j);
    auto pull = [&](std::int32_t target) {
        if (state == kCellFree) {
            state = kCellChanged;
            height = static_cast<std::uint8_t>(target);
            changed = true;
        } else if (state == kCellPending || state == kCellChanged || state == kCellFixed) {
            failed = true;
        }
    };
    if (height + maxBelow < h) {
        pull(h - maxBelow);
    }
    if (height - maxAbove > h) {
        pull(h + maxAbove);
    }
}

}  // namespace

std::uint32_t __fastcall CGameData_CheckBuildingSite(CGameData* world, void* edx, std::uint32_t x, std::uint32_t y,
                                                     std::uint32_t type, std::uint32_t player, std::uint32_t mode);
std::uint32_t __fastcall CGameData_PlanSiteLevelling(CGameData* world, void* edx, std::uint32_t x, std::uint32_t y,
                                                     std::uint32_t type, std::uint32_t player, std::uint32_t height);
std::uint32_t __fastcall CGameData_AddBuildingSite(CGameData* world, void* edx, std::uint32_t x, std::uint32_t y,
                                                   std::uint32_t player, std::uint32_t type);

using CheckBuildingSiteFn = decltype(&CGameData_CheckBuildingSite);
S3RE_HOOK(0x004d99e0, CGameData_CheckBuildingSite, CheckBuildingSiteFn, Original_CGameData_CheckBuildingSite,
          CGameData_CheckBuildingSite);
using PlanSiteLevellingFn = decltype(&CGameData_PlanSiteLevelling);
S3RE_HOOK(0x004da440, CGameData_PlanSiteLevelling, PlanSiteLevellingFn, Original_CGameData_PlanSiteLevelling,
          CGameData_PlanSiteLevelling);
using AddBuildingSiteFn = decltype(&CGameData_AddBuildingSite);
S3RE_HOOK(0x004dd280, CGameData_AddBuildingSite, AddBuildingSiteFn, Original_CGameData_AddBuildingSite,
          CGameData_AddBuildingSite);

// Purpose: Works out how the ground around a planned building has to be
// levelled: the building's tiles get one height and the slopes around them
// are evened out; returns how much earth that moves (0 if impossible).
// Used for the placement preview and when a building site is placed.
// CGameData::PlanSiteLevelling (0x4da440).
std::uint32_t __fastcall CGameData_PlanSiteLevelling(CGameData* world, void* /*edx*/, std::uint32_t x,
                                                     std::uint32_t y, std::uint32_t type, std::uint32_t player,
                                                     std::uint32_t height) {
    std::memset(&StateCell(world, 0, 0), kCellFree, kGrid * kGrid);
    const std::uint32_t mapSize = world->map_size;
    for (std::int32_t j = 0; j < kGrid; ++j) {
        for (std::int32_t i = 0; i < kGrid; ++i) {
            const std::uint32_t tx = x - kGridCentre + i;
            const std::uint32_t ty = y - kGridCentre + j;
            const Tile& tile = TileAt(world, tx, ty);
            HeightCell(world, i, j) = tile.height;
            const bool edge = tx >= mapSize || ty >= mapSize || i == 0 || j == 0 || i == kGrid - 1 || j == kGrid - 1;
            const std::uint8_t flags = tile.flags;
            if (!edge && (flags & kFlagLevelling) != 0) {
                // Another site is levelling this tile: keep it and its neighbours.
                StateCell(world, i, j) = kCellFixed;
                StateCell(world, i + 1, j) = kCellFixed;
                StateCell(world, i - 1, j) = kCellFixed;
                StateCell(world, i, j + 1) = kCellFixed;
                StateCell(world, i, j - 1) = kCellFixed;
                StateCell(world, i + 1, j + 1) = kCellFixed;
                StateCell(world, i - 1, j - 1) = kCellFixed;
            } else if (edge || (flags & (kFlagBlocked | kFlagFootprint)) != 0 || tile.owner != player ||
                       (tile.terrain & kTerrainClassMask) == kTerrainClassShore) {
                StateCell(world, i, j) = kCellFixed;
            }
        }
    }

    // The footprint is levelled to `height`.
    const std::uint32_t* p = After(Layout(PlayerRace(world, player), type), kMarkFootprint);
    while (*p != kMarkBorder) {
        if (*p == kMarkNoStakes) {
            ++p;
        }
        const std::int32_t cell = static_cast<std::int32_t>(p[0]) * kGrid + static_cast<std::int32_t>(p[1]) +
                                  kGridCentre * kGrid + kGridCentre;
        p += 2;
        HeightCell(world, cell) = static_cast<std::uint8_t>(height);
        StateCell(world, cell) = kCellPending;
    }

    // Spread the slope limits outwards until nothing changes.
    bool failed = false;
    for (;;) {
        bool changed = false;
        for (std::int32_t j = 1; j < kGrid - 1; ++j) {
            for (std::int32_t i = 1; i < kGrid - 1; ++i) {
                if (StateCell(world, i, j) != kCellPending) {
                    continue;
                }
                StateCell(world, i, j) = kCellFixed;
                const std::int32_t h = HeightCell(world, i, j);
                // The slope may fall by kSteep or rise by kGentle towards (i-1, j-1) and (i, j-1), and the
                // other way round towards (i+1, j+1) and (i, j+1).
                PullNeighbour(world, i - 1, j - 1, h, kSteep, kGentle, changed, failed);
                PullNeighbour(world, i, j - 1, h, kSteep, kGentle, changed, failed);
                PullNeighbour(world, i + 1, j + 1, h, kGentle, kSteep, changed, failed);
                PullNeighbour(world, i, j + 1, h, kGentle, kSteep, changed, failed);
            }
        }
        for (std::int32_t j = 1; j < kGrid - 1; ++j) {
            for (std::int32_t i = 1; i < kGrid - 1; ++i) {
                if (StateCell(world, i, j) == kCellChanged) {
                    StateCell(world, i, j) = kCellPending;
                }
            }
        }
        if (failed) {
            return 0;
        }
        if (!changed) {
            break;
        }
    }

    std::uint32_t earth = 0;
    for (std::int32_t j = 1; j < kGrid - 1; ++j) {
        for (std::int32_t i = 1; i < kGrid - 1; ++i) {
            const std::int32_t planned = HeightCell(world, i, j);
            const std::int32_t current = TileAt(world, x - kGridCentre + i, y - kGridCentre + j).height;
            earth += static_cast<std::uint32_t>(planned > current ? planned - current : current - planned);
        }
    }
    return earth != 0 ? earth : 1;
}

// Purpose: Creates the record of a new construction site (a building with
// buildup 1) at (x, y) for a player, with its two empty material piles
// next to the door. Returns the building number, 0 if all are in use.
// CGameData::AddBuildingSite (0x4dd280).
std::uint32_t __fastcall CGameData_AddBuildingSite(CGameData* world, void* /*edx*/, std::uint32_t x,
                                                   std::uint32_t y, std::uint32_t player, std::uint32_t type) {
    std::uint32_t building = 1;
    while (world->buildings[building].owner != kNobody && building != kBuildingLimit) {
        ++building;
    }
    if (building == kBuildingLimit) {
        return 0;
    }
    if (building > world->building_high_water) {
        world->building_high_water = building;
    }

    Building& b = world->buildings[building];
    layout::Player& playerRecord = world->players[player];
    const std::uint32_t race = static_cast<std::uint32_t>(playerRecord.race);
    const std::uint32_t* const layout = Layout(race, type);

    b.x = static_cast<std::uint16_t>(x);
    b.y = static_cast<std::uint16_t>(y);
    b.owner = static_cast<std::uint8_t>(player);
    b.race = static_cast<Race>(race);  // the owner's race
    b.art = Truncated<BuildingType>(type);
    b.buildup = 1;  // a construction site
    // Words +0x0e..+0x14.
    b.pile_ring = 0;
    b.piles[0] = 0;
    b.piles[1] = 0;
    b.piles[2] = 0;
    b.digger_slots = 0;
    b.builder_slots = 0;
    b.request_flags = 1;
    b.site.boards_missing = static_cast<std::uint8_t>(static_cast<std::int32_t>(layout[1]) >> 8);  // materials
    b.site.stones_missing = static_cast<std::uint8_t>(layout[1]);
    b.site.diggers = 0;
    b.site.builders = 0;
    b.site.diggers_at_work = 0;
    b.site.builders_at_work = 0;
    b.site.materials_total = static_cast<std::uint8_t>(b.site.boards_missing + b.site.stones_missing);
    b.site.materials_used = 0;
    // Words +0x24..+0x34.
    for (std::uint16_t& word : b.input_amount) {
        word = 0;
    }
    for (std::uint16_t& word : b.input_next) {
        word = 0;
    }
    b.work_x = 0;
    b.work_y = 0;
    b.trade = 0;
    b.ammunition = 0;

    // The player's countdown (int32 +0x84), used as uint32 like the original: it counts down from 65535
    // and restarts there once it reaches 60000.
    constexpr std::uint32_t kStampStart = 0xffff;
    constexpr std::uint32_t kStampRestart = 60000;
    std::uint32_t countdown = static_cast<std::uint32_t>(playerRecord.site_stamp);
    countdown -= 1;
    if (countdown <= kStampRestart) {
        countdown = kStampStart;
    }
    playerRecord.site_stamp = static_cast<std::int32_t>(countdown);
    b.work_y = static_cast<std::uint16_t>(countdown);
    b.worker = 0;

    Tile& tile = TileAt(world, x, y);
    tile.object_number = static_cast<std::uint16_t>(building);
    tile.flags |= kFlagBuilding;

    // The door, then the tiles listed after it (the door included).
    const std::uint32_t* p = After(Layout(Value(b.race), type), kMarkDoor);
    const std::uint16_t doorX = static_cast<std::uint16_t>(p[0] + x);
    const std::uint16_t doorY = static_cast<std::uint16_t>(p[1] + y);
    b.door_x = doorX;
    b.door_y = doorY;
    for (; *p != kMarkFootprint; p += 2) {
        if (ClearsObjectsAfterDoor(type)) {
            TileAt(world, x + p[0], y + p[1]).object = kObjectCleared;
        }
    }

    // Empty construction piles left and right of the door.
    b.piles[0] = static_cast<std::uint16_t>(
        CGameData_CreatePile(world, nullptr, doorX - 1u, doorY, Value(Good::Board), 0, Value(PileKind::Order)));
    b.piles[1] = static_cast<std::uint16_t>(
        CGameData_CreatePile(world, nullptr, doorX + 1u, doorY, Value(Good::Stone), 0, Value(PileKind::Order)));

    // Work centre: words +0x0e (x) and +0x14 (y) of a construction site.
    if (IsType(type, {B::Storehouse})) {
        b.pile_ring = Value(Good::Empty);  // the storehouse's production good (BuildingDone logs it): none yet
        return building;
    }
    if (IsType(type, {B::Woodcutter, B::Stonecutter, B::Forester, B::Fishery, B::Waterworks, B::Apiary})) {
        b.pile_ring = static_cast<std::uint16_t>(x);
        b.piles[2] = static_cast<std::uint16_t>(y);
    }
    // The fields of vineyards, farms and rice farms lie off the building.
    std::int32_t dx = 0;
    std::int32_t dy = 0;
    if (IsType(type, {B::Vineyard})) {
        dx = 4;
        dy = 8;
    } else if (IsType(type, {B::Farm})) {
        dx = 5;
        dy = 10;
    } else if (IsType(type, {B::RiceFarm})) {
        dx = 6;
        dy = 12;
    }
    if (dx != 0) {
        const auto mapSize = static_cast<std::int32_t>(world->map_size);
        std::int32_t cx = static_cast<std::uint16_t>(x) + dx;
        std::int32_t cy = static_cast<std::uint16_t>(y) + dy;
        if (cx >= mapSize) {
            cx = mapSize - 1;
        }
        if (cy >= mapSize) {
            cy = mapSize - 1;
        }
        b.pile_ring = static_cast<std::uint16_t>(cx);
        b.piles[2] = static_cast<std::uint16_t>(cy);
    }
    return building;
}

namespace {

// Whether a footprint or border tile suits the building: owned by `owner`,
// free and in the building's area, on the right ground for the group.
bool TileSuitsSite(const Tile& tile, std::uint32_t owner, std::uint32_t area, SiteGroup group, bool checkGround,
                   bool mineCentre) {
    if (tile.owner != owner) {
        return false;
    }
    const std::uint8_t ground = tile.terrain & kTerrainClassMask;
    switch (group) {
        case SiteGroup::kPlain:
            if (ground != kTerrainClassGrass) {
                return false;
            }
            break;
        case SiteGroup::kEgyptian:
            if (ground != kTerrainClassGrass && ground != kTerrainClassDesert) {
                return false;
            }
            break;
        case SiteGroup::kAsian:
            if (ground != kTerrainClassGrass && ground != kTerrainClassMud) {
                return false;
            }
            break;
        case SiteGroup::kMine:
            // Only the building's own tile must be mountain.
            if (checkGround && mineCentre && ground != kTerrainClassMountain) {
                return false;
            }
            break;
    }
    return (tile.flags & (kFlagBlocked | kFlagLevelling | kFlagFootprint)) == 0 && tile.area == area &&
           tile.object_number == 0;
}

// The size class 1..10 of the earth to move (1: flat).
std::uint32_t EarthClass(std::uint32_t earth) {
    static constexpr std::uint32_t kLimits[kEarthClasses - 1] = {30, 70, 120, 180, 250, 330, 420, 510, 600};
    if (earth == 0) {
        return kEarthClasses;
    }
    for (std::uint32_t k = 0; k < kEarthClasses - 1; ++k) {
        if (earth < kLimits[k]) {
            return k + 1;
        }
    }
    return kEarthClasses;
}

struct Stake {
    std::uint32_t ring;
    std::int32_t dx;
    std::int32_t dy;
};

}  // namespace

// Purpose: Checks whether a player may put a building of a type at (x, y)
// and how much levelling it needs (the size of the placement-preview
// marks); with mode 1 it also places the construction site. Used by the
// placement preview, the build command and the computer players.
// CGameData::CheckBuildingSite (0x4d99e0).
std::uint32_t __fastcall CGameData_CheckBuildingSite(CGameData* world, void* /*edx*/, std::uint32_t x,
                                                     std::uint32_t y, std::uint32_t type, std::uint32_t player,
                                                     std::uint32_t mode) {
    std::uint32_t owner = player;
    if (mode >= kModeUnowned) {
        mode -= kModeUnowned;
        owner = kNobody;
    }
    const std::uint32_t race = PlayerRace(world, player);
    SiteGroup group = SiteGroup::kPlain;
    if (race == static_cast<std::uint32_t>(Race::Egyptian)) {
        group = SiteGroup::kEgyptian;
    } else if (race == static_cast<std::uint32_t>(Race::Asian)) {
        group = SiteGroup::kAsian;
    }
    if (IsMine(type)) {
        group = SiteGroup::kMine;
    }

    const std::uint32_t mapSize = world->map_size;
    if (x < kMapMargin || x > mapSize - (kMapMargin + 1) || y < kMapMargin || y > mapSize - (kMapMargin + 1)) {
        return 0;
    }
    const std::uint32_t area = TileAt(world, x, y).area;

    bool unsuitable = false;
    std::uint32_t heightSum = 0;
    std::uint32_t tileCount = 0;
    const std::uint32_t* p = After(Layout(race, type), kMarkFootprint);
    while (*p != kMarkBorder) {
        if (*p == kMarkNoStakes) {
            ++p;
        }
        const std::int32_t dx = static_cast<std::int32_t>(p[0]);
        const std::int32_t dy = static_cast<std::int32_t>(p[1]);
        p += 2;
        const Tile& tile = TileAt(world, x + dx, y + dy);
        if (!TileSuitsSite(tile, owner, area, group, true, dx == 0 && dy == 0)) {
            unsuitable = true;
        } else if (group != SiteGroup::kMine) {
            heightSum += tile.height;
            ++tileCount;
        }
    }
    for (++p; *p != kMarkEnd; p += 2) {
        const std::int32_t dx = static_cast<std::int32_t>(p[0]);
        const std::int32_t dy = static_cast<std::int32_t>(p[1]);
        const std::uint32_t tx = x + dx;
        const std::uint32_t ty = y + dy;
        if (CGameData_IsOnMap(world, nullptr, tx, ty) == 0) {
            GameDebugLog(texts::kIllegalBuildingOffset, x, y, dx, dy);
        }
        if (!TileSuitsSite(TileAt(world, tx, ty), owner, area, group, false, false)) {
            unsuitable = true;
        }
    }
    if (unsuitable) {
        return 0;
    }

    if (IsType(type, {B::Shipyard, B::Harbour})) {
        // Needs water within distance 20 (the offset table is ordered by distance).
        const MapOffset* entry = world->offsets;
        if (entry->distance > kWaterDistance) {
            return 0;
        }
        bool water = false;
        do {
            const std::int32_t tx = static_cast<std::int32_t>(x) + entry->dx;
            const std::int32_t ty = static_cast<std::int32_t>(y) + entry->dy;
            const std::int32_t size = static_cast<std::int32_t>(mapSize);
            if (tx >= 0 && tx < size && ty >= 0 && ty < size &&
                TileAt(world, static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(ty)).terrain ==
                    kTerrainHarbourWater) {
                water = true;
            }
            ++entry;
        } while (entry->distance <= kWaterDistance);
        if (!water) {
            return 0;
        }
    }

    std::uint32_t earth = 1;  // mines are not levelled
    if (group != SiteGroup::kMine) {
        const std::uint32_t meanHeight = (tileCount / 2 + heightSum) / tileCount;
        earth = CGameData_PlanSiteLevelling(world, nullptr, x, y, type, player, meanHeight);
        if (earth == 0) {
            return 0;
        }
    }
    if (mode != kModePlace) {
        return EarthClass(earth);
    }

    // Place the construction site.
    std::uint32_t slot = 0;
    if (group != SiteGroup::kMine) {
        while (slot < kSiteSlots && world->site_cache[player][slot].valid != 0) {
            ++slot;
        }
        if (slot == kSiteSlots) {
            return 0;
        }
    }
    const std::uint32_t building = CGameData_AddBuildingSite(world, nullptr, x, y, player, type);
    if (building == 0) {
        return 0;
    }
    CGameData_QueuePendingEvent(world, nullptr, kEventSitePlaced, building, 0);

    const std::uint32_t* const layout = Layout(PlayerRace(world, player), type);
    Building& b = world->buildings[building];
    b.site.builders = static_cast<std::uint8_t>(layout[0]);  // +0x1c

    // Footprint and border tiles get the footprint flag; per direction
    // sector the outermost tile of the first part of the footprint gets a stake.
    Stake stakes[kDirectionCount];
    for (Stake& stake : stakes) {
        stake.ring = 0;
    }
    bool stakeCandidates = true;
    for (p = After(layout, kMarkFootprint); *p != kMarkEnd; p += 2) {
        if (*p == kMarkNoStakes) {
            ++p;
            stakeCandidates = false;
        }
        if (*p == kMarkBorder) {
            ++p;
        }
        const std::int32_t dx = static_cast<std::int32_t>(p[0]);
        const std::int32_t dy = static_cast<std::int32_t>(p[1]);
        TileAt(world, x + dx, y + dy).flags |= kFlagFootprint;
        if (!stakeCandidates || (dx == 0 && dy == 0)) {
            continue;
        }
        const MapOffset* entry = world->offsets;
        while (entry->dx != dx || entry->dy != dy) {
            ++entry;
        }
        const auto ring = static_cast<std::uint32_t>(entry->distance);
        const auto sector = static_cast<std::uint32_t>(entry->sector);
        if (ring >= stakes[sector].ring) {
            stakes[sector] = {ring, dx, dy};
        }
    }
    for (const Stake& stake : stakes) {
        if (stake.ring >= 1) {
            TileAt(world, x + stake.dx, y + stake.dy).object = kObjectStake;
        }
    }
    TileAt(world, x, y).object = kObjectSiteCentre;

    if (group == SiteGroup::kMine) {
        b.buildup = 2;  // mines skip the levelling stage
        return EarthClass(earth);
    }

    b.levelling_slot = static_cast<std::uint16_t>(slot);
    b.work_x = static_cast<std::uint16_t>(earth);  // a construction site: the earth to move
    // +0x1b, probably the number of diggers: 2 plus one per 32 units of earth (rounded), at most 8; the
    // original computes it in 8 bits.
    constexpr std::uint8_t kMaxDiggers = 8;
    const std::uint8_t work = static_cast<std::uint8_t>(static_cast<std::uint8_t>((earth + 16) / 32) + 2);
    b.site.diggers = work > kMaxDiggers ? kMaxDiggers : work;

    // The levelling job: target heights where the ground changes.
    PlayerSiteCache& cache = world->site_cache[player][slot];
    cache.valid = 1;
    std::uint16_t moved = b.input_amount[2];  // word +0x28: the height differences
    for (std::int32_t j = 0; j < kGrid; ++j) {
        for (std::int32_t i = 0; i < kGrid; ++i) {
            Tile& tile = TileAt(world, x - kGridCentre + i, y - kGridCentre + j);
            const std::uint8_t target = HeightCell(world, i, j);
            std::uint8_t& cell = cache.grid[i * kGrid + j];
            if (tile.height == target) {
                cell = 0;
                continue;
            }
            tile.flags |= kFlagLevelling;
            cell = target;
            if (target != 0) {
                const std::int32_t difference = tile.height - target;
                moved = static_cast<std::uint16_t>(moved + (difference > 0 ? difference : -difference));
            }
        }
    }
    b.input_amount[2] = moved;
    return EarthClass(earth);
}

std::uint32_t __fastcall CGameData_IsFreeSmallTowerSite(CGameData* world, void* edx, std::uint32_t player,
                                                    std::uint32_t x, std::uint32_t y);
std::uint32_t __fastcall CGameData_IsGoodStartPosition(CGameData* world, void* edx, std::uint32_t player,
                                                       std::uint32_t x, std::uint32_t y, std::uint32_t attempts);

using SmallTowerSiteFn = decltype(&CGameData_IsFreeSmallTowerSite);
S3RE_HOOK(0x00508420, CGameData_IsFreeSmallTowerSite, SmallTowerSiteFn,
          Original_CGameData_IsFreeSmallTowerSite, CGameData_IsFreeSmallTowerSite);
using StartPositionFn = decltype(&CGameData_IsGoodStartPosition);
S3RE_HOOK(0x005081a0, CGameData_IsGoodStartPosition, StartPositionFn, Original_CGameData_IsGoodStartPosition,
          CGameData_IsGoodStartPosition);

// Purpose: Whether a player's castle could stand at (x, y) on land nobody
// owns yet; used when the start positions are chosen (0x5074b0). It checks the small tower's footprint
// (type 0xf), not the castle's. CGameData::IsFreeSmallTowerSite (0x508420).
std::uint32_t __fastcall CGameData_IsFreeSmallTowerSite(CGameData* world, void* /*edx*/, std::uint32_t player,
                                                    std::uint32_t x, std::uint32_t y) {
    return CGameData_CheckBuildingSite(world, nullptr, x, y, kStartSiteType, player, kModeUnowned + kModeCheck) != 0
               ? 1
               : 0;
}

// Purpose: Whether (x, y) is a good random start position for a player
// (0x5074b0, "AddPlayerTowns"): a castle must fit on unowned land and the
// surroundings must offer enough free land, grass, trees, stone and
// resources; the demands drop as the number of attempts grows.
// CGameData::IsGoodStartPosition (0x5081a0).
std::uint32_t __fastcall CGameData_IsGoodStartPosition(CGameData* world, void* /*edx*/, std::uint32_t player,
                                                       std::uint32_t x, std::uint32_t y, std::uint32_t attempts) {
    if (CGameData_CheckBuildingSite(world, nullptr, x, y, kStartSiteType, player, kModeUnowned + kModeCheck) == 0) {
        return 0;
    }
    // Land within the first 3000 offsets (about 31 tiles), resources within 9995.
    constexpr std::uint32_t kLandOffsets = 3000;
    constexpr std::uint32_t kResourceOffsets = 9995;
    std::uint32_t grass = 0;
    std::uint32_t trees = 0;
    std::uint32_t stone = 0;  // stone left: 0x7f - object for objects 0x73..0x7e
    std::uint32_t unowned = 0;
    std::uint32_t coal = 0;
    std::uint32_t iron = 0;
    std::uint32_t gold = 0;
    std::uint32_t sulfur = 0;
    std::uint32_t gems = 0;
    const std::uint32_t mapSize = world->map_size;
    // 0x5081a0..: the counts over the offset table around (x, y).
    for (std::uint32_t k = 0; k < kResourceOffsets; ++k) {
        const std::int32_t dx = world->offsets[k].dx;
        const std::int32_t dy = world->offsets[k].dy;
        const std::uint32_t tx = x + dx;
        const std::uint32_t ty = y + dy;
        if (tx >= mapSize || ty >= mapSize) {
            continue;
        }
        const Tile& tile = TileAt(world, tx, ty);
        if (k < kLandOffsets) {
            if ((tile.terrain & kTerrainClassMask) == kTerrainClassGrass) {
                ++grass;
            }
            const std::uint8_t object = tile.object;
            if (object >= kObjectFirstTree && object <= kObjectLastTree) {
                ++trees;
            }
            if (object >= kObjectFirstStone && object <= kObjectLastStone) {
                stone += kObjectStoneUsedUp - object;
            }
            if (tile.owner == kNobody) {
                ++unowned;
            }
        }
        switch (tile.resources & kResourceKindMask) {
            case kResourceCoal: ++coal; break;
            case kResourceIron: ++iron; break;
            case kResourceGold: ++gold; break;
            case kResourceSulfur: ++sulfur; break;
            case kResourceGems: ++gems; break;
            default: break;
        }
    }
    if (attempts < 30000) {
        return unowned >= 2900 && grass >= 2000 && trees >= 20 && trees <= 30 && stone >= 50 && stone <= 100 &&
                       coal >= 40 && iron >= 20 && gold >= 10 && sulfur >= 5 && gems >= 5
                   ? 1
                   : 0;
    }
    if (attempts < 60000) {
        return unowned >= 2500 && grass >= 1500 && trees >= 12 && stone >= 30 && coal >= 30 && iron >= 15 && gold >= 5
                   ? 1
                   : 0;
    }
    if (attempts < 100000) {
        return unowned >= 1500 && grass >= 1000 && trees >= 5 && stone >= 15 && coal >= 20 && iron >= 10 ? 1 : 0;
    }
    return 1;
}

}  // namespace s3re::game
