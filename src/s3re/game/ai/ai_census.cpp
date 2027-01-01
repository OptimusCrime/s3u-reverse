// The computer players' census of the world (Rainer\Cevaland.cpp; re/computer_players.md "Census"): finished buildings
// and the strength of the teams. AiAgentData in ai_layout.h.

#include "game/ai/ai_census.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_layout.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kPlayers;

namespace {

// Soldier census weights: every third kind (probably the highest level of each weapon) counts twice; soldiers weigh 8,
// towers 16.
constexpr std::uint32_t kSoldierWeight = 8;
constexpr std::uint32_t kTowerWeight = 16;

}  // namespace

S3RE_METHOD(0x0055be00, ai::AiAgentData::CountBuildings);

// 0x55be00: Counts every player's finished buildings per type, for the computer players' planning.
void ai::AiAgentData::CountBuildings() {
    std::memset(buildings, 0, sizeof(buildings));
    buildings_counted = 0;
    // One row per owner; types are not range-checked and may run into the next row.
    std::uint32_t* counts = &buildings[0][0];
    const CGameData* world = g_aiMapWorld;
    for (std::uint32_t id = 1; id < world->building_high_water + 1; ++id) {
        const layout::Building& building = world->buildings[id];
        if (building.owner < kPlayers && building.buildup == 0) {
            ++counts[building.owner * kBuildingTypeCount + Value(building.art)];
            world = g_aiMapWorld;
        }
    }
    unk002 = 1;
    buildings_counted = 1;
}

S3RE_METHOD(0x0055bea0, ai::AiAgentData::ComputeTeamStrength);

// 0x55bea0: Rates the military strength of each player's team (soldiers and towers of all players in it), probably for
// the computer players' attack and defence decisions.
void ai::AiAgentData::ComputeTeamStrength() {
    for (std::size_t i = 0; i < kPlayers; ++i) {
        team_strength[i] = 0;
        const CGameData* world = g_aiMapWorld;
        if (world->players[i].active == 0) {
            continue;
        }
        for (std::size_t j = 0; j < kPlayers; ++j) {
            if (world->players[i].active == 0) {
                continue;
            }
            if (i != j && world->players[j].team != world->players[i].team) {
                continue;
            }
            const std::uint32_t* s = soldiers[j];
            const std::uint32_t soldiers = s[0] + 2 * (s[2] + s[8] + s[5]) + s[1] + s[3] + s[7] + s[4] + s[6];
            team_strength[i] += soldiers * kSoldierWeight;
            const std::uint32_t* b = buildings[j];
            const auto type = [&b](BuildingType t) { return b[static_cast<std::size_t>(t)]; };
            const std::uint32_t towers =
                type(BuildingType::SmallTower) + 2 * type(BuildingType::Castle) + type(BuildingType::LargeTower);
            team_strength[i] += towers * kTowerWeight;
            world = g_aiMapWorld;
        }
    }
    team_strength_valid = 1;
}

S3RE_FUNCTION(0x0055b6e0, AI_StartPositionWalkRegion);

// 0x55b6e0: The walking region (connected land) of a player's start position, taking the first free tile to its right
// if it is blocked; probably to tell which players can reach each other on foot.
std::uint32_t AI_StartPositionWalkRegion(std::uint32_t player) {
    const layout::Player& record = g_aiMapWorld.get()->players[player];
    std::int32_t x = record.start_x;
    const std::int32_t y = record.start_y;
    if (!AI_IsOnMap(x) || !AI_IsOnMap(y)) {
        return 0;
    }
    const CGameData* world = g_aiMapWorld;
    const std::int32_t last = static_cast<std::int32_t>(world->map_size) - 1;
    while (x < last && (world->tiles[x][y].flags & layout::kTileBlocked) != 0) {
        ++x;
    }
    return world->tiles[x][y].walk_region;
}

S3RE_METHOD(0x005546c0, ai::AiLandEvaluation::SumAllCells);

// 0x5546c0: Fills in the neighbourhood sums of every cell of the land evaluation grid.
void ai::AiLandEvaluation::SumAllCells() {
    const auto* evaluation = this;
    for (std::uint32_t y = 0; y < evaluation->height; ++y) {
        for (std::uint32_t x = 0; x < evaluation->width; ++x) {
            GridSumAround(x, y);
        }
    }
}

}  // namespace s3re::game
