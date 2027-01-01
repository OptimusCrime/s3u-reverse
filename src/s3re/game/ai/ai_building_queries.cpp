// Computer-player queries over the building records (Rainer\CompMapWorkerAgent.cpp and compGlobs.cpp;
// re/computer_players.md).

#include "game/ai/ai_building_queries.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

using namespace ai;
using layout::Building;
using layout::kMapRowTiles;
using layout::Tile;

namespace {

constexpr std::uint32_t kNotFound = 0xffffffffu;
constexpr std::uint16_t kAreaZero = 0;
constexpr std::uint32_t kHistoryBits = 16;  // per word of the dig history
constexpr std::uint32_t kPercent = 100;

const Building* GetBuilding(std::uint32_t id, std::uint32_t* error) {
    using Fn = const Building* (*)(std::uint32_t id, std::uint32_t* error);
    return ai::BuildingOf(id, error);
}

std::uint16_t BuildingArea(const std::uint32_t* id) {
    using Fn = std::uint32_t (*)(const std::uint32_t* id);
    return static_cast<std::uint16_t>(AI_BuildingArea(ai::LowWord(*id)));
}

// The area word of a building's door tile (no bounds check).
std::uint16_t DoorArea(const CGameData* world, const Building& building) {
    const Tile* tiles = &world->tiles[0][0];
    return tiles[building.door_x * kMapRowTiles + building.door_y].area;
}

bool IsMilitary(BuildingType type) {
    return type == BuildingType::SmallTower || type == BuildingType::LargeTower || type == BuildingType::Castle;
}

// 0x58b410 / AI::FirstMilitaryBuildingInArea: the first finished building of the player in the area (optionally only
// military ones).
std::uint32_t FirstBuildingInArea(std::uint32_t player, std::uint32_t area, bool militaryOnly) {
    const CGameData* world = g_aiMapWorld;
    const std::uint32_t end = world->building_high_water + 1;  // unsigned, may wrap to 0
    for (std::uint32_t id = 1; id < end; ++id) {
        const Building& building = world->buildings[id];  // (not range-checked)
        if (building.owner != player || building.buildup != 0 || DoorArea(world, building) != area) {
            continue;
        }
        if (!militaryOnly || IsMilitary(building.art)) {
            return id;
        }
    }
    return kNotFound;
}

std::uint32_t CountBits(std::uint16_t bits) {
    std::uint32_t count = 0;
    for (std::uint32_t bit = 0; bit < kHistoryBits; ++bit) {
        if ((bits & (1u << bit)) != 0) {
            ++count;
        }
    }
    return count;
}

}  // namespace

std::uint32_t AI_CountSitesOfType(const std::uint8_t* player, const std::uint8_t* type, const std::uint16_t* area);
std::uint32_t AI_FirstBuildingInArea(std::uint32_t player, std::uint32_t area);
std::uint32_t AI_FirstMilitaryBuildingInArea(std::uint32_t player, std::uint32_t area);
std::uint32_t AI_MineSuccessPercent(const std::uint16_t* building);

S3RE_FUNCTION(0x0059db30, AI_CountSitesOfType);
S3RE_FUNCTION(0x0058b410, AI_FirstBuildingInArea);
S3RE_FUNCTION(0x0058b380, AI_FirstMilitaryBuildingInArea);
S3RE_FUNCTION(0x00573810, AI_MineSuccessPercent);

// 0x59db30: How many construction sites of a building type a player has (in economy area 0 when asked for area 0, else
// anywhere: an original quirk), for the economy agent's residence condition.
std::uint32_t AI_CountSitesOfType(const std::uint8_t* player, const std::uint8_t* type, const std::uint16_t* area) {
    std::uint32_t error = 0;
    std::uint32_t count = 0;
    std::uint32_t id = 0;
    do {
        ++id;
        const Building* building = GetBuilding(id, &error);
        if (building == nullptr || building->owner != *player || building->buildup == 0 ||
            Value(building->art) != *type) {
            continue;
        }
        const std::uint16_t wanted = *area;
        const std::uint32_t number = id;
        // Original quirk: a non-zero area counts every site (the test looks
        // inverted; "area 0 = anywhere" was probably meant).
        if (wanted == BuildingArea(&number) || wanted != kAreaZero) {
            ++count;
        }
    } while (error == 0);
    return (error & 0xffff0000u) | (count & 0xffff);
}

// 0x58b410: A finished building of a computer player in an economy area (the first by id, -1 if none), where its
// soldiers are assigned to.
std::uint32_t AI_FirstBuildingInArea(std::uint32_t player, std::uint32_t area) {
    return FirstBuildingInArea(player, area, false);
}

// 0x58b380: The same for a tower or castle, where its soldiers gather.
std::uint32_t AI_FirstMilitaryBuildingInArea(std::uint32_t player, std::uint32_t area) {
    return FirstBuildingInArea(player, area, true);
}

// 0x573810: How successful a mine's recent digs were (finds per 100 digs), for the computer players' decision to give a
// mine up; -1 while there is nothing to judge.
std::uint32_t AI_MineSuccessPercent(const std::uint16_t* id) {
    const Building& mine = g_aiWorld.get()->buildings[*id];
    if (mine.worker == 0) {
        return kNotFound;
    }
    const std::uint8_t digs = mine.production.digs;
    if (digs == 0) {
        return kNotFound;
    }
    const std::uint32_t finds = CountBits(mine.work_x) + CountBits(mine.work_y);
    return finds * kPercent / digs;
}

}  // namespace s3re::game
