// The players' start towns on a map without buildings (random maps and maps without a buildings chunk).
//
// PlaceTown puts down a small tower with its ground, a swordsman in it, and the start settlers and goods, by the amount of
// start goods of the game settings (low, medium, high); a computer player gets 10 more swordsmen.
//
// AddPlayerTowns looks for a place for each player without a town: near its start position, or at random places (up to
// 1,000,000 attempts, IsGoodStartPosition). On a symmetric random map the players of the other teams get the mirrored
// positions: symmetry 1 (y, x); 2 (size - y - 1, size - x - 1); 3 (y, x), (size - y - 1, size - x - 1) and (size - x - 1,
// size - y - 1) for teams 1, 2, 3. A player without a place is taken out of the game.
//
// Quirks kept: symmetry 2 with a start position uses the mirror (y, x) like symmetry 1. Symmetry 3 checks only team 1's
// player before placing the teams 2 and 3: a missing one gets PlaceTown(-1, ...), which writes outside the player table
// (symmetric random maps have no start positions, so the game never does this).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/job_ids.h"
#include "game/enums/settler_types.h"
#include "game/globals.h"
#include "game/replacements.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/world.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

using layout::Player;
using layout::Settler;

using B = BuildingType;
using G = Good;
using S = SettlerType;

std::uint32_t Distance(std::uint32_t x1, std::uint32_t y1, std::uint32_t x2, std::uint32_t y2) {
    return TileDistance(x1, y1, x2, y2);
}

// The start building: a small tower (the castle would be 18).
constexpr B kStartBuilding = B::SmallTower;
constexpr std::uint32_t kLayoutTypes = kBuildingTypeCount;

// Building layout markers (building_sites.cpp).
constexpr std::uint32_t kMarkFootprint = 0x80000000;
constexpr std::uint32_t kMarkNoStakes = 0x80000001;
constexpr std::uint32_t kMarkBorder = 0x80000002;
constexpr std::uint32_t kMarkEnd = 0x80000003;

// The levelling window (digger_footprints[0]): 31 x 31 heights around the
// building, cell i * 31 + j for tile (x - 15 + i, y - 15 + j).
constexpr std::int32_t kGrid = 31;
constexpr std::int32_t kGridCentre = 15;

constexpr std::uint16_t kNoGarrison = 0xffff;
constexpr std::uint32_t kComputerPlayer = 2;  // Player::active

// GameSettings::StartGoods.
constexpr std::uint32_t kGoodsLow = 1;
constexpr std::uint32_t kGoodsMedium = 2;
constexpr std::uint32_t kGoodsMapOwn = 0;  // the map's own setting; placed like medium

struct SettlerGroup {
    std::uint32_t count;
    S type;
    std::int32_t dx, dy;
};

struct GoodsDrop {
    G good;
    std::uint32_t amount;
};

// 0x506f68: low start goods.
constexpr SettlerGroup kLowSettlers[] = {
    {1, S::Smith, -8, -16},    {2, S::Miner, -8, -16},  {16, S::Carrier, -8, -16},
    {6, S::Swordsman1, 8, 16}, {1, S::Bowman1, 14, 10}, {1, S::Pikeman1, -4, 10},
};
constexpr GoodsDrop kLowGoods[] = {
    {G::Board, 8},  {G::Board, 4}, {G::Stone, 8},   {G::Stone, 4}, {G::Shovel, 5},
    {G::Hammer, 6}, {G::Axe, 3},   {G::Pickaxe, 2}, {G::Saw, 1},
};

// 0x5072af: medium start goods (also the map's own setting).
constexpr SettlerGroup kMediumSettlers[] = {
    {2, S::Smith, -8, -16},     {4, S::Miner, -8, -16},  {32, S::Carrier, -8, -16},
    {10, S::Swordsman1, 8, 16}, {2, S::Bowman1, 14, 10}, {2, S::Pikeman1, -4, 10},
};
constexpr GoodsDrop kMediumGoods[] = {
    {G::Board, 8}, {G::Board, 7},   {G::Board, 5},  {G::Board, 5},      {G::Stone, 8},   {G::Stone, 5},
    {G::Stone, 7}, {G::Stone, 5},   {G::Shovel, 6}, {G::Shovel, 4},     {G::Hammer, 8},  {G::Hammer, 7},
    {G::Axe, 6},   {G::Pickaxe, 4}, {G::Saw, 2},    {G::FishingRod, 1}, {G::Scythe, 1},  {G::Fish, 3},
    {G::Bread, 7}, {G::Meat, 5},    {G::Coal, 8},   {G::Coal, 7},       {G::IronOre, 5},
};
constexpr SettlerGroup kMediumDonkeys = {4, S::Donkey, 3, 6};

