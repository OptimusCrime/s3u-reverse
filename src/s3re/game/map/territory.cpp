// Land changing hands: a tile losing its owner, and what stands on it.
//
// CGameData::ResetCivilianOnTile (0x0050e980): (x, y) thiscall, ret 8. If a
//   settler stands on the tile (word +0x0), belongs to the tile's owner
//   (+0x8) and its type has class Civilian (0, S3.EXE 0x658f64):
//   ResetSettlerToIdle(settler). EAX not used by callers.
// CGameData::LosePileOnTile (0x00504f70): (x, y) thiscall, ret 8. Only for a
//   tile in a land area (word +0x14 in 1..0x7fff) with a pile (word +0x2 not
//   0, flag 0x20 "building" clear). A dropped pile (kind +0x4 == 0xfe): if
//   units are leaving it (+0x2), every settler (1..high water, re-read) with
//   an owner and one of the fetching jobs 10, 11, 169, 76, 77, 104, 105
//   (0xa, 0xb, 0xa9, 0x4c, 0x4d, 0x68, 0x69; IsFetchingJob below) whose
//   target (+0x24/+0x26) is the pile's position gets
//   ResetSettlerToIdle; DebugLog "Pile %u Lost, eco %u"; the pile is
//   unlinked from its area's list for its goods type (prev +0xa / next +0xc,
//   head areas[area].piles_by_goods[good]). Any other kind is only logged
//   ("illegal pile in changing land: ...", "(x,y) = ..."). In both cases
//   SubtractPlayerCounter(tile owner, good, amount). The pile record and the
//   tile's pile word stay as they are. EAX not used by callers.
// CGameData::ClearTileOwner (0x0051b640): (x, y) thiscall, ret 8. If the
//   tile has an owner (+0x8 != 0xff): ResetCivilianOnTile, LosePileOnTile,
//   owner = 0xff, and if the tile is in a land area (1..0x7fff),
//   SplitAreaAtTile(x, y). EAX not used by callers (the "flow" hit of
//   asm_tools continues into SetOwnerOfFreeTile).
// All tile positions use the original's 32-bit tile arithmetic.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/settler_types.h"
#include "game/enums/buildings.h"
#include "game/enums/piles.h"
#include "game/enums/job_ids.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/typed_fields.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// buildings/building_crush.cpp
// settlers/settler_idle.cpp
// map/area_split.cpp

namespace {

using layout::Pile;
using layout::Settler;
using layout::Tile;
using Job = SettlerJob;

constexpr std::uint8_t kFree = 0xff;         // Tile::owner / Settler::owner of nobody

// Callees reached through their S3.EXE addresses (so that the tests can
// replace them by recording stubs): ResetSettlerToIdle belongs to another
// work package; SplitAreaAtTile (verified, area_split.cpp) floods regions.
using TileFn = std::uint32_t(__fastcall*)(CGameData* world, void* edx, std::uint32_t x, std::uint32_t y);
constexpr std::uintptr_t kResetSettlerToIdle = 0x0050cf50;
constexpr std::uintptr_t kSplitAreaAtTile = 0x004e5d50;

void ResetSettlerToIdle(CGameData* world, std::uint32_t settler) {
    world->ResetSettlerToIdle(settler);
}

Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return TileAtOffset(world, TileOffset(x, y));
}

bool IsLandArea(std::uint16_t area) {
    return area != 0 && area < layout::kTileAreaWater;
}

// The jobs of settlers on their way to take goods from a pile (carriers and
// workers; the pile is their target position).
bool IsFetchingJob(Job job) {
    for (const Job fetching :
         {Job::CarrierWalkToPile, Job::CarrierAtPile, Job::CarrierPickUp, Job::CarrierWalkToSourcePile,
          Job::CarrierAtSourcePile, Job::CarrierWalkToTool, Job::CarrierTakeTool}) {
        if (job == fetching) {
            return true;
        }
    }
    return false;
}

}  // namespace

std::uint32_t __fastcall CGameData_SubtractPlayerCounter(CGameData* world, void* edx, std::uint32_t player,
                                                         std::uint32_t index, std::uint32_t amount);

