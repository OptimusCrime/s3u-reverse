// CCentrumCheckAgent::Run (0x00560e00; kind 10, vtable slot 8; computer
// players, session 56): the agent that looks after the work areas of the
// computer player's woodcutters, stonecutters and waterworks and tears down
// used-up ones and failing mines. EAX is not used (RunAgents 0x551590).
//
// Five word counters at +0xa..+0x12 count up every run; every 42nd run
// (+8, reset to 0) all buildings (AI::GetBuilding 0x58e170 until its error
// flag) of g_aiPlayerNumber that are finished (+0x21 buildup 0) and have a
// worker (+8) are checked by type (jump table 0x5611b0 / 0x5611c8):
// - woodcutter: with more than 10 logs (goods 3) in its area
//   (AI::AreaGoodsAmount), trees near own fields (AI::FindTreesNearOwnFields
//   from its position) that no other woodcutter works
//   (AI::HasSameTypeWorkAreaNear, its AL tested) become its work area.
//   Otherwise, while its work cell has trees (AI::WorkCellHasTrees) nothing
//   happens; else a new work area (AI::FindWoodcutterWorkArea), or, when
//   there is none and the place is farm land (AI::IsFarmLand) without a
//   forester within 30 (AI::HasBuildingNear), it is torn down. Each change
//   first re-evaluates the land grid around the position
//   (CEvaLand::ReevaluateAroundTile 0x5548b0) and is sent as SetWorkArea
//   0x58e220 / DestroyBuilding 0x58e5c0.
// - stonecutter: the same with stones (goods 2), FindStonesNearOwnFields,
//   WorkCellHasStones, FindStonecutterWorkArea; without a new work area it
//   is torn down at once.
// - forester: counter +0x12 one more; above 60 back to 0 (nothing else).
// - waterworks: counter +0xc one more; above 60: 0, and a found work area
//   (AI::FindWaterworksWorkArea == 1) is sent.
// - coal, gold, iron, sulfur and gem mines: torn down when
//   AI::MineSuccessPercent is 1..6.
// Pointer arguments the original passes point at its stack copies of words;
// the callees read words.

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here.
void __fastcall AI_SendSetWorkArea(const void* building, const void* player, const void* xPtr, const void* yPtr);  // ai/ai_commands.cpp
void __fastcall AI_SendDestroyBuilding(const void* building, const void* player);  // ai/ai_commands.cpp
std::uint32_t __fastcall AI_BuildingRecordArea(const layout::Building* building);  // ai/ai_map_queries.cpp
std::uint32_t __fastcall AI_AreaGoodsAmount(const std::uint8_t* goods, const std::uint16_t* area);  // ai/ai_helpers.cpp
std::uint32_t __fastcall AI_HasSameTypeWorkAreaNear(std::uint32_t skip, const std::uint8_t* type, const std::uint8_t* player, const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_work_areas.cpp
std::uint32_t __fastcall AI_IsFarmLand(const std::uint8_t* player, const std::uint16_t* x, const std::uint16_t* y);  // ai/ai_land_queries.cpp
std::uint32_t __fastcall AI_HasBuildingNear(std::uint32_t type, std::uint32_t x, std::uint32_t y, std::uint32_t distance, std::uint32_t player);  // ai/ai_site_queries.cpp
std::uint32_t __fastcall AI_MineSuccessPercent(const std::uint16_t* id);  // ai/ai_building_queries.cpp
std::uint32_t __fastcall AI_FindTreesNearOwnFields(std::uint16_t* x, std::uint16_t* y);  // ai/ai_cell_resources.cpp
std::uint32_t __fastcall AI_FindStonesNearOwnFields(std::uint16_t* x, std::uint16_t* y);  // ai/ai_cell_resources.cpp
std::uint32_t __fastcall AI_WorkCellHasTrees(const layout::Building* building);  // ai/ai_cell_resources.cpp
std::uint32_t __fastcall AI_WorkCellHasStones(const layout::Building* building);  // ai/ai_cell_resources.cpp
std::uint32_t __fastcall AI_FindWoodcutterWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);  // ai/ai_work_area_finders.cpp
std::uint32_t __fastcall AI_FindStonecutterWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);  // ai/ai_work_area_finders.cpp
std::uint32_t __fastcall AI_FindWaterworksWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);  // ai/ai_work_areas.cpp

