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
constexpr int kGoods10 = 10;
static_assert(offsetof(Area, piles_by_goods) + kGoods10 * 2 == 0x1e);

constexpr int kNoPlayer = 0xff;
constexpr int kPlayers = layout::kPlayers;

CGameData* WorldOf(CLogicThread* self) { return self->world.get(); }

// The owner of tile (x, y) of a point; the coordinates are not checked
// (TileOffset keeps the original's 32-bit address arithmetic).
int TileOwner(CGameData* world, const int* point) {
    const int x = point[0];
    const int y = point[1];
    return TileAtOffset(world, TileOffset(x, y)).owner;
}

}  // namespace

// Counts each player's finished military buildings (small and large towers, castles) of the active players; a player
// without any has lost. `out` is indexed by the building's owner without a check.
void CLogicThread::CountMilitaryBuildings(int* out) {
    std::memset(out, 0, kPlayers * sizeof(std::int32_t));
    for (int building = 1; building <= WorldOf(this)->building_high_water; ++building) {
        CGameData* world = WorldOf(this);
        const Building& record = world->buildings[building];
        const int player = record.owner;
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
int CLogicThread::CountTilesOwnedBy(int player, const int* points, int count) {
    int result = 0;
    for (int i = 0; i < count; ++i) {
        if (TileOwner(WorldOf(this), points + i * 2) == player) {
            ++result;
        }
    }
    return result;
}

// Like CountTilesOwnedBy, for tiles owned by either of two players (probably allies).
int CLogicThread::CountTilesOwnedByEither(int playerA, int playerB, const int* points, int count) {
    int result = 0;
    for (int i = 0; i < count; ++i) {
        const int owner = TileOwner(WorldOf(this), points + i * 2);
        if (owner == playerA || owner == playerB) {
            ++result;
        }
    }
    return result;
}

// How much gold each player has lying in their areas (campaign goals like 'don't let the enemy collect 70 gold').
void CLogicThread::SumGoldPerPlayer(int* out) {
    std::memset(out, 0, kPlayers * sizeof(std::int32_t));
    int area = 1;
    for (; area <= WorldOf(this)->area_high_water; ++area) {
        CGameData* world = WorldOf(this);
        const Area& record = world->areas[area];
        const int player = record.player;
        if (player == kNoPlayer) {
            continue;
        }
        for (int pile = record.piles_by_goods[kGoods10]; pile != 0; pile = WorldOf(this)->piles[pile].next) {
            out[player] += world->piles[pile].amount;
        }
    }
}

// For campaign mission goals: whether a finished building of a given type (of a given player, or of anyone for a
// negative one) stands within a radius around a place, e.g. 'build a large temple near the river'.
bool CLogicThread::IsBuildingNear(int x, int y, int radius, int type, int player) {
    CGameData* world = WorldOf(this);
    bool found = false;
    // The offset table is sorted by distance.
    if (world->offsets[0].distance > radius) {
        return false;
    }
    for (int k = 0; !found; ++k) {
        const MapOffset& offset = world->offsets[k];
        const int tx = offset.dx + x;
        const int ty = offset.dy + y;
        if (world->IsOnMap(tx, ty)) {
            const Tile& tile = TileAtOffset(world, TileOffset(tx, ty));
            if ((tile.flags & kTileHasBuilding) != 0) {
                const Building& building = world->buildings[tile.object_number];
                if (Value(building.art) == type && building.buildup == 0 && (player < 0 || building.owner == player)) {
                    found = true;
                }
            }
        }
        if (world->offsets[k + 1].distance > radius) {
            break;
        }
    }
    return found;
}

// For campaign mission goals: how many goods of a type lie on free piles (not in buildings) within a radius around a
// place, of piles on one player's land or anywhere.
int CLogicThread::SumGoodsNear(int x, int y, int radius, int good, int player) {
    CGameData* world = WorldOf(this);
    int sum = 0;
    if (world->offsets[0].distance > radius) {
        return 0;
    }
    for (int k = 0;; ++k) {
        const MapOffset& offset = world->offsets[k];
        const int tx = offset.dx + x;
        const int ty = offset.dy + y;
        if (world->IsOnMap(tx, ty)) {
            const Tile& tile = TileAtOffset(world, TileOffset(tx, ty));
            const int pile = tile.object_number;
            if (pile != 0 && (tile.flags & kTileHasBuilding) == 0 && Value(world->piles[pile].good) == good &&
                (player < 0 || tile.owner == player)) {
                sum += world->piles[pile].amount;
            }
        }
        if (world->offsets[k + 1].distance > radius) {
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