using PositionFn = void(__fastcall*)(CGameData* world, void* edx, std::uint32_t x, std::uint32_t y);

// Purpose: When a tile changes hands, a civilian of the old owner standing on
// it stops what he is doing.
void __fastcall CGameData_ResetCivilianOnTile(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    const Tile& tile = TileAt(world, x, y);
    const std::uint32_t settler = tile.settler;
    if (settler == 0) {
        return;
    }
    const Settler& record = world->settlers[settler];
    if (record.owner != tile.owner || ClassOf(record) != SettlerClass::Civilian) {
        return;
    }
    ResetSettlerToIdle(world, settler);
}

// Purpose: When a tile changes hands, the goods pile lying on it is lost to
// its old owner: settlers on their way to fetch from it give up, it leaves
// the area's goods lists and the owner's goods counter.
void __fastcall CGameData_LosePileOnTile(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAt(world, x, y);
    const std::uint32_t area = tile.area;
    if (!IsLandArea(static_cast<std::uint16_t>(area))) {
        return;
    }
    if (tile.object_number == 0 || (tile.flags & layout::kTileHasBuilding) != 0) {
        return;
    }
    const std::uint32_t number = tile.object_number;
    Pile& pile = world->piles[number];
    if (pile.art == PileKind::Dropped) {
        if (pile.leaving != 0) {
            for (std::uint32_t n = 1; n <= world->settler_high_water; ++n) {
                const Settler& settler = world->settlers[n];
                if (settler.owner != kFree && IsFetchingJob(settler.job) && settler.target_x == pile.x &&
                    settler.target_y == pile.y) {
                    ResetSettlerToIdle(world, n);
                }
            }
        }
        GameDebugLog(texts::kPileLost, number, area);
        if (pile.prev != 0) {
            world->piles[pile.prev].next = pile.next;
        } else {
            // The good byte indexes the list heads without a bound check.
            *(world->areas[area].piles_by_goods + Value(pile.good)) = pile.next;
        }
        if (pile.next != 0) {
            world->piles[pile.next].prev = pile.prev;
        }
    } else {
        GameDebugLog(texts::kIllegalPileInChangingLand, number, static_cast<std::uint32_t>(pile.amount),
                     static_cast<std::uint32_t>(pile.art), static_cast<std::uint32_t>(pile.good));
        GameDebugLog(texts::kPositionXY, static_cast<std::uint32_t>(pile.x), static_cast<std::uint32_t>(pile.y));
    }
    CGameData_SubtractPlayerCounter(world, nullptr, tile.owner, Value(pile.good), pile.amount);
}

// Purpose: Takes a tile away from its owner (e.g. when territory is lost):
// civilians on it stop, a pile on it is lost, and the economy area is split
// if the tile connected parts of it.
void __fastcall CGameData_ClearTileOwner(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    std::uint8_t& owner = TileAt(world, x, y).owner;
    if (owner == kFree) {
        return;
    }
    CGameData_ResetCivilianOnTile(world, nullptr, x, y);
    CGameData_LosePileOnTile(world, nullptr, x, y);
    owner = kFree;
    if (IsLandArea(TileAt(world, x, y).area)) {
        world->SplitAreaAtTile(x, y);
    }
}

S3RE_HOOK(0x0050e980, CGameData_ResetCivilianOnTile, decltype(&CGameData_ResetCivilianOnTile), Original_CGameData_ResetCivilianOnTile,
          CGameData_ResetCivilianOnTile);
S3RE_HOOK(0x00504f70, CGameData_LosePileOnTile, decltype(&CGameData_LosePileOnTile), Original_CGameData_LosePileOnTile,
          CGameData_LosePileOnTile);
S3RE_HOOK(0x0051b640, CGameData_ClearTileOwner, decltype(&CGameData_ClearTileOwner), Original_CGameData_ClearTileOwner,
          CGameData_ClearTileOwner);

// --- RecalculateTerritory -----------------------------------------------------

