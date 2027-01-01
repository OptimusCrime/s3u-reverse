// World functions that only the commands use (CLogicThread::ExecuteCommands, re/execute_commands.md).

#include "game/call.h"
#include "game/enums/job_ids.h"
#include "game/enums/objects.h"
#include "game/enums/terrain.h"
#include "game/replacements.h"
#include "game/world.h"
#include "registration.h"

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

constexpr std::uint8_t kFree = 0xff;   // owner byte of an unused record / unowned tile
constexpr Good kNoGood = Good::Empty;  // Pile::good of a pile without a goods type
constexpr std::uint8_t kTerrainWater = kTerrainWater5;

// Request bits of Building::request_flags (building_flags.cpp).
constexpr std::uint8_t kRequestsEnabled = 0x01;
constexpr std::uint8_t kRequestBits = 0x1e;

Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) { return TileAtOffset(world, TileOffset(x, y)); }

// Carrier jobs that bring goods to or fetch them from a building.
bool IsCarrierJob(Job job) {
    switch (job) {
    case Job::CarrierWalkToPile:
    case Job::CarrierAtPile:
    case Job::CarrierPickUp:
    case Job::CarrierLeavePile:
    case Job::CarrierWalkToBuilding:
    case Job::CarrierAtBuilding:
    case Job::CarrierDeliver: return true;
    default: return false;
    }
}

// Carriers of the building go idle, then the building leaves the area's request lists (0x4dee4f).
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

// Sends the carriers working for a construction site back to idle and withdraws its goods requests (the player stopped
// the site, or another site got priority). For a finished building only the requests go.
void CGameData::RecallSiteCarriers(std::uint32_t building) {
    if (buildings[building].buildup == 0) {
        RemoveBuildingFromAreaRequests(building);
        return;
    }
    RecallCarriers(this, building);
}

// Sends the carriers working for a building back to idle and withdraws its goods requests (the player stopped the
// building's work).
void CGameData::RecallBuildingCarriers(std::uint32_t building) { RecallCarriers(this, building); }

// When the player gives one construction site priority, the other waiting sites of the same economy area lose their
// carriers, so the materials go to the chosen site first (probably). The chosen one has its request bits set already
// and is skipped.
void CGameData::RecallCarriersOfOtherSites(std::uint32_t building) {
    const Building& chosen = buildings[building];
    const std::uint16_t area = tiles[chosen.door_x][chosen.door_y].area;
    for (std::uint32_t n = 1; n <= building_high_water; ++n) {
        const Building& other = buildings[n];
        if (other.owner == chosen.owner && tiles[other.door_x][other.door_y].area == area && other.buildup != 0 &&
            (other.request_flags & kRequestsEnabled) != 0 && (other.request_flags & kRequestBits) == 0) {
            RecallSiteCarriers(n);
        }
    }
}

// Changes which goods an empty storehouse pile, with nothing on its way to it, takes (or makes it take none, 0xff), as
// the player set it in the storehouse menu (probably).
void CGameData::ChangePileGood(std::uint32_t pile, std::uint32_t good) {
    const Pile& record = piles[pile];
    if (record.amount != 0 || record.coming != 0) {
        return;
    }
    const auto newGood = Truncated<Good>(good);
    if (record.good != kNoGood) {
        MakePileEmpty(pile);
    }
    if (newGood != kNoGood) {
        SetPileGood(pile, good);
    }
}

// Sets the mana price of the player's next soldier promotion, which rises with the promotions bought: 10, 20, 30, 50,
// 60, 30 for 0..5 of them, else -1.
void CGameData::SetPromotionCost(std::uint32_t player) {
    static constexpr std::int32_t kCostByPromotions[] = {10, 20, 30, 50, 60, 30};
    constexpr std::int32_t kNoMorePromotions = -1;
    Player& record = players[player];
    // The soldier levels (swords, bows, pikes) and the price.
    const auto promotions = static_cast<std::int32_t>(static_cast<std::uint32_t>(record.soldier_levels[2]) +
                                                      static_cast<std::uint32_t>(record.soldier_levels[0]) +
                                                      static_cast<std::uint32_t>(record.soldier_levels[1]));
    const bool listed = promotions >= 0 && promotions < static_cast<std::int32_t>(std::size(kCostByPromotions));
    record.promotion_cost = listed ? kCostByPromotions[promotions] : kNoMorePromotions;
}

// Lays one tile of a shipyard's or harbour's dock line: the tile becomes the player's, walkable, and gets the line
// marker.
void CGameData::OpenDockLineTile(std::uint32_t x, std::uint32_t y, std::uint32_t player) {
    Tile& tile = TileAt(this, x, y);
    if (tile.owner != kFree) {
        ClearTileOwner(x, y);
    }
    SetOwnerOfFreeTile(x, y, player);
    UnblockTile(x, y);
    tile.object = kObjectDockLine;
}

