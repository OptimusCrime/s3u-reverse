// Helpers of the command handler CLogicThread::ExecuteCommands (0x535990,
// re/execute_commands.md): the CGameData functions it calls that nothing
// else had reimplemented yet. All thiscall (ECX = world).
//
// CGameData::RecallSiteCarriers (0x004dee20): (building) ret 4. Only for a
//   construction site (buildup != 0): every settler 1..high water (re-read)
//   with an owner whose building (+0x22) is this one and whose job is a
//   carrier job (0xa, 0xb, 0xa9, 0xaa, 0xc, 0xd, 0x50) gets
//   ResetSettlerToIdle. Then, for any building, RemoveBuildingFromAreaRequests.
//   Commands 4 (stop a site), 0xf6 (no priority), and 0x4df8e0.
// CGameData::RecallBuildingCarriers (0x004deec0): (building) ret 4. The same
//   without the site check (command 4 for a finished building). It also
//   reads the building's words +0x10..+0x14 into its argument slot
//   (dead stores, not reproduced).
// CGameData::RecallCarriersOfOtherSites (0x004df8e0): (building) ret 4. For
//   every building 1..high water (re-read) of the same owner whose door tile
//   is in the same area as this building's door tile, that is a site
//   (+0x21 != 0) with request flag 0x01 and none of the request bits 0x1e:
//   RecallSiteCarriers. Command 0xf5 (give a site priority) calls it after
//   setting all request bits of the chosen site, so the other sites of the
//   area lose their carriers. The owner is re-read per building, the area
//   once. EAX unused.
// CGameData::ChangePileGood (0x004dfb40): (pile, good) ret 8. Only for a pile
//   with amount 0 and nothing coming (+0x3): a pile that has a goods type
//   (not 0xff) becomes empty (MakePileEmpty); then, unless good is 0xff,
//   SetPileGood(pile, good). Command 0x1c (storehouse goods). EAX unused.
// CGameData::SetPromotionCost (0x00508450): (player) ret 4. The mana cost of
//   the player's next soldier promotion (Player +0xb4) from the number of
//   promotions so far (sum of the soldier levels +0xb8/+0xbc/+0xc0): 10, 20,
//   30, 50, 60, 30 for 0..5, else -1. EAX = that sum. Command 0x18.
// CGameData::PlaceDockLine (0x004db710): (building, x, y) ret 0xc. A shipyard
//   (0x20) or harbour (0x21) gets its dock line near the tile the player
//   chose: of the 91 offset tiles around (x, y) (MapOffset table), those on
//   the map with terrain 5 (water) and no line marker (object 0x72) within
//   the offsets of distance < 10 are start candidates; from each, in each of
//   the 6 directions, up to 7 steps: the first shore tile (terrain 0x30) in
//   the building's door area ends the walk and is a result (the nearest to
//   the door by TileDistance, unsigned, wins; ties keep the first), a shore
//   tile of another area ends the walk too. With a result: from the start
//   tile step on while the tile's area word is not 0, one more step gives the
//   work tile (+0x30/+0x32) and the direction (+0x22); from there step on to
//   the shore, and back from the shore to the work tile (opposite direction)
//   every tile gets OpenDockLineTile(x, y, owner). EAX unused.
// CGameData::OpenDockLineTile (0x004dbab0): (x, y, player) ret 0xc: if the
//   tile has an owner, ClearTileOwner; SetOwnerOfFreeTile(x, y, player);
//   UnblockTile; object = 0x72 (the line marker). Only PlaceDockLine.
// CGameData::ResetAreaConditionCounters (0x0051bc20): (area, kind) ret 8.
//   Command 0x11 switches an area setting (Area +0x245[kind], 1..50) and
//   then clears the area's counters (+0x278, words) of every kind in the same
//   group (table below). EAX = 0, or the kind if it is in no group.
//
// Callees go through their S3.EXE addresses (all verified replacements).

#include "game/call.h"
#include "game/enums/job_ids.h"
#include "game/enums/objects.h"
#include "game/enums/terrain.h"
#include "game/replacements.h"
#include "game/world.h"
#include "hooks.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <vector>