namespace {

// Callees through their S3.EXE addresses (tests replace them by recording
// stubs): DestroyBuildingAt (the recursion of the destruction cycle) and
// SetOwnerOfFreeTile (verified; joins economy areas) and ClearTileOwner.
constexpr std::uintptr_t kDestroyBuildingAt = 0x004d97b0;
constexpr std::uintptr_t kSetOwnerOfFreeTile = 0x0051b5d0;
constexpr std::uintptr_t kClearTileOwner = 0x0051b640;  // above

constexpr std::int32_t kScratchRadius = 50;  // the scratch covers (x - 50 .. x + 50, y - 50 .. y + 50)
constexpr std::int32_t kScratchSide = 2 * kScratchRadius + 1;
constexpr std::int32_t kScratchLast = kScratchSide - 1;
constexpr std::int32_t kBuildingSearchRadius = 100;  // buildings whose claims can reach the window
constexpr std::int32_t kBorderRadius = kScratchRadius + 1;
constexpr std::uint32_t kNoPlayer = 0xff;

// A claim: 255 on the building's tile and its neighbours, else 50 - distance
// added to what is there, capped at 254.
constexpr std::uint8_t kFullClaim = 255;
constexpr std::int32_t kMaxAddedClaim = 254;
constexpr std::int32_t kClaimStrength = 50;

// Influence of a garrisoned, finished military building: the number of
// offset-table entries (rings around it) it claims.
constexpr std::uint32_t kSmallTowerEntries = 3500;  // 0xdac
constexpr std::uint32_t kLargeTowerEntries = 4000;  // 0xfa0
constexpr std::uint32_t kCastleEntries = 5000;      // 0x1388

std::uint32_t InfluenceEntries(const layout::Building& building) {
    if (building.garrison == 0 || building.buildup != 0) {
        return 0;
    }
    switch (building.art) {
    case BuildingType::SmallTower: return kSmallTowerEntries;
    case BuildingType::LargeTower: return kLargeTowerEntries;
    case BuildingType::Castle: return kCastleEntries;
    default: return 0;
    }
}

// The byte of the scratch for player byte `player` in cell (i, j) of the
// 101 x 101 window (players are not bound-checked, as in the original).
std::uint8_t& ScratchCell(CGameData* world, std::int32_t i, std::int32_t j, std::uint32_t player) {
    std::uint8_t* base = world->territory_scratch[0][0].player;
    return base[static_cast<std::uint32_t>((i * kScratchSide + j) * static_cast<std::int32_t>(layout::kPlayers)) + player];
}

// The player with the strongest claim on a cell (first of equals), or 0xff
// if nobody has one.
std::uint32_t StrongestClaim(CGameData* world, std::int32_t i, std::int32_t j) {
    std::uint32_t best = 0;
    std::uint32_t player = kNoPlayer;
    for (std::uint32_t p = 0; p < layout::kPlayers; ++p) {
        const std::uint32_t claim = ScratchCell(world, i, j, p);
        if (claim > best) {
            player = p;
            best = claim;
        }
    }
    return player;
}

}  // namespace

void __fastcall CGameData_RecalculateTerritory(CGameData* world, void*, std::uint32_t x, std::uint32_t y);

