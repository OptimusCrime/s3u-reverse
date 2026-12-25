// The input script's actions make-building and make-unit (input_script.cpp):
// buildings and settlers for pictures (tools/check_screens.py) that a short
// game never has, such as every building of every race.
//
// They change the game, identically in original and ours mode: they run on
// the logic thread before a step, in original mode too, read only the
// deterministic world and use the game's own functions, as the map loader
// 0x4fd540 does for the buildings and settlers of a map file:
//   finished building  a place the build menu would allow (CheckBuildingSite
//                      0x4d99e0, mode 0), AddBuildingSite 0x4dd280, buildup 0,
//                      BuildingDone 0x4dbc50; a tower or castle gets one
//                      swordsman and its land, as PlaceTown 0x506cf0 does
//   site               CheckBuildingSite mode 1, as the build command does; with a
//                      percentage above 2 as if that share of its material were built in
//                      (PrepareDrawData 0x51f110 computes the progress it draws from it)
//   settler            CreateSettler 0x50c9e0; catapults and ships
//                      CreateSevenTileUnit 0x50dd20

#include "tooling/showroom.h"

#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/job_ids.h"
#include "game/enums/objects.h"
#include "game/enums/settler_types.h"
#include "game/enums/terrain.h"
#include "game/layout.h"
#include "game/world.h"
#include "log.h"
#include "tooling/spell_test.h"

#include <iterator>

namespace s3re::tooling {

namespace {

using game::BuildingType;
using game::SettlerType;
using game::Value;
using U = std::uint32_t;

S3RE_CODE_CONSTANT std::uintptr_t kCheckBuildingSite = S3RE_CODE(0x004d99e0, CGameData_CheckBuildingSite);
S3RE_CODE_CONSTANT std::uintptr_t kAddBuildingSite = S3RE_CODE(0x004dd280, CGameData_AddBuildingSite);
S3RE_CODE_CONSTANT std::uintptr_t kBuildingDone = S3RE_CODE(0x004dbc50, CGameData_BuildingDone);
S3RE_CODE_CONSTANT std::uintptr_t kRecalculateTerritory = S3RE_CODE(0x00519a90, CGameData_RecalculateTerritory);
S3RE_CODE_CONSTANT std::uintptr_t kCreateSettler = S3RE_CODE(0x0050c9e0, CGameData_CreateSettler);
S3RE_CODE_CONSTANT std::uintptr_t kCreateSevenTileUnit = S3RE_CODE(0x0050dd20, CGameData_CreateSevenTileUnit);

constexpr U kCheckOnly = 0;
constexpr U kPlaceSite = 1;
constexpr std::int32_t kMargin = 24;                   // tiles kept free at the map's edge
constexpr std::int32_t kBuildingSearchDistance = 110;  // tiles from the home
constexpr std::int32_t kUnitSearchDistance = 20;
constexpr std::uint16_t kNewTowerGarrison = 0xffff;    // while its land is claimed (PlaceTown)
constexpr std::uint8_t kTileFlagsTaken = 0x0f;
constexpr std::int32_t kSevenTiles[7][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}, {-1, 0}, {-1, -1}, {0, -1}};

using SettlerFn = U(__fastcall*)(game::CGameData*, void*, U, U, U, U);

bool IsMilitary(U type) {
    return type == Value(BuildingType::SmallTower) || type == Value(BuildingType::LargeTower) ||
           type == Value(BuildingType::Castle);
}

// The tower's land and its first soldier, as PlaceTown gives them to a start tower.
void Garrison(game::CGameData* world, U number, U player) {
    game::layout::Building& building = world->buildings[number];
    building.garrison = kNewTowerGarrison;
    using RecalculateFn = void(__fastcall*)(game::CGameData*, void*, U, U);
    reinterpret_cast<RecalculateFn>(kRecalculateTerritory)(world, nullptr, building.x, building.y);
    const U settler = reinterpret_cast<SettlerFn>(kCreateSettler)(world, nullptr, building.x, building.y,
                                                                  Value(SettlerType::Swordsman1), player);
    building.garrison = static_cast<std::uint16_t>(settler);
    game::layout::Settler& soldier = world->settlers[settler];
    soldier.next = 0;
    soldier.job = game::SettlerJob::SwordsmanInTower;
    soldier.building = static_cast<std::uint16_t>(number);
    soldier.counter = 0;
    world->tiles[soldier.x][soldier.y].settler = 0;
}

// A new site at a stage: 1 and 2 are the game's levelling stages, more is per cent of the material.
void BuildUp(game::layout::Building& building, U stage) {
    constexpr std::uint8_t kLevelled = 2;
    constexpr std::uint8_t kWaitsForMaterial = 3;
    if (stage <= kLevelled) {
        building.buildup = static_cast<std::uint8_t>(stage);
        return;
    }
    building.buildup = kWaitsForMaterial;
    const U used = (building.site.boards_missing + building.site.stones_missing) * stage / 100;
    for (U n = 0; n < used; ++n) {
        --(building.site.boards_missing != 0 ? building.site.boards_missing : building.site.stones_missing);
    }
    building.site.materials_used = static_cast<std::uint8_t>(used);
}

// The number of the player's building of the type at (x, y), 0 = none.
U BuildingAtPlace(const game::CGameData* world, U player, U type, U x, U y) {
    for (U n = 1; n < std::size(world->buildings); ++n) {
        const game::layout::Building& b = world->buildings[n];
        if (b.owner == player && Value(b.art) == type && b.x == x && b.y == y) return n;
    }
    return 0;
}

bool FreeFor(const game::CGameData* world, std::int32_t x, std::int32_t y, bool ship) {
    const auto size = static_cast<std::int32_t>(world->map_size);
    if (x < 1 || y < 1 || x >= size - 1 || y >= size - 1) return false;
    const game::layout::Tile& tile = world->tiles[x][y];
    const bool water = (tile.terrain & game::kTerrainClassMask) == game::kTerrainClassWater;
    return tile.settler == 0 && water == ship && (ship || (tile.object == 0 && (tile.flags & kTileFlagsTaken) == 0));
}

}  // namespace

