// Counting helpers of the game-end check CLogicThread::CheckGameEnd
// (0x511c50; also called by 0x5145c0 and ProcessEvents). They take the
// logic thread in ECX and reach the world through this+0x3a0.
//
// CLogicThread::CountMilitaryBuildings (0x00514a00): (int32 out[20]):
//   zeroes out[0..19], then for each building 1..count (count at
//   world+0x1499e60, re-read every round; 0x3a-byte records at
//   world+0x1499e64) whose player byte (+0x0) is not 0xff, byte +0x21 is 0
//   and type byte (+0x6) is 0xf, 0x10 or 0x12, and whose player record
//   (world+0x11943dc + player*0x148) has a non-zero first dword:
//   out[player] += 1. (A player above 19 would write past the 20 entries,
//   as in the original.) EAX (some callers only overwrite AL) = the player
//   byte of the last building looked at, or 0 if there are none.
//   ret 4.
// CLogicThread::CountTilesOwnedBy (0x00514a90): (player, points, count) ->
//   how many of the `count` (signed; none if <= 0) tiles in `points`
//   (int32 x, int32 y pairs) have owner byte (tile +0x8) == player (32-bit
//   compare). ret 0xc.
// CLogicThread::CountTilesOwnedByEither (0x00514ae0): (playerA, playerB,
//   points, count): the same for owner == playerA or owner == playerB.
//   ret 0x10.
// CLogicThread::SumGoldPerPlayer (0x00514b40): (int32 out[20]): zeroes
//   out[0..19], then for each area 1..count (count at world+0xe115dc;
//   0x2e0-byte records at world+0xe145e8) whose player byte (+0x0) is not
//   0xff: walks its list of goods-type-10 piles (head at +0x1e; the area
//   keeps one list per goods type, heads at +0xa + type*2, see
//   area_piles.cpp; next at pile +0xc; 14-byte pile records at
//   world+0x123885c) and adds each pile's amount (byte +0x1) to
//   out[player]. EAX (callers ignore it) = count + 1.
//   ret 4.
// CLogicThread::IsBuildingNear (0x00514bf0): (x, y, radius, type, player)
//   -> AL = 1 if one of the tiles (x + dx, y + dy) of the offset table
//   (world+0x110a588, sorted by distance) with distance <= radius (unsigned)
//   that lie on the map has a building (flag 0x20, building = object
//   number) of that type, finished (byte +0x21 == 0) and owned by player
//   (any owner if player < 0). The first entry is checked only if its
//   distance is <= radius too. Upper bits of EAX are the caller's (only AL
//   is used). ret 0x14.
// CLogicThread::SumGoodsNear (0x00514cc0): (x, y, radius, good, player)
//   -> the summed amounts of the piles (object number, tile without flag
//   0x20) of that good on the same tiles, of tiles owned by player (any
//   if player < 0). ret 0x14.

#include "game/logic/logic_thread_layout.h"
#include "game/replacements.h"
#include "game/world.h"
#include "msvc6/virtual_class.h"
#include "hooks.h"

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

CGameData* WorldOf(CLogicThread* self) {
    return self->world;
}

// The owner of tile (x, y) of a point; the coordinates are not checked
// (TileOffset keeps the original's 32-bit address arithmetic).
std::uint32_t TileOwner(CGameData* world, const std::int32_t* point) {
    const std::uint32_t x = static_cast<std::uint32_t>(point[0]);
    const std::uint32_t y = static_cast<std::uint32_t>(point[1]);
    return TileAtOffset(world, TileOffset(x, y)).owner;
}

}  // namespace

using CountPerPlayerFn = std::uint32_t(__fastcall*)(CLogicThread* self, void* edx, std::int32_t* out);