namespace {

constexpr std::uint32_t kDockSearchOffsets = 91;  // MapOffset entries searched around the chosen tile
constexpr std::int32_t kMarkerClearance = 10;     // no line marker at offsets of a smaller distance
constexpr std::uint32_t kDirections = 6;
constexpr std::uint32_t kMaxWalk = 7;  // steps from a water tile towards the shore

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

// A line marker on one of the near offset tiles around (x, y) (0x4db793).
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

// From the water tile (x, y), the shore tiles of the building's area reachable in a straight line; keeps the one
// nearest to the door (0x4db7eb).
void WalkToShores(CGameData* world, const Building& building, std::uint32_t x, std::uint32_t y, DockResult& best) {
    for (std::uint32_t direction = 0; direction < kDirections; ++direction) {
        std::uint32_t wx = x;
        std::uint32_t wy = y;
        for (std::uint32_t step = 0; step < kMaxWalk; ++step) {
            wx = NeighbourX(wx, direction);
            wy = NeighbourY(wy, direction);
            if (!OnMap(world, wx, wy) || world->tiles[wx][wy].terrain != kTerrainShore) {
                continue;
            }
            if (world->tiles[wx][wy].area != world->tiles[building.door_x][building.door_y].area) {
                break;  // a shore of another area ends this direction
            }
            const std::uint32_t distance = TileDistance(wx, wy, building.door_x, building.door_y);
            if (distance < best.distance) {
                best = {true, direction, x, y, distance};
            }
            break;  // the first shore tile of the area ends this direction
        }
    }
}

std::uint32_t StepX(std::uint32_t x, std::uint32_t direction) { return NeighbourX(x, direction); }
std::uint32_t StepY(std::uint32_t y, std::uint32_t direction) { return NeighbourY(y, direction); }

}  // namespace

// Places a shipyard's or harbour's dock line where the player clicked: finds the water tile next to the shore of the
// building's area nearest to its door and lays the line from there to the shore. Start candidates are water tiles among
// the 91 around (x, y) without a dock line nearby; from each up to 7 steps in the 6 directions; of equally near shores
// the first wins.
void CGameData::PlaceDockLine(std::uint32_t number, std::uint32_t x, std::uint32_t y) {
    Building& building = buildings[number];
    DockResult best;
    // The start candidates (0x4db74b).
    for (std::uint32_t k = 0; k < kDockSearchOffsets; ++k) {
        const std::uint32_t cx = static_cast<std::uint32_t>(offsets[k].dx) + x;
        const std::uint32_t cy = static_cast<std::uint32_t>(offsets[k].dy) + y;
        if (!OnMap(this, cx, cy) || tiles[cx][cy].terrain != kTerrainWater) {
            continue;
        }
        if (!MarkerNear(this, cx, cy)) {
            WalkToShores(this, building, cx, cy, best);
        }
    }
    if (!best.found) {
        return;
    }
    // Off the start tile's water body, then one step more (0x4db93a).
    std::uint32_t lx = best.x;
    std::uint32_t ly = best.y;
    while (TileAt(this, lx, ly).area != 0) {
        lx = StepX(lx, best.direction);
        ly = StepY(ly, best.direction);
    }
    std::uint32_t wx = StepX(lx, best.direction);
    std::uint32_t wy = StepY(ly, best.direction);
    building.work_x = static_cast<std::uint16_t>(wx);
    building.work_y = static_cast<std::uint16_t>(wy);
    building.dock_direction = static_cast<std::uint16_t>(best.direction);
    // On to the shore (0x4db9fd).
    while (TileAt(this, wx, wy).terrain != kTerrainShore) {
        wx = StepX(wx, best.direction);
        wy = StepY(wy, best.direction);
    }
    // Back to the work tile, laying the line (0x4dba45).
    const std::uint32_t back = (best.direction + kDirections / 2) % kDirections;
    while (wx != building.work_x || wy != building.work_y) {
        wx = StepX(wx, back);
        wy = StepY(wy, back);
        OpenDockLineTile(wx, wy, building.owner);
    }
}

namespace {

// The kinds whose counters ResetAreaConditionCounters clears together.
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

// When the player changes one of an economy area's settings (menu 3), the counters that belong to that group of
// settings start again from 0 (probably the production counts the settings refer to).
void CGameData::ResetAreaConditionCounters(std::uint32_t area, std::uint32_t kind) {
    for (const auto& group : kConditionGroups) {
        bool member = false;
        for (std::uint8_t k : group) {
            member = member || (k != 0 && k == kind);
        }
        if (!member) {
            continue;
        }
        Area& record = areas[area];
        for (std::uint8_t k : group) {
            if (k != 0) {
                record.counters_278[k] = 0;
            }
        }
        return;
    }
}

S3RE_METHOD(0x004dee20, CGameData::RecallSiteCarriers);
S3RE_METHOD(0x004deec0, CGameData::RecallBuildingCarriers);
S3RE_METHOD(0x004df8e0, CGameData::RecallCarriersOfOtherSites);
S3RE_METHOD(0x004dfb40, CGameData::ChangePileGood);
S3RE_METHOD(0x00508450, CGameData::SetPromotionCost);
S3RE_METHOD(0x004dbab0, CGameData::OpenDockLineTile);
S3RE_METHOD(0x004db710, CGameData::PlaceDockLine);
S3RE_METHOD(0x0051bc20, CGameData::ResetAreaConditionCounters);

}  // namespace s3re::game
