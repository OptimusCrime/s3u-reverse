// The computer players' "force production" and "emergency powers" in an economy area, and the tools for their workers
// (Rainer\compGlobs.cpp, CompMapWorkerAgent.cpp and CompHouseReq.cpp; re/computer_players.md "Forced production"). The
// names come from the game's own debug texts. The area's record (AiArea) holds the flags; the changes reach the game as
// commands (ai_commands.cpp).

#include "game/ai/ai_area_records.h"
#include "game/ai/ai_commands.h"
#include "game/ai/ai_force_production.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_map_queries.h"
#include "game/ai/ai_prioritize_site.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/texts.h"
#include "registration.h"
#include "system/program.h"
#include "msvc6/format.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;
using B = BuildingType;

void COMP_ForceProduction(const std::uint16_t* player, const std::uint16_t* area, const std::uint8_t* on);  // below

namespace {

constexpr std::size_t kTextBytes = 256;
constexpr std::uint32_t kEnoughCoal = 5;
constexpr std::uint32_t kEnoughIron = 3;
constexpr std::uint16_t kNoteFlagWorkedOn = 8;  // BLACK_BOARD_NOTE::SetFlags(8) before the report
constexpr std::uint32_t kToolFound = 100;
constexpr std::uint16_t kWorkOnNoteResult = 100;

std::uint32_t GoodsInArea(std::uint8_t goods, const std::uint16_t* area) { return AI_AreaGoodsAmount(&goods, area); }

bool HasToolsmith(std::uint8_t player, std::uint16_t area) {
    return static_cast<std::uint16_t>(AI_CountBuildings(player, Value(B::Toolsmith), area)) != 0;
}

std::uint16_t AreaAlongRow(std::uint16_t x, std::uint16_t y) {
    return static_cast<std::uint16_t>(ai::AreaAlongRow(x, y));
}

std::uint16_t IdleWorkersInArea(std::uint8_t type, const std::uint16_t* area) {
    return static_cast<std::uint16_t>(AI_CountAreaSettlersOfType(&type, area));
}

void SetAreaCondition(std::uint8_t player, const std::uint16_t* area, std::uint8_t kind, std::uint8_t value) {
    AI_SendSetAreaCondition(&player, area, &kind, &value);
}

void RaiseGoodsPriority(const std::uint8_t* goods, const std::uint8_t* player, const std::uint16_t* area) {
    AI_SendRaiseGoodsPriority(goods, player, area);
}

bool IsForceProduction(std::uint16_t player, std::uint16_t area) { return AI_IsForceProduction(player, area) != 0; }

void ForceProduction(const std::uint16_t* player, const std::uint16_t* area, bool on) {
    const std::uint8_t flag = on ? 1 : 0;
    COMP_ForceProduction(player, area, &flag);
}

void LogDebugString(const char* text) { TellDebugger(text); }

// (kind, value) of one SetAreaCondition command.
struct AreaCondition {
    std::uint8_t kind;
    std::uint8_t value;
};

}  // namespace

void COMP_EmergencyPowersActWood(const std::uint16_t* player, const std::uint16_t* area, const std::uint8_t* on);
void COMP_EmergencyPowersActStone(const std::uint16_t* player, const std::uint16_t* area, const std::uint8_t* on);
std::uint32_t AI_EnsureGoodsSupply(const std::uint8_t* goods, const std::uint8_t* player, const std::uint16_t* area);
void AI_OrderMissingTools(const std::uint16_t* player, const std::uint16_t* area);
std::uint32_t LOCAL_WARE_REQUEST_AGENT_CheckWorkerOrTool(void* self, RequestNote* note);