namespace s3re::game {

namespace {

using layout::Area;
using layout::Building;
using layout::Pile;
using layout::Player;
using layout::Settler;
using layout::Tile;
using Job = SettlerJob;

constexpr std::uint8_t kFree = 0xff;     // owner byte of an unused record / unowned tile
constexpr Good kNoGood = Good::Empty;  // Pile::good of a pile without a goods type
constexpr std::uint8_t kTerrainWater = kTerrainWater5;

// Request bits of Building::request_flags (building_flags.cpp).
constexpr std::uint8_t kRequestsEnabled = 0x01;
constexpr std::uint8_t kRequestBits = 0x1e;

S3RE_CODE_CONSTANT std::uintptr_t kResetSettlerToIdle = S3RE_CODE(0x0050cf50, CGameData_ResetSettlerToIdle);
S3RE_CODE_CONSTANT std::uintptr_t kRemoveBuildingFromAreaRequests = S3RE_CODE(0x004def80, CGameData_RemoveBuildingFromAreaRequests);
S3RE_CODE_CONSTANT std::uintptr_t kRecallSiteCarriers = S3RE_CODE(0x004dee20, CGameData_RecallSiteCarriers);
S3RE_CODE_CONSTANT std::uintptr_t kMakePileEmpty = S3RE_CODE(0x00506080, CGameData_MakePileEmpty);
S3RE_CODE_CONSTANT std::uintptr_t kSetPileGood = S3RE_CODE(0x005061b0, CGameData_SetPileGood);
S3RE_CODE_CONSTANT std::uintptr_t kNeighbourX = S3RE_CODE(0x00503700, NeighbourX);
S3RE_CODE_CONSTANT std::uintptr_t kNeighbourY = S3RE_CODE(0x00503730, NeighbourY);
S3RE_CODE_CONSTANT std::uintptr_t kTileDistance = S3RE_CODE(0x004ff320, TileDistance);
S3RE_CODE_CONSTANT std::uintptr_t kClearTileOwner = S3RE_CODE(0x0051b640, CGameData_ClearTileOwner);
S3RE_CODE_CONSTANT std::uintptr_t kSetOwnerOfFreeTile = S3RE_CODE(0x0051b5d0, CGameData_SetOwnerOfFreeTile);
S3RE_CODE_CONSTANT std::uintptr_t kUnblockTile = S3RE_CODE(0x0051b770, CGameData_UnblockTile);
S3RE_CODE_CONSTANT std::uintptr_t kOpenDockLineTile = S3RE_CODE(0x004dbab0, CGameData_OpenDockLineTile);

Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}

// Carrier jobs that bring goods to or fetch them from a building.
bool IsCarrierJob(Job job) {
    switch (job) {
    case Job::CarrierWalkToPile:
    case Job::CarrierAtPile:
    case Job::CarrierPickUp:
    case Job::CarrierLeavePile:
    case Job::CarrierWalkToBuilding:
    case Job::CarrierAtBuilding:
    case Job::CarrierDeliver:
        return true;
    default:
        return false;
    }
}

// 0x4dee4f..0x4deeb2: carriers of the building go idle, then the building leaves the area's request lists.
void RecallCarriers(CGameData* world, std::uint32_t building) {
    for (std::uint32_t n = 1; n <= world->settler_high_water; ++n) {
        const Settler& settler = world->settlers[n];
        if (settler.owner != kFree && settler.building == building && IsCarrierJob(settler.job)) {
            world->ResetSettlerToIdle(n);
        }
    }
    world->RemoveBuildingFromAreaRequests(building);
}

}  // namespace

// Purpose: Sends the carriers working for a construction site back to idle and withdraws its goods requests
// (the player stopped the site, or another site got priority).
void __fastcall CGameData_RecallSiteCarriers(CGameData* world, void*, std::uint32_t building) {
    if (world->buildings[building].buildup == 0) {
        world->RemoveBuildingFromAreaRequests(building);
        return;
    }
    RecallCarriers(world, building);
}