namespace {

constexpr std::uint16_t kRunsPerCheck = 42;
constexpr std::uint16_t kSlowCheckSteps = 60;  // the forester's and waterworks' counters
constexpr std::uint32_t kPlentyInStock = 10;
constexpr std::uint8_t kLogs = 3;    // goods (AI::AreaGoodsAmount)
constexpr std::uint8_t kStones = 2;
constexpr std::uint32_t kForesterDistance = 30;
constexpr std::int32_t kWorstMinePercent = 6;  // a mine at 1..6 % is torn down

// A building's position as the original keeps it (words, passed by address).
struct Position {
    std::uint16_t x, y;
};

const std::uint8_t* PlayerNumber() { return &g_aiPlayerNumber.get(); }

void Reevaluate(const Position& at) {
    g_aiLandEvaluation->ReevaluateAroundTile(at.x, at.y);
}

void SendWorkArea(std::uint32_t id, Position& at) {
    Reevaluate(at);
    AI_SendSetWorkArea(&id, PlayerNumber(), &at.x, &at.y);
}

void Destroy(std::uint32_t id) {
    AI_SendDestroyBuilding(&id, PlayerNumber());
}

// Resources next to the player's own fields: moves `at` there (0: none).
std::uint32_t FindNearOwnFields(bool woodcutter, Position& at) {
    return woodcutter ? AI_FindTreesNearOwnFields(&at.x, &at.y)
                      : AI_FindStonesNearOwnFields(&at.x, &at.y);
}

// The cutter's work area still has trees or stones.
bool WorkCellHasResource(bool woodcutter, const layout::Building* building) {
    return (woodcutter ? AI_WorkCellHasTrees(building)
                       : AI_WorkCellHasStones(building)) != 0;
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
            const std::uint32_t taken =
                AI_HasSameTypeWorkAreaNear(id, &type, PlayerNumber(), &at.x, &at.y);
            if ((taken & 0xff) == 0) {  // (the original tests AL)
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
        if (AI_HasBuildingNear(Value(BuildingType::Forester), at.x, at.y, kForesterDistance,
                                                       g_aiPlayerNumber) != 0) {
            return;
        }
    }
    Reevaluate(at);
    Destroy(id);
}

}  // namespace

void __fastcall CCentrumCheckAgent_Run(ai::CentrumCheckAgent* self, void* edx);
using CentrumRunFn = decltype(&CCentrumCheckAgent_Run);
S3RE_HOOK(0x00560e00, CCentrumCheckAgent_Run, CentrumRunFn, Original_CCentrumCheckAgent_Run, CCentrumCheckAgent_Run);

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
    // One position for the whole loop, like the original's stack slots: the
    // waterworks' finder writes it when it finds a work area (returns 1).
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
            const auto percent = static_cast<std::int32_t>(
                AI_MineSuccessPercent(ai::LowWord(building16)));
            if (percent > 0 && percent <= kWorstMinePercent) {
                Destroy(id);
            }
            break;
        }
        default: break;
        }
    } while (error == 0);
}

// Purpose: Every 42nd run the computer player looks after its resource
// buildings: woodcutters and stonecutters get new work areas or are torn
// down when their surroundings are used up, waterworks get new work areas
// now and then, and mines that hardly find anything are torn down.
void __fastcall CCentrumCheckAgent_Run(ai::CentrumCheckAgent* self, void* /*edx*/) {
    self->CentrumCheckAgent::Run();
}

}  // namespace s3re::game
