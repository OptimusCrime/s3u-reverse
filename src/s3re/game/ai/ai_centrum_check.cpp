// The agent that looks after the work areas of the computer player's woodcutters, stonecutters and waterworks and tears
// down used-up ones and failing mines.
//
// - woodcutter: with more than 10 logs in its area, trees near own fields that no other woodcutter works become its work
//   area. Otherwise, while its work cell has trees nothing happens; else a new work area, or, when there is none and the
//   place is farm land without a forester within 30, it is torn down.
// - stonecutter: the same with stones; without a new work area it is torn down at once.
// - waterworks: a new work area every 61 checks.
// - mines: torn down when 1 to 6 percent of their digs find something.
// Each change first re-evaluates the land grid around the position.

#include "game/ai/ai_building_queries.h"
#include "game/ai/ai_cell_resources.h"
#include "game/ai/ai_commands.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_land_queries.h"
#include "game/ai/ai_map_queries.h"
#include "game/ai/ai_site_queries.h"
#include "game/ai/ai_work_area_finders.h"
#include "game/ai/ai_work_areas.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

namespace {

constexpr std::uint16_t kRunsPerCheck = 42;
constexpr std::uint16_t kSlowCheckSteps = 60;  // the forester's and waterworks' counters
constexpr std::uint32_t kPlentyInStock = 10;
constexpr std::uint8_t kLogs = 3;  // goods (AI::AreaGoodsAmount)
constexpr std::uint8_t kStones = 2;
constexpr std::uint32_t kForesterDistance = 30;
constexpr std::int32_t kWorstMinePercent = 6;  // a mine at 1..6 % is torn down

// A building's position.
struct Position {
    std::uint16_t x, y;
};

const std::uint8_t* PlayerNumber() { return &g_aiPlayerNumber.get(); }

void Reevaluate(const Position& at) { g_aiLandEvaluation->ReevaluateAroundTile(at.x, at.y); }

void SendWorkArea(std::uint32_t id, Position& at) {
    Reevaluate(at);
    AI_SendSetWorkArea(&id, PlayerNumber(), &at.x, &at.y);
}

void Destroy(std::uint32_t id) { AI_SendDestroyBuilding(&id, PlayerNumber()); }

// Resources next to the player's own fields: moves `at` there (0: none).
std::uint32_t FindNearOwnFields(bool woodcutter, Position& at) {
    return woodcutter ? AI_FindTreesNearOwnFields(&at.x, &at.y) : AI_FindStonesNearOwnFields(&at.x, &at.y);
}

// The cutter's work area still has trees or stones.
bool WorkCellHasResource(bool woodcutter, const layout::Building* building) {
    return (woodcutter ? AI_WorkCellHasTrees(building) : AI_WorkCellHasStones(building)) != 0;
}

std::uint32_t FindCutterWorkArea(bool woodcutter, const layout::Building* building, Position& at) {
    return woodcutter ? AI_FindWoodcutterWorkArea(building, &at.x, &at.y)
                      : AI_FindStonecutterWorkArea(building, &at.x, &at.y);
}

// 0x560e90..0x560fe6 (woodcutter) and 0x560feb..0x561102 (stonecutter).
void CheckCutter(const layout::Building* building, std::uint32_t id, bool woodcutter, Position& at) {
    at = Position{building->x, building->y};
    const std::uint32_t area = AI_BuildingRecordArea(building);
    const std::uint8_t goods = woodcutter ? kLogs : kStones;
    if (AI_AreaGoodsAmount(&goods, ai::LowWord(area)) > kPlentyInStock) {
        if (FindNearOwnFields(woodcutter, at) != 0) {
            const std::uint8_t type = woodcutter ? Value(BuildingType::Woodcutter) : Value(BuildingType::Stonecutter);
            const std::uint32_t taken = AI_HasSameTypeWorkAreaNear(id, &type, PlayerNumber(), &at.x, &at.y);
            if ((taken & 0xff) == 0) {
                SendWorkArea(id, at);
                return;
            }
        }
    }
    if (WorkCellHasResource(woodcutter, building)) {
        return;
    }
    if (FindCutterWorkArea(woodcutter, building, at) != 0) {
        SendWorkArea(id, at);
        return;
    }
    if (woodcutter) {
        if (AI_IsFarmLand(PlayerNumber(), &at.x, &at.y) == 0) {
            return;
        }
        if (AI_HasBuildingNear(Value(BuildingType::Forester), at.x, at.y, kForesterDistance, g_aiPlayerNumber) != 0) {
            return;
        }
    }
    Reevaluate(at);
    Destroy(id);
}

}  // namespace

S3RE_METHOD(0x00560e00, CentrumCheckAgent::Run);

// 0x560e00: Every 42nd run the computer player looks after its resource buildings (see above).
void CentrumCheckAgent::Run() {
    ++unk0a;
    ++waterworks_steps;
    ++unk0e;
    ++unk10;
    ++forester_steps;
    ++run_count;
    if (run_count < kRunsPerCheck) {
        return;
    }
    run_count = 0;
    std::uint32_t error = 0;
    std::uint32_t id = 0;
    // One position for the whole loop: the waterworks' finder writes it when it finds a work area.
    Position at{};
    do {
        ++id;
        const layout::Building* building = ai::BuildingOf(id, &error);
        if (building == nullptr || building->owner != g_aiPlayerNumber || building->buildup != 0 ||
            building->worker == 0) {
            continue;
        }
        using B = BuildingType;
        switch (building->art) {
        case B::Woodcutter: CheckCutter(building, id, true, at); break;
        case B::Stonecutter: CheckCutter(building, id, false, at); break;
        case B::Forester:
            if (++forester_steps > kSlowCheckSteps) {
                forester_steps = 0;
            }
            break;
        case B::Waterworks: {
            if (++waterworks_steps <= kSlowCheckSteps) {
                break;
            }
            waterworks_steps = 0;
            if (AI_FindWaterworksWorkArea(building, &at.x, &at.y) == 1) {
                SendWorkArea(id, at);
            }
            break;
        }
        case B::CoalMine:
        case B::GoldMine:
        case B::IronMine:
        case B::SulfurMine:
        case B::GemMine: {
            const std::uint32_t building16 = id;
            const auto percent = static_cast<std::int32_t>(AI_MineSuccessPercent(ai::LowWord(building16)));
            if (percent > 0 && percent <= kWorstMinePercent) {
                Destroy(id);
            }
            break;
        }
        default: break;
        }
    } while (error == 0);
}

}  // namespace s3re::game