// 0x50706b: high start goods.
constexpr SettlerGroup kHighSettlers[] = {
    {3, S::Smith, -8, -16},     {6, S::Miner, -8, -16},  {50, S::Carrier, -8, -16},
    {12, S::Swordsman1, 8, 16}, {4, S::Bowman1, 14, 10}, {4, S::Pikeman1, -4, 10},
};
constexpr GoodsDrop kHighGoods[] = {
    {G::Board, 8},   {G::Board, 7},  {G::Board, 5},      {G::Board, 6},   {G::Board, 4},  {G::Stone, 8},
    {G::Stone, 5},   {G::Stone, 7},  {G::Stone, 6},      {G::Stone, 5},   {G::Shovel, 8}, {G::Shovel, 5},
    {G::Shovel, 2},  {G::Hammer, 8}, {G::Hammer, 7},     {G::Hammer, 6},  {G::Hammer, 4}, {G::Axe, 8},
    {G::Pickaxe, 5}, {G::Saw, 3},    {G::FishingRod, 2}, {G::Scythe, 3},  {G::Coal, 8},   {G::Coal, 7},
    {G::Coal, 6},    {G::Coal, 5},   {G::IronOre, 7},    {G::IronOre, 5}, {G::Fish, 3},   {G::Bread, 7},
    {G::Meat, 5},    {G::Fish, 4},   {G::Bread, 8},      {G::Meat, 3},
};
constexpr SettlerGroup kHighDonkeys = {6, S::Donkey, 3, 6};

// 0x507473: a computer player's extra soldiers.
constexpr SettlerGroup kComputerSoldiers = {10, S::Swordsman1, 8, 16};

void Spawn(CGameData* world, std::uint32_t player, std::uint32_t x, std::uint32_t y, const SettlerGroup& group) {
    world->SpawnSettlersAround(group.count, Value(group.type), player, x + group.dx, y + group.dy);
}

template <std::size_t SettlerCount, std::size_t GoodsCount>
void PlaceStartGoods(CGameData* world, std::uint32_t player, std::uint32_t x, std::uint32_t y,
                     const SettlerGroup (&settlers)[SettlerCount], const GoodsDrop (&goods)[GoodsCount]) {
    for (const SettlerGroup& group : settlers) {
        Spawn(world, player, x, y, group);
    }
    for (const GoodsDrop& drop : goods) {
        world->DropGoodNear(Value(drop.good), drop.amount, x, y);
    }
}

// The tower's footprint becomes a building's ground: the first part is blocked and loses its landscape objects, the rest only
// gets the footprint flag; all of it is walked on.
void MarkStartFootprint(CGameData* world, std::uint32_t race, std::uint32_t x, std::uint32_t y) {
    const std::uint32_t* p = g_buildingLayouts[race * kLayoutTypes + Value(kStartBuilding)];
    while (*p++ != kMarkFootprint) {
    }
    for (; *p != kMarkNoStakes; p += 2) {
        const std::uint32_t tx = p[0] + x;
        const std::uint32_t ty = p[1] + y;
        TileAtOffset(world, TileOffset(tx, ty)).flags |= layout::kTileBuildingFootprint;
        world->BlockTile(tx, ty);
        TileAtOffset(world, TileOffset(tx, ty)).object = 0;
        world->WearPath(tx, ty);
    }
    ++p;
    while (*p != kMarkEnd) {
        if (*p == kMarkBorder) {
            ++p;  // the pair after it is read without an end check
        }
        const std::uint32_t tx = p[0] + x;
        const std::uint32_t ty = p[1] + y;
        TileAtOffset(world, TileOffset(tx, ty)).flags |= layout::kTileBuildingFootprint;
        world->WearPath(tx, ty);
        p += 2;
    }
}

