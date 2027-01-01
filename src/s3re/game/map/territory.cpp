// Land changing hands: a tile losing its owner, and what stands on it.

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
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using layout::Pile;
using layout::Settler;
using layout::Tile;
using Job = SettlerJob;

constexpr std::uint8_t kFree = 0xff;  // Tile::owner / Settler::owner of nobody

Tile& TileAt(CGameData* world, std::uint32_t x, std::uint32_t y) { return TileAtOffset(world, TileOffset(x, y)); }

bool IsLandArea(std::uint16_t area) { return area != 0 && area < layout::kTileAreaWater; }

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

// 0x50e980: When a tile changes hands, a civilian of the old owner standing on it stops what he is doing.
void CGameData::ResetCivilianOnTile(std::uint32_t x, std::uint32_t y) {
    const Tile& tile = TileAt(this, x, y);
    const std::uint32_t settler = tile.settler;
    if (settler == 0) {
        return;
    }
    const Settler& record = settlers[settler];
    if (record.owner != tile.owner || ClassOf(record) != SettlerClass::Civilian) {
        return;
    }
    ResetSettlerToIdle(settler);
}

// 0x504f70: When a tile changes hands, the goods pile lying on it is lost to its old owner: settlers on their way to
// fetch from it give up, it leaves the area's goods lists and the owner's goods counter.
void CGameData::LosePileOnTile(std::uint32_t x, std::uint32_t y) {
    Tile& tile = TileAt(this, x, y);
    const std::uint32_t area = tile.area;
    if (!IsLandArea(static_cast<std::uint16_t>(area))) {
        return;
    }
    if (tile.object_number == 0 || (tile.flags & layout::kTileHasBuilding) != 0) {
        return;
    }
    const std::uint32_t number = tile.object_number;
    Pile& pile = piles[number];
    if (pile.art == PileKind::Dropped) {
        if (pile.leaving != 0) {
            for (std::uint32_t n = 1; n <= settler_high_water; ++n) {
                const Settler& settler = settlers[n];
                if (settler.owner != kFree && IsFetchingJob(settler.job) && settler.target_x == pile.x &&
                    settler.target_y == pile.y) {
                    ResetSettlerToIdle(n);
                }
            }
        }
        DebugLog(texts::kPileLost, number, area);
        if (pile.prev != 0) {
            piles[pile.prev].next = pile.next;
        } else {
            // The good byte indexes the list heads without a bound check.
            *(areas[area].piles_by_goods + Value(pile.good)) = pile.next;
        }
        if (pile.next != 0) {
            piles[pile.next].prev = pile.prev;
        }
    } else {
        DebugLog(texts::kIllegalPileInChangingLand, number, static_cast<std::uint32_t>(pile.amount),
                 static_cast<std::uint32_t>(pile.art), static_cast<std::uint32_t>(pile.good));
        DebugLog(texts::kPositionXY, static_cast<std::uint32_t>(pile.x), static_cast<std::uint32_t>(pile.y));
    }
    this->SubtractPlayerCounter(tile.owner, Value(pile.good), pile.amount);
}

// 0x51b640: Takes a tile away from its owner (e.g. when territory is lost): civilians on it stop, a pile on it is lost,
// and the economy area is split if the tile connected parts of it.
void CGameData::ClearTileOwner(std::uint32_t x, std::uint32_t y) {
    std::uint8_t& owner = TileAt(this, x, y).owner;
    if (owner == kFree) {
        return;
    }
    ResetCivilianOnTile(x, y);
    LosePileOnTile(x, y);
    owner = kFree;
    if (IsLandArea(TileAt(this, x, y).area)) {
        SplitAreaAtTile(x, y);
    }
}

S3RE_METHOD(0x0050e980, CGameData::ResetCivilianOnTile);
S3RE_METHOD(0x00504f70, CGameData::LosePileOnTile);
S3RE_METHOD(0x0051b640, CGameData::ClearTileOwner);

// --- RecalculateTerritory -----------------------------------------------------

