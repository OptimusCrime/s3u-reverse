// Small computer-player helpers that give orders for buildings (Rainer\CompMapWorkerAgent.cpp,
// re/computer_players.md). The orders go out through the command senders of ai_commands.cpp.

#include "game/ai/ai_building_orders.h"
#include "game/ai/ai_commands.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_site_queries.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/commands.h"
#include "game/enums/goods.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "game/layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

namespace {

constexpr std::uint32_t kSmallTowerDistance = 16;  // NoSmallTowerNear
constexpr std::uint32_t kApiaryDistance = 32;      // SetForestersWorking (Amazons)
constexpr std::uint32_t kLogsPerWoodcutter = 5;

}  // namespace

std::uint32_t AI_OrderPlaceBuilding(const void* x, const void* y, const void* type, const void* player);
std::uint32_t AI_NoSmallTowerNear(std::uint32_t x, std::uint32_t y, std::uint32_t player);
void AI_ClearToolGoodsSettings(const std::uint16_t* building);
void AI_SetForestersWorking(const std::uint16_t* area, const std::uint16_t* player);

S3RE_FUNCTION(0x0058e200, AI_OrderPlaceBuilding);
S3RE_FUNCTION(0x0058ede0, AI_NoSmallTowerNear);
S3RE_FUNCTION(0x0058e930, AI_ClearToolGoodsSettings);
S3RE_FUNCTION(0x0059c0f0, AI_SetForestersWorking);

// 0x58e200: Sends the command that places a computer player's building site (the last step of a ground request).
std::uint32_t AI_OrderPlaceBuilding(const void* x, const void* y, const void* type, const void* player) {
    AI_SendPlaceBuilding(x, y, type, player);
    return 1;
}

// 0x58ede0: Whether a place is at least 16 away from all of the computer player's small towers (probably so that new
// towers spread out).
std::uint32_t AI_NoSmallTowerNear(std::uint32_t x, std::uint32_t y, std::uint32_t player) {
    const std::uint32_t found = AI_HasBuildingNear(Value(BuildingType::SmallTower), x, y, kSmallTowerDistance, player);
    return found == 0 ? 1 : 0;
}

// 0x58e930: Clears the computer player's goods settings for the tools in a building's area (probably so the toolsmith
// makes them on demand again).
void AI_ClearToolGoodsSettings(const std::uint16_t* building) {
    const CGameData* world = g_aiWorld;
    const std::uint8_t owner = world->buildings[*building].owner;
    const std::uint32_t area = AI_BuildingArea(building);
    constexpr Good kTools[] = {Good::Shovel, Good::Hammer,     Good::Axe,   Good::Pickaxe,
                               Good::Saw,    Good::FishingRod, Good::Scythe};
    for (const Good tool : kTools) {
        const std::uint8_t goods = Value(tool);
        AI_SendClearGoodsSetting(&goods, &owner, &area);
    }
}

// 0x59c0f0: Lets a computer player's foresters in an area work only while the area has few logs for its woodcutters
// (fewer than 5 per woodcutter); an Amazon forester within 32 of an apiary is left alone. Every 71 steps.
void AI_SetForestersWorking(const std::uint16_t* area, const std::uint16_t* player) {
    const CGameData* world = g_aiWorld;
    const auto race = static_cast<std::uint16_t>(world->players[*player].race);
    const std::uint8_t logs = Value(Good::Log);
    const std::uint32_t amount = AI_AreaGoodsAmount(&logs, area);
    const AiArea* found = g_aiLandEvaluation->FindArea(*player, *area);
    if (found == nullptr) {
        return;
    }
    const std::uint8_t working =
        amount / kLogsPerWoodcutter < found->building_counts[Value(BuildingType::Woodcutter)] ? 1 : 0;
    std::uint32_t end = 0;
    for (std::uint32_t id = 1; end == 0;) {
        const layout::Building* building = ai::BuildingOf(id, &end);
        const std::uint32_t buildingId = id++;
        if (building == nullptr || building->buildup != 0 || building->art != BuildingType::Forester) {
            continue;
        }
        if (static_cast<std::uint16_t>(AI_BuildingArea(ai::LowWord(buildingId))) != *area) {
            continue;
        }
        const auto owner = static_cast<std::uint8_t>(*player);
        if (race == Value(Race::Amazon) &&
            AI_HasBuildingNear(Value(BuildingType::Apiary), building->x, building->y, kApiaryDistance, owner) != 0) {
            continue;
        }
        AI_SendSetBuildingWorking(&owner, &buildingId, &working);
    }
}

}  // namespace s3re::game