// 0x506e3a: the levelled heights from the window, then the
// shading around every tile of it.
void ApplyLevelledHeights(CGameData* world, std::uint32_t x, std::uint32_t y) {
    for (std::int32_t j = 0; j < kGrid; ++j) {
        for (std::int32_t i = 0; i < kGrid; ++i) {
            TileAtOffset(world, TileOffset(x - kGridCentre + i, y - kGridCentre + j)).height =
                world->digger_footprints[0][i * kGrid + j];
        }
    }
    for (std::int32_t j = 0; j < kGrid; ++j) {
        for (std::int32_t i = 0; i < kGrid; ++i) {
            world->UpdateShadeAround(x + i - kGridCentre, y + j - kGridCentre);
        }
    }
}

// 0x506eed: the first soldier sits in the tower.
void GarrisonStartTower(CGameData* world, std::uint32_t building, std::uint32_t player, std::uint32_t x,
                        std::uint32_t y) {
    const std::uint32_t settler = world->CreateSettler(x, y, Value(S::Swordsman1), player);
    world->buildings[building].garrison = static_cast<std::uint16_t>(settler);
    Settler& soldier = world->settlers[settler];
    soldier.next = 0;
    soldier.job = SettlerJob::SwordsmanInTower;
    soldier.building = static_cast<std::uint16_t>(building);
    TileAtOffset(world, TileOffset(soldier.x, soldier.y)).settler = 0;
    soldier.counter = 0;
}

}  // namespace

// 0x506cf0: Builds a player's start town at a start position: the first tower with its soldier, the start settlers and
// the start goods (by the game's start-goods setting).
void CGameData::PlaceTown(std::uint32_t player, std::uint32_t x, std::uint32_t y) {
    DebugLog(texts::kPlacingTown, player, x, y);
    const std::uint32_t building = AddBuildingSite(x, y, player, Value(kStartBuilding));
    Player& record = players[player];
    MarkStartFootprint(this, static_cast<std::uint32_t>(record.race), x, y);
    ApplyLevelledHeights(this, x, y);
    BuildingDone(building);
    buildings[building].garrison = kNoGarrison;
    RecalculateTerritory(x, y);
    GarrisonStartTower(this, building, player, x, y);

    const std::uint32_t level = g_gameSettings->StartGoods();
    if (level == kGoodsLow) {
        PlaceStartGoods(this, player, x, y, kLowSettlers, kLowGoods);
    } else if (level == kGoodsMapOwn || level == kGoodsMedium) {
        PlaceStartGoods(this, player, x, y, kMediumSettlers, kMediumGoods);
        Spawn(this, player, x, y, kMediumDonkeys);
    } else {
        PlaceStartGoods(this, player, x, y, kHighSettlers, kHighGoods);
        Spawn(this, player, x, y, kHighDonkeys);
    }
    if (static_cast<std::uint32_t>(record.active) == kComputerPlayer) {
        Spawn(this, player, x, y, kComputerSoldiers);
    }
    record.town_placed = 1;
    record.start_x = static_cast<std::int32_t>(x);
    record.start_y = static_cast<std::int32_t>(y);
}