namespace {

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

// The byte of the scratch for player byte `player` in cell (i, j) of the 101 x 101 window (the player is not range-checked).
std::uint8_t& ScratchCell(CGameData* world, std::int32_t i, std::int32_t j, std::uint32_t player) {
    std::uint8_t* base = world->territory_scratch[0][0].player;
    return base[static_cast<std::uint32_t>((i * kScratchSide + j) * static_cast<std::int32_t>(layout::kPlayers)) +
                player];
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

// 0x519a90: Recomputes who owns the land within 50 tiles of (x, y) after a military building there changed (built,
// garrisoned, lost or destroyed): every garrisoned castle/tower within 100 tiles claims the tiles around it, strongest
// near it; free tiles go to the strongest claim, owned tiles without a claim of their owner go to the strongest other
// claim (destroying buildings standing there), and the border marks are redrawn.
void CGameData::RecalculateTerritory(std::uint32_t x, std::uint32_t y) {
    draw_call_counter = 0;
    std::memset(territory_scratch, 0, sizeof(territory_scratch));
    const std::int32_t cx = static_cast<std::int32_t>(x);
    const std::int32_t cy = static_cast<std::int32_t>(y);
    const std::int32_t mapSize = static_cast<std::int32_t>(map_size);

    // 1. Claims of the military buildings within 100 tiles.
    for (std::int32_t i = -kBuildingSearchRadius; i <= kBuildingSearchRadius; ++i) {
        for (std::int32_t j = -kBuildingSearchRadius; j <= kBuildingSearchRadius; ++j) {
            const std::int32_t tx = cx + i;
            const std::int32_t ty = cy + j;
            if (tx < 0 || tx >= mapSize || ty < 0 || ty >= mapSize) {
                continue;
            }
            const layout::Tile& tile = TileAt(this, static_cast<std::uint32_t>(tx), static_cast<std::uint32_t>(ty));
            if (tile.object_number == 0 || (tile.flags & layout::kTileHasBuilding) == 0) {
                continue;
            }
            const layout::Building& building = buildings[tile.object_number];
            const std::uint32_t entries = InfluenceEntries(building);
            const std::uint32_t owner = building.owner;
            for (std::uint32_t k = 0; k < entries; ++k) {
                const layout::MapOffset& offset = offsets[k];
                const std::int32_t ci = offset.dx + i + kScratchRadius;
                const std::int32_t cj = offset.dy + j + kScratchRadius;
                if (ci < 0 || ci > kScratchLast || cj < 0 || cj > kScratchLast) {
                    continue;
                }
                std::uint8_t& cell = ScratchCell(this, ci, cj, owner);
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
            layout::Tile& tile = TileAt(this, ux, uy);
            const std::int32_t ci = i + kScratchRadius;
            const std::int32_t cj = j + kScratchRadius;
            const std::uint8_t owner = tile.owner;
            if (owner == kFree) {
                const std::uint32_t player = StrongestClaim(this, ci, cj);
                if (player == kNoPlayer) {
                    continue;
                }
                SetOwnerOfFreeTile(ux, uy, player);
                tile.flags |= layout::kTileOwned;
                continue;
            }
            if (ScratchCell(this, ci, cj, owner) != 0) {
                tile.flags |= layout::kTileOwned;
                continue;
            }
            tile.flags &= static_cast<std::uint8_t>(~layout::kTileOwned);
            const std::uint32_t player = StrongestClaim(this, ci, cj);
            if (player == kNoPlayer) {
                continue;
            }
            if ((tile.flags & layout::kTileBuildingFootprint) != 0) {
                DestroyBuildingAt(ux, uy);
            }
            ClearTileOwner(ux, uy);
            SetOwnerOfFreeTile(ux, uy, player);
            tile.flags |= layout::kTileOwned;
        }
    }

    // 3. Border marks.
    for (std::int32_t i = -kBorderRadius; i <= kBorderRadius; ++i) {
        for (std::int32_t j = -kBorderRadius; j <= kBorderRadius; ++j) {
            UpdateBorderFlagsAround(x + static_cast<std::uint32_t>(i), y + static_cast<std::uint32_t>(j));
        }
    }
}

S3RE_METHOD(0x00519a90, CGameData::RecalculateTerritory);

}  // namespace s3re::game