// Purpose: Recomputes who owns the land within 50 tiles of (x, y) after a
// military building there changed (built, garrisoned, lost or destroyed):
// every garrisoned castle/tower within 100 tiles claims the tiles around it,
// strongest near it; free tiles go to the strongest claim, owned tiles
// without a claim of their owner go to the strongest other claim (destroying
// buildings standing there), and the border marks are redrawn.
void __fastcall CGameData_RecalculateTerritory(CGameData* world, void*, std::uint32_t x, std::uint32_t y) {
    world->draw_call_counter = 0;
    std::memset(world->territory_scratch, 0, sizeof(world->territory_scratch));
    const std::int32_t cx = static_cast<std::int32_t>(x);
    const std::int32_t cy = static_cast<std::int32_t>(y);
    const std::int32_t mapSize = static_cast<std::int32_t>(world->map_size);

    // 1. Claims of the military buildings within 100 tiles.
    for (std::int32_t i = -kBuildingSearchRadius; i <= kBuildingSearchRadius; ++i) {
        for (std::int32_t j = -kBuildingSearchRadius; j <= kBuildingSearchRadius; ++j) {
            const std::int32_t tx = cx + i;
            const std::int32_t ty = cy + j;
            if (tx < 0 || tx >= mapSize || ty < 0 || ty >= mapSize) {
                continue;
            }
            const layout::Tile& tile = TileAt(world, static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(ty));
            if (tile.object_number == 0 || (tile.flags & layout::kTileHasBuilding) == 0) {
                continue;
            }
            const layout::Building& building = world->buildings[tile.object_number];
            const std::uint32_t entries = InfluenceEntries(building);
            const std::uint32_t owner = building.owner;
            for (std::uint32_t k = 0; k < entries; ++k) {
                const layout::MapOffset& offset = world->offsets[k];
                const std::int32_t ci = offset.dx + i + kScratchRadius;
                const std::int32_t cj = offset.dy + j + kScratchRadius;
                if (ci < 0 || ci > kScratchLast || cj < 0 || cj > kScratchLast) {
                    continue;
                }
                std::uint8_t& cell = ScratchCell(world, ci, cj, owner);
                if (offset.distance <= 1) {
                    cell = kFullClaim;
                } else {
                    std::int32_t value = static_cast<std::int32_t>(cell) - offset.distance + kClaimStrength;
                    if (value > kMaxAddedClaim) {
                        value = kMaxAddedClaim;
                    }
                    cell = static_cast<std::uint8_t>(value);
                }
            }
        }
    }

    // 2. Ownership of the tiles within 50 (not on the map's outer ring).
    for (std::int32_t i = -kScratchRadius; i <= kScratchRadius; ++i) {
        for (std::int32_t j = -kScratchRadius; j <= kScratchRadius; ++j) {
            const std::int32_t tx = cx + i;
            const std::int32_t ty = cy + j;
            if (tx < 1 || tx >= mapSize - 1 || ty < 1 || ty >= mapSize - 1) {
                continue;
            }
            const auto ux = static_cast<std::uint32_t>(tx);
            const auto uy = static_cast<std::uint32_t>(ty);
            layout::Tile& tile = TileAt(world, ux, uy);
            const std::int32_t ci = i + kScratchRadius;
            const std::int32_t cj = j + kScratchRadius;
            const std::uint8_t owner = tile.owner;
            if (owner == kFree) {
                const std::uint32_t player = StrongestClaim(world, ci, cj);
                if (player == kNoPlayer) {
                    continue;
                }
                world->SetOwnerOfFreeTile(ux, uy, player);
                tile.flags |= layout::kTileOwned;
                continue;
            }
            if (ScratchCell(world, ci, cj, owner) != 0) {
                tile.flags |= layout::kTileOwned;
                continue;
            }
            tile.flags &= static_cast<std::uint8_t>(~layout::kTileOwned);
            const std::uint32_t player = StrongestClaim(world, ci, cj);
            if (player == kNoPlayer) {
                continue;
            }
            if ((tile.flags & layout::kTileBuildingFootprint) != 0) {
                world->DestroyBuildingAt(ux, uy);
            }
            world->ClearTileOwner(ux, uy);
            world->SetOwnerOfFreeTile(ux, uy, player);
            tile.flags |= layout::kTileOwned;
        }
    }

    // 3. Border marks.
    for (std::int32_t i = -kBorderRadius; i <= kBorderRadius; ++i) {
        for (std::int32_t j = -kBorderRadius; j <= kBorderRadius; ++j) {
            CGameData_UpdateBorderFlagsAround(world, nullptr, x + static_cast<std::uint32_t>(i),
                                                       y + static_cast<std::uint32_t>(j));
        }
    }
}

S3RE_HOOK(0x00519a90, CGameData_RecalculateTerritory, decltype(&CGameData_RecalculateTerritory), Original_CGameData_RecalculateTerritory,
          CGameData_RecalculateTerritory);

}  // namespace s3re::game