namespace {

constexpr std::uint32_t kPlayers = 20;
constexpr std::int32_t kNoStartPosition = -1;
constexpr std::uint32_t kNoPlayer = 0xffffffff;  // FindPlayerByField0C: none
constexpr std::uint32_t kRandomAttempts = 1000000;
constexpr std::uint32_t kCircleEntries = 10000;  // offset entries tried around a given start position
constexpr std::uint32_t kMirrorDistance = 60;    // a town and its mirror image must be further apart

// The mirror teams (Player::team): FindPlayerByField0C(1..3) finds the
// player that gets the first, second and third mirror image.
constexpr std::uint32_t kMirrorTeam1 = 1;
constexpr std::uint32_t kMirrorTeam2 = 2;
constexpr std::uint32_t kMirrorTeam3 = 3;

// world+0x2d274, the random map's symmetry.
constexpr std::int32_t kSymmetryNone = 0;
constexpr std::int32_t kSymmetryAntiDiagonal = 2;  // (x, y) <-> (size - y - 1, size - x - 1)
constexpr std::int32_t kSymmetryFour = 3;          // both, and their combination

// Random positions: margin + (r & 0xffff) * (size - 2 * margin + 1) / 65536.
constexpr std::int32_t kSmallMargin = 16;  // span size - 31
constexpr std::int32_t kLargeMargin = 32;  // span size - 63

struct Position {
    std::uint32_t x, y;
};

std::uint32_t FindMirrorPlayer(CGameData* world, std::uint32_t team) { return world->FindPlayerByField0C(team); }

bool IsGoodStart(CGameData* world, std::uint32_t player, Position at, std::uint32_t attempt) {
    return world->IsGoodStartPosition(player, at.x, at.y, attempt) != 0;
}

bool IsFreeSite(CGameData* world, std::uint32_t player, Position at) {
    return world->IsFreeSmallTowerSite(player, at.x, at.y) != 0;
}

void PlaceTownAt(CGameData* world, std::uint32_t player, Position at) { world->PlaceTown(player, at.x, at.y); }

// 0x50753c: one random coordinate (signed arithmetic as the
// original's imul / cdq / sar).
std::uint32_t RandomCoordinate(CGameData* world, std::int32_t margin) {
    const std::uint32_t r = world->Random() & 0xffff;
    const std::int32_t span = static_cast<std::int32_t>(world->map_size) - 2 * margin + 1;
    const auto product = static_cast<std::int32_t>(r * static_cast<std::uint32_t>(span));
    return static_cast<std::uint32_t>(product / 65536 + margin);
}

Position RandomPosition(CGameData* world, std::int32_t margin) {
    const std::uint32_t x = RandomCoordinate(world, margin);
    const std::uint32_t y = RandomCoordinate(world, margin);
    return {x, y};
}

Position Swapped(Position at) { return {at.y, at.x}; }

// (size - y - 1, size - x - 1).
Position AntiDiagonal(CGameData* world, Position at) {
    return {world->map_size - at.y - 1, world->map_size - at.x - 1};
}

bool FarFromMirror(Position at, Position mirror) { return Distance(at.x, at.y, mirror.x, mirror.y) > kMirrorDistance; }

// Places the players with their positions, each after a second
// IsGoodStartPosition on its position (that leaves the levelling plan
// PlaceTown uses).
void PlaceRandomTowns(CGameData* world, std::uint32_t attempt, const std::uint32_t* players, const Position* at,
                      int count) {
    for (int k = 0; k < count; ++k) {
        IsGoodStart(world, players[k], at[k], attempt);
        PlaceTownAt(world, players[k], at[k]);
    }
}

// 0x50752e (symmetry 0), 0x50766b..0x507793 (1), 0x50786b..0x5079e6
// (2), 0x507abe (3): random start positions. Returns false when
// none was found.
bool PlaceAtRandomPosition(CGameData* world, std::uint32_t player, std::int32_t symmetry) {
    const std::int32_t margin = symmetry == kSymmetryNone || symmetry == kSymmetryFour ? kSmallMargin : kLargeMargin;
    for (std::uint32_t attempt = 0; attempt != kRandomAttempts; ++attempt) {
        const Position at = RandomPosition(world, margin);
        if (symmetry == kSymmetryNone) {
            if (!IsGoodStart(world, player, at, attempt)) {
                continue;
            }
            DebugLog(texts::kPositionFound, attempt);
            PlaceTownAt(world, player, at);
            return true;
        }
        // The mirror images, in the order their distances are checked.
        const Position second = symmetry == kSymmetryAntiDiagonal ? AntiDiagonal(world, at) : Swapped(at);
        const Position third = AntiDiagonal(world, at);
        const Position fourth = Swapped(third);
        if (!FarFromMirror(at, second)) {
            continue;
        }
        if (symmetry == kSymmetryFour && !FarFromMirror(at, third)) {
            continue;
        }
        if (!IsGoodStart(world, player, at, attempt)) {
            continue;
        }
        std::uint32_t players[4] = {player};
        Position positions[4] = {at};
        int count = 1;
        const std::uint32_t team1 = FindMirrorPlayer(world, kMirrorTeam1);
        if (team1 == kNoPlayer) {
            DebugLog(texts::kPositionFound, attempt);
            PlaceRandomTowns(world, attempt, players, positions, count);
            return true;
        }
        if (!IsGoodStart(world, team1, second, attempt)) {
            continue;
        }
        players[count] = team1;
        positions[count++] = second;
        if (symmetry != kSymmetryFour) {
            DebugLog(texts::kMirrorPositionFound, attempt);
            PlaceRandomTowns(world, attempt, players, positions, count);
            return true;
        }
        const std::uint32_t team2 = FindMirrorPlayer(world, kMirrorTeam2);
        if (team2 == kNoPlayer) {
            DebugLog(texts::kMirrorPositionFound, attempt);
            PlaceRandomTowns(world, attempt, players, positions, count);
            return true;
        }
        if (!IsGoodStart(world, team2, third, attempt)) {
            continue;
        }
        players[count] = team2;
        positions[count++] = third;
        const std::uint32_t team3 = FindMirrorPlayer(world, kMirrorTeam3);
        if (team3 == kNoPlayer) {
            DebugLog(texts::kTripleMirrorPositionFound, attempt);
            PlaceRandomTowns(world, attempt, players, positions, count);
            return true;
        }
        if (!IsGoodStart(world, team3, fourth, attempt)) {
            continue;
        }
        players[count] = team3;
        positions[count++] = fourth;
        DebugLog(texts::kQuadMirrorPositionFound, attempt);
        PlaceRandomTowns(world, attempt, players, positions, count);
        return true;
    }
    return false;
}

// A town near a given start position, or its mirror player's town:
// IsFreeSmallTowerSite once more (its result ignored), then PlaceTown.
void PlaceCheckedTown(CGameData* world, std::uint32_t player, Position at) {
    IsFreeSite(world, player, at);
    PlaceTownAt(world, player, at);
}

// 0x5075d6 (symmetry 0), 0x5077ae..0x50784f (1), 0x5079eb..0x507aa2
// (2), 0x507d7c (3): a site near the given start position.
// Returns false when none was found.
bool PlaceNearStartPosition(CGameData* world, std::uint32_t player, std::int32_t symmetry, Position start) {
    for (std::uint32_t k = 0; k != kCircleEntries; ++k) {
        const layout::MapOffset& offset = world->offsets[k];
        const Position at = {start.x + offset.dx, start.y + offset.dy};
        if (symmetry == kSymmetryNone) {
            if (!IsFreeSite(world, player, at)) {
                continue;
            }
            PlaceTownAt(world, player, at);
            return true;
        }
        // Symmetry 2 uses the diagonal mirror here too.
        const Position swapped = Swapped(at);
        const Position third = AntiDiagonal(world, at);
        if (!FarFromMirror(at, swapped)) {
            continue;
        }
        if (symmetry == kSymmetryFour && !FarFromMirror(at, third)) {
            continue;
        }
        if (!IsFreeSite(world, player, at)) {
            continue;
        }
        PlaceCheckedTown(world, player, at);
        const std::uint32_t team1 = FindMirrorPlayer(world, kMirrorTeam1);
        if (team1 != kNoPlayer) {
            PlaceCheckedTown(world, team1, swapped);
        }
        if (symmetry == kSymmetryFour) {
            // The teams 2 and 3 are placed whenever team 1's player exists (0x507e71, 0x507e97: the
            // original checks team 1's result, not their own).
            const std::uint32_t team2 = FindMirrorPlayer(world, kMirrorTeam2);
            if (team1 != kNoPlayer) {
                PlaceCheckedTown(world, team2, third);
            }
            const std::uint32_t team3 = FindMirrorPlayer(world, kMirrorTeam3);
            if (team1 != kNoPlayer) {
                PlaceCheckedTown(world, team3, Swapped(third));
            }
        }
        return true;
    }
    return false;
}

}  // namespace

