// Counting helpers of the game-end check (CLogicThread::CheckGameEnd, game_end_check.cpp).

#include "game/logic/logic_thread_layout.h"
#include "game/replacements.h"
#include "game/world.h"
#include "msvc6/virtual_class.h"
#include "registration.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using layout::Area;
using layout::Building;
using layout::kTileHasBuilding;
using layout::MapOffset;
using layout::Tile;

// Goods type whose piles SumGoldPerPlayer sums (list head at area +0x1e).
constexpr std::uint32_t kGoods10 = 10;
static_assert(offsetof(Area, piles_by_goods) + kGoods10 * 2 == 0x1e);

constexpr std::uint32_t kNoPlayer = 0xff;
constexpr std::uint32_t kPlayers = layout::kPlayers;

CGameData* WorldOf(CLogicThread* self) { return self->world.get(); }

// The owner of tile (x, y) of a point; the coordinates are not checked
// (TileOffset keeps the original's 32-bit address arithmetic).
std::uint32_t TileOwner(CGameData* world, const std::int32_t* point) {
    const std::uint32_t x = static_cast<std::uint32_t>(point[0]);
    const std::uint32_t y = static_cast<std::uint32_t>(point[1]);
    return TileAtOffset(world, TileOffset(x, y)).owner;
}

}  // namespace

// Counts each player's finished military buildings (small and large towers, castles) of the active players; a player
// without any has lost. `out` is indexed by the building's owner without a check.
void CLogicThread::CountMilitaryBuildings(std::int32_t* out) {
    std::memset(out, 0, kPlayers * sizeof(std::int32_t));
    for (std::uint32_t building = 1; building <= WorldOf(this)->building_high_water; ++building) {
        CGameData* world = WorldOf(this);
        const Building& record = world->buildings[building];
        const std::uint32_t player = record.owner;
        if (player == kNoPlayer || record.buildup != 0) {
            continue;
        }
        const BuildingType type = record.art;
        if (type != BuildingType::SmallTower && type != BuildingType::LargeTower && type != BuildingType::Castle) {
            continue;
        }
        if (world->players[player].active != 0) {  // players above 19 read past the records
            out[player] += 1;
        }
    }
}

// How many of the `count` (x, y) pairs in `points` are tiles of a player (mission goals like 'hold these places').
std::uint32_t CLogicThread::CountTilesOwnedBy(std::uint32_t player, const std::int32_t* points, std::int32_t count) {
    std::uint32_t result = 0;
    for (std::int32_t i = 0; i < count; ++i) {
        if (TileOwner(WorldOf(this), points + i * 2) == player) {
            ++result;
        }
    }
    return result;
}

// Like CountTilesOwnedBy, for tiles owned by either of two players (probably allies).
std::uint32_t CLogicThread::CountTilesOwnedByEither(std::uint32_t playerA, std::uint32_t playerB,
                                                    const std::int32_t* points, std::int32_t count) {
    std::uint32_t result = 0;
    for (std::int32_t i = 0; i < count; ++i) {
        const std::uint32_t owner = TileOwner(WorldOf(this), points + i * 2);
        if (owner == playerA || owner == playerB) {
            ++result;
        }
    }
    return result;
}

// How much gold each player has lying in their areas (campaign goals like 'don't let the enemy collect 70 gold').
void CLogicThread::SumGoldPerPlayer(std::int32_t* out) {
    std::memset(out, 0, kPlayers * sizeof(std::int32_t));
    std::uint32_t area = 1;
    for (; area <= WorldOf(this)->area_high_water; ++area) {
        CGameData* world = WorldOf(this);
        const Area& record = world->areas[area];
        const std::uint32_t player = record.player;
        if (player == kNoPlayer) {
            continue;
        }
        for (std::uint32_t pile = record.piles_by_goods[kGoods10]; pile != 0; pile = WorldOf(this)->piles[pile].next) {
            out[player] += world->piles[pile].amount;
        }
    }
}

// For campaign mission goals: whether a finished building of a given type (of a given player, or of anyone for a
// negative one) stands within a radius around a place, e.g. 'build a large temple near the river'.
bool CLogicThread::IsBuildingNear(std::uint32_t x, std::uint32_t y, std::uint32_t radius, std::uint32_t type,
                                  std::int32_t player) {
    CGameData* world = WorldOf(this);
    bool found = false;
    // The offset table is sorted by distance.
    if (static_cast<std::uint32_t>(world->offsets[0].distance) > radius) {
        return false;
    }
    for (std::uint32_t k = 0; !found; ++k) {
        const MapOffset& offset = world->offsets[k];
        const std::uint32_t tx = static_cast<std::uint32_t>(offset.dx) + x;
        const std::uint32_t ty = static_cast<std::uint32_t>(offset.dy) + y;
        if (tx < world->map_size && ty < world->map_size) {
            const Tile& tile = TileAtOffset(world, TileOffset(tx, ty));
            if ((tile.flags & kTileHasBuilding) != 0) {
                const Building& building = world->buildings[tile.object_number];
                if (Value(building.art) == type && building.buildup == 0 &&
                    (player < 0 || building.owner == static_cast<std::uint32_t>(player))) {
                    found = true;
                }
            }
        }
        if (static_cast<std::uint32_t>(world->offsets[k + 1].distance) > radius) {
            break;
        }
    }
    return found;
}

// For campaign mission goals: how many goods of a type lie on free piles (not in buildings) within a radius around a
// place, of piles on one player's land or anywhere.
std::uint32_t CLogicThread::SumGoodsNear(std::uint32_t x, std::uint32_t y, std::uint32_t radius, std::uint32_t good,
                                         std::int32_t player) {
    CGameData* world = WorldOf(this);
    std::uint32_t sum = 0;
    if (static_cast<std::uint32_t>(world->offsets[0].distance) > radius) {
        return 0;
    }
    for (std::uint32_t k = 0;; ++k) {
        const MapOffset& offset = world->offsets[k];
        const std::uint32_t tx = static_cast<std::uint32_t>(offset.dx) + x;
        const std::uint32_t ty = static_cast<std::uint32_t>(offset.dy) + y;
        if (tx < world->map_size && ty < world->map_size) {
            const Tile& tile = TileAtOffset(world, TileOffset(tx, ty));
            const std::uint32_t pile = tile.object_number;
            if (pile != 0 && (tile.flags & kTileHasBuilding) == 0 && Value(world->piles[pile].good) == good &&
                (player < 0 || tile.owner == static_cast<std::uint32_t>(player))) {
                sum += world->piles[pile].amount;
            }
        }
        if (static_cast<std::uint32_t>(world->offsets[k + 1].distance) > radius) {
            break;
        }
    }
    return sum;
}

S3RE_METHOD(0x00514a00, CLogicThread::CountMilitaryBuildings);
S3RE_METHOD(0x00514a90, CLogicThread::CountTilesOwnedBy);
S3RE_METHOD(0x00514ae0, CLogicThread::CountTilesOwnedByEither);
S3RE_METHOD(0x00514b40, CLogicThread::SumGoldPerPlayer);
S3RE_METHOD(0x00514bf0, CLogicThread::IsBuildingNear);
S3RE_METHOD(0x00514cc0, CLogicThread::SumGoodsNear);

}  // namespace s3re::game