// Purpose: Sends the carriers working for a building back to idle and withdraws its goods requests (the
// player stopped the building's work).
void __fastcall CGameData_RecallBuildingCarriers(CGameData* world, void*, std::uint32_t building) {
    RecallCarriers(world, building);
}

// Purpose: When the player gives one construction site priority, the other waiting sites of the same economy
// area lose their carriers, so the materials go to the chosen site first (probably).
void __fastcall CGameData_RecallCarriersOfOtherSites(CGameData* world, void*, std::uint32_t building) {
    const Building& chosen = world->buildings[building];
    const std::uint16_t area = world->tiles[chosen.door_x][chosen.door_y].area;
    for (std::uint32_t n = 1; n <= world->building_high_water; ++n) {
        const Building& other = world->buildings[n];
        if (other.owner == chosen.owner && world->tiles[other.door_x][other.door_y].area == area &&
            other.buildup != 0 && (other.request_flags & kRequestsEnabled) != 0 &&
            (other.request_flags & kRequestBits) == 0) {
            world->RecallSiteCarriers(n);
        }
    }
}

// Purpose: Changes which goods an empty storehouse pile takes (or makes it take none), as the player set it
// in the storehouse menu (probably).
void __fastcall CGameData_ChangePileGood(CGameData* world, void*, std::uint32_t pile, std::uint32_t good) {
    const Pile& record = world->piles[pile];
    if (record.amount != 0 || record.coming != 0) {
        return;
    }
    const auto newGood = Truncated<Good>(good);
    if (record.good != kNoGood) {
        world->MakePileEmpty(pile);
    }
    if (newGood != kNoGood) {
        world->SetPileGood(pile, good);
    }
}

// Purpose: Sets the mana price of the player's next soldier promotion, which rises with the promotions bought.
void __fastcall CGameData_SetPromotionCost(CGameData* world, void*, std::uint32_t player) {
    static constexpr std::int32_t kCostByPromotions[] = {10, 20, 30, 50, 60, 30};
    constexpr std::int32_t kNoMorePromotions = -1;
    Player& record = world->players[player];
    // The soldier levels (swords, bows, pikes) and the price.
    const auto promotions = static_cast<std::int32_t>(static_cast<std::uint32_t>(record.soldier_levels[2]) +
                                                      static_cast<std::uint32_t>(record.soldier_levels[0]) +
                                                      static_cast<std::uint32_t>(record.soldier_levels[1]));
    const bool listed = promotions >= 0 && promotions < static_cast<std::int32_t>(std::size(kCostByPromotions));
    record.promotion_cost = listed ? kCostByPromotions[promotions] : kNoMorePromotions;
}

// Purpose: Lays one tile of a shipyard's or harbour's dock line: the tile becomes the player's, walkable, and
// gets the line marker.
void __fastcall CGameData_OpenDockLineTile(CGameData* world, void*, std::uint32_t x, std::uint32_t y,
                                           std::uint32_t player) {
    Tile& tile = TileAt(world, x, y);
    if (tile.owner != kFree) {
        world->ClearTileOwner(x, y);
    }
    world->SetOwnerOfFreeTile(x, y, player);
    world->UnblockTile(x, y);
    tile.object = kObjectDockLine;
}