// 0x5074b0: Gives every player of a map without buildings a start town: at its given start position or a random good
// one, mirrored for the other teams on a symmetric random map.
void CGameData::AddPlayerTowns() {
    for (std::uint32_t player = 0; player < kPlayers; ++player) {
        Player& record = players[player];
        if (record.active == 0 || record.town_placed != 0) {  // +0x18: the town is placed
            continue;
        }
        DebugLog(texts::kPlacingPlayer, player);
        const std::int32_t symmetry = random_map_symmetry;
        if (static_cast<std::uint32_t>(symmetry) > static_cast<std::uint32_t>(kSymmetryFour)) {
            continue;
        }
        if (record.start_x == kNoStartPosition) {
            if (!PlaceAtRandomPosition(this, player, symmetry)) {
                DebugLog(texts::kNoRandomPosition);
                record.active = 0;
            }
        } else {
            const Position start = {static_cast<std::uint32_t>(record.start_x),
                                    static_cast<std::uint32_t>(record.start_y)};
            if (!PlaceNearStartPosition(this, player, symmetry, start)) {
                DebugLog(texts::kNoCirclePosition);
                record.active = 0;
            }
        }
    }
}

S3RE_METHOD(0x00506cf0, CGameData::PlaceTown);
S3RE_METHOD(0x005074b0, CGameData::AddPlayerTowns);

}  // namespace s3re::game