S3RE_FUNCTION(0x00572fc0, COMP_ForceProduction);
S3RE_FUNCTION(0x00573670, COMP_EmergencyPowersActWood);
S3RE_FUNCTION(0x00573560, COMP_EmergencyPowersActStone);
S3RE_FUNCTION(0x00573760, AI_EnsureGoodsSupply);
S3RE_FUNCTION(0x0059bf70, AI_OrderMissingTools);
S3RE_FUNCTION(0x0057abc0, LOCAL_WARE_REQUEST_AGENT_CheckWorkerOrTool);

namespace {

// 0x573074..0x573245: the commands when production is forced on.
void ForceOn(const std::uint16_t* player, const std::uint16_t* area) {
    const std::uint32_t coal = GoodsInArea(Value(Good::Coal), area);
    const std::uint32_t iron = GoodsInArea(Value(Good::Iron), area);
    const CGameData* world = g_aiWorld;
    const auto race = static_cast<std::uint16_t>((&world->players[0])[*player].race);  // (read again)
    const auto playerByte = static_cast<std::uint8_t>(*player);
    const auto set = [&](AreaCondition condition) {
        SetAreaCondition(playerByte, area, condition.kind, condition.value);
    };
    if (coal < kEnoughCoal) {
        set({3, 16});
        if (iron > kEnoughIron) {
            set({1, 4});
        }
        if (race == Value(Race::Asian)) {
            set({5, 4});
            set({6, 4});
        }
        set({2, 4});
        set({4, 8});
    }
    if (iron >= kEnoughIron) {
        return;
    }
    set({7, 16});
    set({9, 4});
    set({8, 8});
    switch (race) {  //
    case Value(Race::Roman): set({10, 4}); break;
    case Value(Race::Egyptian): set({11, 4}); break;
    case Value(Race::Asian): set({12, 4}); break;
    case Value(Race::Amazon): set({47, 4}); break;
    default: break;
    }
}

// 0x57330b..0x573530: the commands when it is switched off.
void ForceOff(std::uint8_t player, const std::uint16_t* area, std::uint16_t race) {
    const auto set = [&](AreaCondition condition) { SetAreaCondition(player, area, condition.kind, condition.value); };
    for (AreaCondition condition :
         {AreaCondition{4, 16}, AreaCondition{8, 16}, AreaCondition{1, 16}, AreaCondition{2, 12}, AreaCondition{3, 4},
          AreaCondition{7, 4}, AreaCondition{9, 4}}) {
        set(condition);
    }
    switch (race) {  //
    case Value(Race::Roman): set({10, 8}); break;
    case Value(Race::Egyptian): set({11, 8}); break;
    case Value(Race::Asian):
        set({12, 4});
        set({5, 12});
        set({6, 4});
        break;
    case Value(Race::Amazon): set({47, 4}); break;
    default: break;
    }
}

}  // namespace

// 0x572fc0: Switches "force production" of a computer player's economy area on or off: records it in the area's node
// and sets the area's production conditions (which ones depend on the coal and iron in stock and on the race).
void COMP_ForceProduction(const std::uint16_t* player, const std::uint16_t* area, const std::uint8_t* on) {
    char text[kTextBytes];
    // (the original logs "AUS" (off) when switching on and "AN" when off)
    const GameText& format = *on != 0 ? texts::kForceProductionOff : texts::kForceProductionOn;
    msvc6::Sprintf(text, format.c_str(), static_cast<std::uint32_t>(*player), static_cast<std::uint32_t>(*area));
    LogDebugString(text);
    AiArea* record = g_aiLandEvaluation->FindArea(*player, *area);
    if (record == nullptr) {
        LogDebugString(texts::kForceProductionNotOwner.c_str());
        return;
    }
    record->force_production = *on;
    const CGameData* world = g_aiWorld;
    const auto race = static_cast<std::uint16_t>((&world->players[0])[*player].race);  // (not range-checked)
    if (*on != 0) {
        ForceOn(player, area);
    } else {
        ForceOff(static_cast<std::uint8_t>(*player), area, race);
    }
}