// Purpose: For the game-end check: counts each player's finished military buildings (small and large towers,
// castles); a player without any has lost.
void __fastcall CLogicThread_CountMilitaryBuildings(CLogicThread* self, void*, std::int32_t* out) {
    std::memset(out, 0, kPlayers * sizeof(std::int32_t));
    for (std::uint32_t building = 1; building <= WorldOf(self)->building_high_water; ++building) {
        CGameData* world = WorldOf(self);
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

// Purpose: For the game-end check: how many of a list of tiles belong to a player (e.g. mission goals like
// 'hold these places').
std::uint32_t __fastcall CLogicThread_CountTilesOwnedBy(CLogicThread* self, void*, std::uint32_t player,
                                                        const std::int32_t* points, std::int32_t count) {
    std::uint32_t result = 0;
    for (std::int32_t i = 0; i < count; ++i) {
        if (TileOwner(WorldOf(self), points + i * 2) == player) {
            ++result;
        }
    }
    return result;
}

// Purpose: Like CountTilesOwnedBy, for tiles owned by either of two players (probably allies).
std::uint32_t __fastcall CLogicThread_CountTilesOwnedByEither(CLogicThread* self, void*, std::uint32_t playerA,
                                                              std::uint32_t playerB, const std::int32_t* points,
                                                              std::int32_t count) {
    std::uint32_t result = 0;
    for (std::int32_t i = 0; i < count; ++i) {
        const std::uint32_t owner = TileOwner(WorldOf(self), points + i * 2);
        if (owner == playerA || owner == playerB) {
            ++result;
        }
    }
    return result;
}

// Purpose: For the game-end check: how much gold each player has lying in their areas (campaign goals like
// 'don't let the enemy collect 70 gold').
void __fastcall CLogicThread_SumGoldPerPlayer(CLogicThread* self, void*, std::int32_t* out) {
    std::memset(out, 0, kPlayers * sizeof(std::int32_t));
    std::uint32_t area = 1;
    for (; area <= WorldOf(self)->area_high_water; ++area) {
        CGameData* world = WorldOf(self);
        const Area& record = world->areas[area];
        const std::uint32_t player = record.player;
        if (player == kNoPlayer) {
            continue;
        }
        for (std::uint32_t pile = record.piles_by_goods[kGoods10]; pile != 0;
             pile = WorldOf(self)->piles[pile].next) {
            out[player] += world->piles[pile].amount;
        }
    }
}

// Purpose: For campaign mission goals: whether a finished building of a given type (of a given player, or of
// anyone) stands within a radius around a place, e.g. 'build a large temple near the river'.
bool __fastcall CLogicThread_IsBuildingNear(CLogicThread* self, void*, std::uint32_t x, std::uint32_t y,
                                            std::uint32_t radius, std::uint32_t type, std::int32_t player) {
    CGameData* world = WorldOf(self);
    bool found = false;
    // The offset table is sorted by distance (unsigned compares, as the original).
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

// Purpose: For campaign mission goals: how many goods of a type lie on free piles (not in buildings) within a
// radius around a place, of piles on one player's land or anywhere.
std::uint32_t __fastcall CLogicThread_SumGoodsNear(CLogicThread* self, void*, std::uint32_t x, std::uint32_t y,
                                                   std::uint32_t radius, std::uint32_t good, std::int32_t player) {
    CGameData* world = WorldOf(self);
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

S3RE_HOOK(0x00514a00, CLogicThread_CountMilitaryBuildings, decltype(&CLogicThread_CountMilitaryBuildings),
          Original_CLogicThread_CountMilitaryBuildings, CLogicThread_CountMilitaryBuildings);
using CountOwnedFn = decltype(&CLogicThread_CountTilesOwnedBy);
S3RE_HOOK(0x00514a90, CLogicThread_CountTilesOwnedBy, CountOwnedFn, Original_CLogicThread_CountTilesOwnedBy,
          CLogicThread_CountTilesOwnedBy);
using CountOwnedEitherFn = decltype(&CLogicThread_CountTilesOwnedByEither);
S3RE_HOOK(0x00514ae0, CLogicThread_CountTilesOwnedByEither, CountOwnedEitherFn,
          Original_CLogicThread_CountTilesOwnedByEither, CLogicThread_CountTilesOwnedByEither);
S3RE_HOOK(0x00514b40, CLogicThread_SumGoldPerPlayer, decltype(&CLogicThread_SumGoldPerPlayer),
          Original_CLogicThread_SumGoldPerPlayer, CLogicThread_SumGoldPerPlayer);
using IsBuildingNearFn = decltype(&CLogicThread_IsBuildingNear);
S3RE_HOOK(0x00514bf0, CLogicThread_IsBuildingNear, IsBuildingNearFn, Original_CLogicThread_IsBuildingNear,
          CLogicThread_IsBuildingNear);
using SumGoodsNearFn = decltype(&CLogicThread_SumGoodsNear);
S3RE_HOOK(0x00514cc0, CLogicThread_SumGoodsNear, SumGoodsNearFn, Original_CLogicThread_SumGoodsNear,
          CLogicThread_SumGoodsNear);

}  // namespace s3re::game