namespace {

constexpr std::uint32_t kDockSearchOffsets = 91;  // MapOffset entries searched around the chosen tile
constexpr std::int32_t kMarkerClearance = 10;      // no line marker at offsets of a smaller distance
constexpr std::uint32_t kDirections = 6;
constexpr std::uint32_t kMaxWalk = 7;              // steps from a water tile towards the shore

struct DockResult {
    bool found = false;
    std::uint32_t direction = 0;
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    std::uint32_t distance = 0xffffffff;
};

bool OnMap(const CGameData* world, std::uint32_t x, std::uint32_t y) {
    return x < world->map_size && y < world->map_size;
}

// 0x4db793..0x4db7e5: a line marker on one of the near offset tiles around (x, y).
bool MarkerNear(CGameData* world, std::uint32_t x, std::uint32_t y) {
    bool found = false;
    for (std::uint32_t k = 0; world->offsets[k].distance < kMarkerClearance; ++k) {
        const std::uint32_t nx = static_cast<std::uint32_t>(world->offsets[k].dx) + x;
        const std::uint32_t ny = static_cast<std::uint32_t>(world->offsets[k].dy) + y;
        if (OnMap(world, nx, ny) && world->tiles[nx][ny].object == kObjectDockLine) {
            found = true;
        }
    }
    return found;
}

// 0x4db7eb..0x4db90e: from the water tile (x, y), the shore tiles of the building's area reachable in a
// straight line; keeps the one nearest to the door.
void WalkToShores(CGameData* world, const Building& building, std::uint32_t x, std::uint32_t y,
                  DockResult& best) {
    for (std::uint32_t direction = 0; direction < kDirections; ++direction) {
        std::uint32_t wx = x;
        std::uint32_t wy = y;
        for (std::uint32_t step = 0; step < kMaxWalk; ++step) {
            wx = S3RE_CALL(kNeighbourX, NeighbourX)(wx, direction);
            wy = S3RE_CALL(kNeighbourY, NeighbourY)(wy, direction);
            if (!OnMap(world, wx, wy) || world->tiles[wx][wy].terrain != kTerrainShore) {
                continue;
            }
            // The door is re-read per shore tile (it doesn't change).
            if (world->tiles[wx][wy].area != world->tiles[building.door_x][building.door_y].area) {
                break;  // a shore of another area ends this direction
            }
            const std::uint32_t distance =
                S3RE_CALL(kTileDistance, TileDistance)(wx, wy, building.door_x, building.door_y);
            if (distance < best.distance) {
                best = {true, direction, x, y, distance};
            }
            break;  // the first shore tile of the area ends this direction
        }
    }
}

std::uint32_t StepX(std::uint32_t x, std::uint32_t direction) {
    return S3RE_CALL(kNeighbourX, NeighbourX)(x, direction);
}
std::uint32_t StepY(std::uint32_t y, std::uint32_t direction) {
    return S3RE_CALL(kNeighbourY, NeighbourY)(y, direction);
}

}  // namespace

// Purpose: Places a shipyard's or harbour's dock line where the player clicked: finds the water tile next to
// the shore of the building's area nearest to its door and lays the line from there to the shore.
void __fastcall CGameData_PlaceDockLine(CGameData* world, void*, std::uint32_t number, std::uint32_t x,
                                        std::uint32_t y) {
    Building& building = world->buildings[number];
    DockResult best;
    // 0x4db74b..0x4db928: the start candidates.
    for (std::uint32_t k = 0; k < kDockSearchOffsets; ++k) {
        const std::uint32_t cx = static_cast<std::uint32_t>(world->offsets[k].dx) + x;
        const std::uint32_t cy = static_cast<std::uint32_t>(world->offsets[k].dy) + y;
        if (!OnMap(world, cx, cy) || world->tiles[cx][cy].terrain != kTerrainWater) {
            continue;
        }
        if (!MarkerNear(world, cx, cy)) {
            WalkToShores(world, building, cx, cy, best);
        }
    }
    if (!best.found) {
        return;
    }
    // 0x4db93a..0x4db9c0: off the start tile's water body, then one step more.
    std::uint32_t lx = best.x;
    std::uint32_t ly = best.y;
    while (TileAt(world, lx, ly).area != 0) {
        lx = StepX(lx, best.direction);
        ly = StepY(ly, best.direction);
    }
    std::uint32_t wx = StepX(lx, best.direction);
    std::uint32_t wy = StepY(ly, best.direction);
    building.work_x = static_cast<std::uint16_t>(wx);
    building.work_y = static_cast<std::uint16_t>(wy);
    building.dock_direction = static_cast<std::uint16_t>(best.direction);
    // 0x4db9fd..0x4dba43: on to the shore.
    while (TileAt(world, wx, wy).terrain != kTerrainShore) {
        wx = StepX(wx, best.direction);
        wy = StepY(wy, best.direction);
    }
    // 0x4dba45..0x4dbaa3: back to the work tile, laying the line.
    const std::uint32_t back = (best.direction + kDirections / 2) % kDirections;
    while (wx != building.work_x || wy != building.work_y) {
        wx = StepX(wx, back);
        wy = StepY(wy, back);
        world->OpenDockLineTile(wx, wy, building.owner);
    }
}