namespace {

// The sites that keep their boards in a wood emergency: the wood industry
// itself and the small tower.
bool KeepsWorking(BuildingType art) {
    return art == B::Stonecutter || art == B::Woodcutter || art == B::Sawmill || art == B::Forester ||
           art == B::SmallTower;
}

}  // namespace

// 0x573670: In a wood emergency of a computer player's economy area, stops (or, when it is over, restarts) the
// construction sites still waiting for boards, except those of the wood industry and small towers.
void COMP_EmergencyPowersActWood(const std::uint16_t* player, const std::uint16_t* area, const std::uint8_t* on) {
    AiArea* record = g_aiLandEvaluation->FindArea(*player, *area);
    if (record == nullptr) {
        LogDebugString(texts::kEmergencyWoodNotOwner.c_str());
        return;
    }
    record->short_of_wood = *on;
    std::uint32_t error = 0;
    std::uint32_t id = 0;
    do {
        ++id;
        const layout::Building* building = ai::BuildingOf(id, &error);
        if (building == nullptr || *player != building->owner || building->buildup == 0) {
            continue;
        }
        const std::uint32_t number = id;
        using BuildingAreaFn = std::uint32_t (*)(const std::uint32_t* building);
        if (*area != static_cast<std::uint16_t>(AI_BuildingArea(ai::LowWord(number)))) {
            continue;
        }
        if (KeepsWorking(building->art) || building->site.boards_missing == 0) {
            continue;
        }
        const std::uint8_t working = *on == 0 ? 1 : 0;
        const auto playerByte = static_cast<std::uint8_t>(*player);
        AI_SendSetBuildingWorking(&playerByte, &number, &working);
    } while (error == 0);
}

namespace {

// The sites the stone emergency leaves alone (besides the stonecutters,
// which get priority): the wood industry and the small tower.
bool KeepsStones(BuildingType art) {
    return art == B::Woodcutter || art == B::Sawmill || art == B::Forester || art == B::SmallTower;
}

}  // namespace

// 0x573560: In a stone emergency of a computer player's economy area, stops (or, when it is over, restarts) the
// construction sites still waiting for stones, except those of the wood industry and small towers; the stonecutter
// sites get priority, whether it starts or ends.
void COMP_EmergencyPowersActStone(const std::uint16_t* player, const std::uint16_t* area, const std::uint8_t* on) {
    AiArea* record = g_aiLandEvaluation->FindArea(*player, *area);
    if (record == nullptr) {
        LogDebugString(texts::kEmergencyStoneNotOwner.c_str());
        return;
    }
    record->short_of_stone = *on;
    std::uint32_t error = 0;
    std::uint32_t id = 0;
    do {
        ++id;
        const layout::Building* building = ai::BuildingOf(id, &error);
        if (building == nullptr || *player != building->owner || building->buildup == 0) {
            continue;
        }
        const std::uint32_t number = id;
        using BuildingAreaFn = std::uint32_t (*)(const std::uint32_t* building);
        if (*area != static_cast<std::uint16_t>(AI_BuildingArea(ai::LowWord(number)))) {
            continue;
        }
        const auto playerByte = static_cast<std::uint8_t>(*player);
        if (building->art == B::Stonecutter) {
            AI_SendPrioritizeSite(&number, &playerByte);
            continue;
        }
        if (KeepsStones(building->art) || building->site.stones_missing == 0) {
            continue;
        }
        const std::uint8_t working = *on == 0 ? 1 : 0;
        AI_SendSetBuildingWorking(&playerByte, &number, &working);
    } while (error == 0);
}