std::uint32_t MakeBuilding(game::CGameData* world, std::uint32_t type, std::uint32_t stage) {
    const auto player = static_cast<U>(world->local_player);
    U homeX = 0;
    U homeY = 0;
    if (type == 0 || type >= game::kBuildingTypeCount || !FindPlayerHome(world, player, homeX, homeY)) {
        return 0;
    }
    using CheckFn = U(__fastcall*)(game::CGameData*, void*, U, U, U, U, U);
    const auto check = reinterpret_cast<CheckFn>(kCheckBuildingSite);
    const auto size = static_cast<std::int32_t>(world->map_size);
    // The nearest place; for a castle the one farthest from home, which makes the most room.
    const bool farthest = type == Value(BuildingType::Castle) && stage == 0;
    bool found = false;
    U x = 0;
    U y = 0;
    for (const game::layout::MapOffset& offset : world->offsets) {
        if (offset.distance > kBuildingSearchDistance || (found && !farthest)) break;
        const std::int32_t tx = static_cast<std::int32_t>(homeX) + offset.dx;
        const std::int32_t ty = static_cast<std::int32_t>(homeY) + offset.dy;
        if (tx < kMargin || ty < kMargin || tx >= size - kMargin || ty >= size - kMargin ||
            world->tiles[tx][ty].owner != player ||
            check(world, nullptr, static_cast<U>(tx), static_cast<U>(ty), type, player, kCheckOnly) == 0) {
            continue;
        }
        found = true;
        x = static_cast<U>(tx);
        y = static_cast<U>(ty);
    }
    if (!found) return 0;
    if (stage != 0) {
        if (check(world, nullptr, x, y, type, player, kPlaceSite) == 0) return 0;
        const U number = BuildingAtPlace(world, player, type, x, y);
        if (number != 0) BuildUp(world->buildings[number], stage);
        return number;
    }
    using AddFn = U(__fastcall*)(game::CGameData*, void*, U, U, U, U);
    const U number = reinterpret_cast<AddFn>(kAddBuildingSite)(world, nullptr, x, y, player, type);
    if (number == 0) return 0;
    world->buildings[number].buildup = 0;
    using DoneFn = void(__fastcall*)(game::CGameData*, void*, U);
    reinterpret_cast<DoneFn>(kBuildingDone)(world, nullptr, number);
    if (IsMilitary(type)) Garrison(world, number, player);
    return number;
}

std::uint32_t MakeUnits(game::CGameData* world, std::uint32_t type, std::uint32_t count, std::uint32_t x,
                        std::uint32_t y) {
    const auto player = static_cast<U>(world->local_player);
    const bool ship = type == Value(SettlerType::TradeShip) || type == Value(SettlerType::Ferry);
    const bool sevenTiles = ship || type == Value(SettlerType::Catapult);
    U made = 0;
    for (const game::layout::MapOffset& offset : world->offsets) {
        if (made == count || (!ship && offset.distance > kUnitSearchDistance)) break;
        const std::int32_t tx = static_cast<std::int32_t>(x) + offset.dx;
        const std::int32_t ty = static_cast<std::int32_t>(y) + offset.dy;
        bool free = true;
        for (const auto& part : kSevenTiles) {
            free = free && FreeFor(world, tx + part[0], ty + part[1], ship);
        }
        if (!free) continue;
        if (sevenTiles) {
            reinterpret_cast<SettlerFn>(kCreateSevenTileUnit)(world, nullptr, type, player, static_cast<U>(tx),
                                                              static_cast<U>(ty));
        } else {
            reinterpret_cast<SettlerFn>(kCreateSettler)(world, nullptr, static_cast<U>(tx), static_cast<U>(ty), type,
                                                        player);
        }
        ++made;
    }
    return made;
}

}  // namespace s3re::tooling