namespace {

// The kinds whose counters ResetAreaConditionCounters clears together (0x51bc20's compare chain).
constexpr std::uint8_t kConditionGroups[][8] = {
    {1, 2, 3, 4, 5, 6},
    {7, 8, 9, 10, 11, 12, 47},
    {13, 14, 15, 43, 44, 45, 46},
    {16, 17},
    {18, 19},
    {20, 21},
    {22, 23, 24, 25},
    {26, 27, 28, 29, 50},
    {30, 31, 32, 33, 34},
    {35, 36, 37, 38},
    {39, 40, 41, 42},
    {48, 49},
};

}  // namespace

// Purpose: When the player changes one of an economy area's settings (menu 3), the counters that belong to
// that group of settings start again from 0 (probably the production counts the settings refer to).
void __fastcall CGameData_ResetAreaConditionCounters(CGameData* world, void*, std::uint32_t area,
                                                              std::uint32_t kind) {
    for (const auto& group : kConditionGroups) {
        bool member = false;
        for (std::uint8_t k : group) {
            member = member || (k != 0 && k == kind);
        }
        if (!member) {
            continue;
        }
        Area& record = world->areas[area];
        for (std::uint8_t k : group) {
            if (k != 0) {
                record.counters_278[k] = 0;
            }
        }
        return;
    }
}

using OneArgFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t a);
using PromotionFn = std::int32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t player);
using ThreeArgFn = void(__fastcall*)(CGameData* world, void* edx, std::uint32_t a, std::uint32_t b,
                                     std::uint32_t c);
using TwoArgFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t a, std::uint32_t b);

S3RE_HOOK(0x004dee20, CGameData_RecallSiteCarriers, decltype(&CGameData_RecallSiteCarriers), Original_CGameData_RecallSiteCarriers,
          CGameData_RecallSiteCarriers);
S3RE_HOOK(0x004deec0, CGameData_RecallBuildingCarriers, decltype(&CGameData_RecallBuildingCarriers), Original_CGameData_RecallBuildingCarriers,
          CGameData_RecallBuildingCarriers);
using VoidOneArgFn = decltype(&CGameData_RecallCarriersOfOtherSites);
S3RE_HOOK(0x004df8e0, CGameData_RecallCarriersOfOtherSites, VoidOneArgFn,
          Original_CGameData_RecallCarriersOfOtherSites, CGameData_RecallCarriersOfOtherSites);
using PileGoodFn = decltype(&CGameData_ChangePileGood);
S3RE_HOOK(0x004dfb40, CGameData_ChangePileGood, PileGoodFn, Original_CGameData_ChangePileGood,
          CGameData_ChangePileGood);
S3RE_HOOK(0x00508450, CGameData_SetPromotionCost, decltype(&CGameData_SetPromotionCost), Original_CGameData_SetPromotionCost,
          CGameData_SetPromotionCost);
S3RE_HOOK(0x004dbab0, CGameData_OpenDockLineTile, decltype(&CGameData_OpenDockLineTile), Original_CGameData_OpenDockLineTile,
          CGameData_OpenDockLineTile);
S3RE_HOOK(0x004db710, CGameData_PlaceDockLine, decltype(&CGameData_PlaceDockLine), Original_CGameData_PlaceDockLine,
          CGameData_PlaceDockLine);
S3RE_HOOK(0x0051bc20, CGameData_ResetAreaConditionCounters, decltype(&CGameData_ResetAreaConditionCounters),
          Original_CGameData_ResetAreaConditionCounters, CGameData_ResetAreaConditionCounters);

}  // namespace s3re::game