// 0x573760: Makes sure an economy area of a computer player gets a goods type (a tool): fine if it is in stock;
// impossible without a toolsmith; otherwise forces production and raises the goods' priority.
std::uint32_t AI_EnsureGoodsSupply(const std::uint8_t* goods, const std::uint8_t* player, const std::uint16_t* area) {
    if (static_cast<std::uint16_t>(GoodsInArea(*goods, area)) != 0) {
        return 1;
    }
    if (!HasToolsmith(*player, *area)) {
        return 0;
    }
    const CGameData* world = g_aiWorld;
    if (world->areas[*area].settings1[*goods] != 0) {  // (neither index range-checked)
        return 1;
    }
    const std::uint16_t playerWord = *player;
    ForceProduction(&playerWord, area, true);
    RaiseGoodsPriority(goods, player, area);
    return 1;
}

// 0x59bf70: Gets tools made for a computer player's buildings that stand without a worker for lack of a tool (raising
// the tool's priority and forcing production), and stops the forced production when no tool is missing any more.
void AI_OrderMissingTools(const std::uint16_t* player, const std::uint16_t* area) {
    const CGameData* world = g_aiWorld;
    std::uint32_t error = 0;
    bool needed = false;
    std::uint32_t id = 0;
    do {
        ++id;
        const layout::Building* building = ai::BuildingOf(id, &error);
        if (building == nullptr || *player != building->owner) {
            continue;
        }
        if (*area != AreaAlongRow(building->x, building->y) || building->buildup != 0 || building->worker != 0) {
            continue;
        }
        // (art up to 255: past the table)
        const AiToolAndWorker& entry = g_aiBuildingToolAndWorker[Value(building->art)];
        const std::uint16_t tool = entry.tool;
        if (tool == 0 || IdleWorkersInArea(entry.worker, area) != 0 ||
            static_cast<std::uint16_t>(GoodsInArea(static_cast<std::uint8_t>(tool), area)) != 0 ||
            !HasToolsmith(static_cast<std::uint8_t>(*player), *area)) {
            continue;
        }
        if (world->areas[*area].settings1[tool] == 0) {
            const auto goods = static_cast<std::uint8_t>(tool);
            const auto playerByte = static_cast<std::uint8_t>(*player);
            RaiseGoodsPriority(&goods, &playerByte, area);
            if (!IsForceProduction(*player, *area)) {
                ForceProduction(player, area, true);
            }
        }
        needed = true;
    } while (error == 0);
    if (!needed && IsForceProduction(*player, *area)) {
        ForceProduction(player, area, false);
    }
}

// 0x57abc0: Checks whether the worker of a building a computer player wants can start: no tool needed, a worker already
// waiting in the area, or the tool can be had (EnsureGoodsSupply); logs "no suitable tool" otherwise.
std::uint32_t LOCAL_WARE_REQUEST_AGENT_CheckWorkerOrTool(void* /*self*/, RequestNote* note) {
    const AiToolAndWorker& entry = g_aiBuildingToolAndWorker[note->building_type];  // (not range-checked)
    const std::uint16_t tool = entry.tool;
    if (tool == 0) {
        return 1;
    }
    const std::uint32_t area = ai::AreaAlongRow(note->x, note->y);  // passed by address
    if (IdleWorkersInArea(entry.worker, ai::LowWord(area)) != 0) {
        return 1;
    }
    const auto goods = static_cast<std::uint8_t>(tool);
    if (AI_EnsureGoodsSupply(&goods, &g_aiPlayerNumber.get(), ai::LowWord(area)) != 0) {
        return 1;
    }
    LogDebugString(texts::kAiNoSuitableTool.c_str());
    return 0;
}

std::uint32_t LocalWareRequestAgent::WorkOnNote(BlackBoardNote* wareRequest) {
    auto* const note = static_cast<RequestNote*>(wareRequest);
    g_aiPlayer->DeactivateNoteOf(note);
    note->SetFlags(kNoteFlagWorkedOn);
    const std::uint32_t found = LOCAL_WARE_REQUEST_AGENT_CheckWorkerOrTool(this, note);
    note->ReportToRequester(found != 0 ? kToolFound : 0, 0);
    return kWorkOnNoteResult;
}

}  // namespace s3re::game
