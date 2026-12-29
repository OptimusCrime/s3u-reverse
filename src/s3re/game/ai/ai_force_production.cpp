// The computer players' "force production" and "emergency powers" in an
// economy area, and the tools for their workers (computer players, session
// 55; Rainer\compGlobs.cpp, CompMapWorkerAgent.cpp and CompHouseReq.cpp;
// re/computer_players.md "Forced production"). Their original names come
// from the DebugLog / OutputDebugStringA texts ("COMP_ForceProduction -
// EcoSector gehoert nicht dem Spieler !?!": the economy sector doesn't
// belong to the player).
//
// The per-area node (AiAreaNode, found in g_aiLandEvaluation's list of
// the player by its area word, inlined like AI::FindNode 0x573be0) holds
// the flags; the changes reach the game as commands (ai_commands.cpp).
//
//   0x00572fc0 COMP_ForceProduction(const u16* player, const u16* area,
//              stack const u8* on) fastcall, ret 4: sprintf + OutputDebugStringA
//              "FORCEPRODUCTION AUS (sic: for on) / AN (for off) player: %u,
//              ecosector %u"; the area's node, or OutputDebugStringA "...
//              EcoSector gehoert nicht dem Spieler" and return;
//              node->value.force_production = *on. Then SetAreaCondition
//              commands (AI::SendSetAreaCondition 0x58ea30; kind, value):
//              on: with less than 5 coal (AI_AreaGoodsAmount) (3, 16), with
//              more than 3 iron (1, 4), Asians (5, 4) (6, 4), then (2, 4)
//              (4, 8); then, with less than 3 iron, (7, 16) (9, 4) (8, 8)
//              and per race (10 / 11 / 12 / 47, 4). Off: (4, 16) (8, 16)
//              (1, 16) (2, 12) (3, 4) (7, 4) (9, 4) and per race Roman
//              (10, 8), Egyptian (11, 8), Asian (12, 4) (5, 12) (6, 4),
//              Amazon (47, 4). The race is the low word of
//              Player::race (players not range-checked); other races send
//              no race-specific command. EAX is not used by the callers.
//   0x00573670 COMP_EmergencyPowersActWood(const u16* player, const u16*
//              area, stack const u8* on) fastcall, ret 4: the area's node
//              (else OutputDebugStringA "COMP_EmergencyPowersActWood -
//              EcoSector ..." and return), node->value.short_of_wood = *on; then
//              every construction site of the player (byte owner widened
//              to a word) in the area (AI_BuildingArea) that still misses
//              boards (BuildingSiteBytes::boards_missing), except
//              stonecutters, woodcutters, sawmills, foresters and small
//              towers, gets SetBuildingWorking (0x58eac0) with working =
//              !*on (the wood goes to the wood industry). EAX not used.
//   0x00573560 COMP_EmergencyPowersActStone(const u16* player, const u16*
//              area, stack const u8* on) fastcall, ret 4 (round 13): the
//              stone version (its own "...ActStone - EcoSector ..." text):
//              node->value.short_of_stone = *on; then over the same construction
//              sites a stonecutter site gets AI::SendPrioritizeSite
//              (0x58e510, ai_prioritize_site.cpp; ECX = the id dword, EDX =
//              the player byte), whatever *on is; woodcutters, sawmills,
//              foresters and small towers are left alone; every other site
//              still missing stones (BuildingSiteBytes::stones_missing) gets
//              SetBuildingWorking with working = !*on. EAX not used.
//   0x00573760 AI::EnsureGoodsSupply(const u8* goods, const u8* player,
//              stack const u16* area) fastcall, ret 4: 1 if the area has the
//              goods (AX of AI_AreaGoodsAmount); 0 if the area has no
//              finished toolsmith (AI_CountBuildings, its area quirk
//              included); 1 if Area::settings1[goods] is set already; else
//              COMP_ForceProduction(on) and AI::SendRaiseGoodsPriority, 1.
//   0x0059bf70 AI::OrderMissingTools(const u16* player, const u16* area)
//              fastcall: over the buildings (AI_GetBuilding until the error
//              flag): the player's (byte widened) finished buildings in the
//              area (AI::AreaAlongRow of position x / y +2 / +4) without a
//              worker (+8) whose worker needs a tool
//              (g_aiBuildingToolAndWorker), with no idle worker of that
//              settler type in the area (AI_CountAreaSettlersOfType), the
//              tool not in stock and a finished toolsmith there: if
//              settings1[tool] is 0, SendRaiseGoodsPriority for the tool
//              and, unless forced already (AI::IsForceProduction),
//              COMP_ForceProduction(on); either way it counts as needed.
//              Nothing needed and forced: COMP_ForceProduction(off). EAX
//              not used (its caller 0x550f80 overwrites AX and passes
//              the dword to a word reader).
//   0x0057abc0 LOCAL_WARE_REQUEST_AGENT::CheckWorkerOrTool(note) thiscall
//              (`this` unused), ret 4: the note's building type (+0x1c):
//              1 if it needs no tool, or a worker of its settler type is in
//              the area of the note's position (AI::AreaAlongRow; the area
//              dword is passed by address), or AI::EnsureGoodsSupply(tool,
//              g_aiPlayerNumber, area) says 1; else OutputDebugStringA
//              "KEIN PASSENDES WERKZEUG VORHANDEN" (no suitable tool) and 0.
//   0x0057ab70 LOCAL_WARE_REQUEST_AGENT::WorkOnNote(note) thiscall, slot
//              4, ret 4: CComputerPlayer::DeactivateNoteOf(g_aiPlayer,
//              note), BLACK_BOARD_NOTE::SetFlags(note, 8), then
//              ReportToRequester(note, 100 if CheckWorkerOrTool else 0, 0).
//              AX = 100 (the upper half is a leftover, nobody reads it).

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/enums/buildings.h"
#include "game/enums/goods.h"
#include "game/enums/races.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/texts.h"
#include "hooks.h"
#include "system/program.h"
#include "msvc6/format.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::msvc6

namespace s3re::game {

using namespace ai;
using B = BuildingType;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall AI_AreaGoodsAmount(const std::uint8_t* goods, const std::uint16_t* area);  // ai/ai_helpers.cpp
std::uint32_t __fastcall AI_CountBuildings(std::uint32_t player, std::uint32_t type, std::uint32_t area);  // ai/ai_helpers.cpp
std::uint32_t __fastcall AI_CountAreaSettlersOfType(const std::uint8_t* type, const std::uint16_t* area);  // ai/ai_map_queries.cpp
void __fastcall AI_SendSetAreaCondition(const void* player, const void* area, const void* kind, const void* value);  // ai/ai_commands.cpp
void __fastcall AI_SendRaiseGoodsPriority(const void* good, const void* player, const void* area);  // ai/ai_commands.cpp
std::uint32_t __fastcall AI_IsForceProduction(std::uint32_t player, std::uint32_t area);  // ai/ai_player_nodes.cpp
void __fastcall COMP_ForceProduction(const std::uint16_t* player, const std::uint16_t* area, const std::uint8_t* on);  // below
std::uint32_t __fastcall AI_BuildingArea(const std::uint16_t* building);  // ai/ai_helpers.cpp
void __fastcall AI_SendSetBuildingWorking(const void* player, const void* building, const void* working);  // ai/ai_commands.cpp
void __fastcall AI_SendPrioritizeSite(const std::uint32_t*, const std::uint8_t*);  // ai/ai_prioritize_site.cpp
void __fastcall CComputerPlayer_DeactivateNoteOf(ai::ComputerPlayer* self, void* edx, s3re::game::ai::BlackBoardNote* note);  // ai/ai_computer_player.cpp
std::uint32_t __fastcall BLACK_BOARD_NOTE_SetFlags(s3re::game::ai::BlackBoardNote* self, void*, std::uint32_t bits);  // ai/ai_computer_player.cpp
void __fastcall BLACK_BOARD_NOTE_ReportToRequester(s3re::game::ai::BlackBoardNote* self, void*, std::uint32_t result, std::uint32_t value);  // ai/ai_computer_player.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kAreaGoodsAmount = 0x0059dc10;      // AI_AreaGoodsAmount (fastcall)
constexpr std::uintptr_t kCountBuildings = 0x0059dac0;       // AI_CountBuildings (fastcall)
constexpr std::uintptr_t kBuildingArea = 0x00599610;         // AI_BuildingArea (fastcall)
constexpr std::uintptr_t kCountAreaSettlers = 0x0059dc70;    // AI_CountAreaSettlersOfType (fastcall)
constexpr std::uintptr_t kIsForceProduction = 0x00572fa0;    // AI::IsForceProduction (fastcall)
constexpr std::uintptr_t kSetAreaCondition = 0x0058ea30;     // AI::SendSetAreaCondition (fastcall)
constexpr std::uintptr_t kSetBuildingWorking = 0x0058eac0;   // AI::SendSetBuildingWorking (fastcall)
constexpr std::uintptr_t kPrioritizeSite = 0x0058e510;       // AI::SendPrioritizeSite (fastcall)
constexpr std::uintptr_t kRaiseGoodsPriority = 0x0058e7d0;   // AI::SendRaiseGoodsPriority (fastcall)
constexpr std::uintptr_t kForceProduction = 0x00572fc0;      // COMP_ForceProduction (fastcall)
constexpr std::uintptr_t kEnsureGoodsSupply = 0x00573760;    // AI::EnsureGoodsSupply (fastcall)
constexpr std::uintptr_t kDeactivateNoteOf = 0x00551610;     // CComputerPlayer::DeactivateNoteOf (thiscall)
constexpr std::uintptr_t kSetFlags = 0x00582440;             // BLACK_BOARD_NOTE::SetFlags (thiscall)
constexpr std::uintptr_t kReportToRequester = 0x00582480;    // BLACK_BOARD_NOTE::ReportToRequester (thiscall)
constexpr std::uintptr_t kCheckWorkerOrTool = 0x0057abc0;    // LOCAL_WARE_REQUEST_AGENT::CheckWorkerOrTool

constexpr std::size_t kTextBytes = 256;  // the original's stack buffer (0x11c bytes of locals)
constexpr std::uint32_t kEnoughCoal = 5;
constexpr std::uint32_t kEnoughIron = 3;
constexpr std::uint16_t kNoteFlagWorkedOn = 8;  // BLACK_BOARD_NOTE::SetFlags(8) before the report
constexpr std::uint32_t kToolFound = 100;
constexpr std::uint16_t kWorkOnNoteResult = 100;

// The player's node for an area (AI::FindNode 0x573be0, inlined in both
// COMP functions), or null.
AiAreaNode* AreaNode(std::uint16_t player, std::uint16_t area) {
    const auto* land = g_aiLandEvaluation.get();
    const AiAreaNode* head = land->lists[player].head;  // (not range-checked)
    for (AiAreaNode* node = head->next; node != head; node = node->next) {
        if (node->value.area == area) {
            return node;
        }
    }
    return nullptr;
}

std::uint32_t GoodsInArea(std::uint8_t goods, const std::uint16_t* area) {
    return S3RE_CALL(kAreaGoodsAmount, AI_AreaGoodsAmount)(&goods, area);
}

bool HasToolsmith(std::uint8_t player, std::uint16_t area) {
    return static_cast<std::uint16_t>(S3RE_CALL(kCountBuildings, AI_CountBuildings)(player, Value(B::Toolsmith), area)) != 0;
}

std::uint16_t AreaAlongRow(std::uint16_t x, std::uint16_t y) {
    return static_cast<std::uint16_t>(ai::AreaAlongRow(x, y));
}

std::uint16_t IdleWorkersInArea(std::uint8_t type, const std::uint16_t* area) {
    return static_cast<std::uint16_t>(S3RE_CALL(kCountAreaSettlers, AI_CountAreaSettlersOfType)(&type, area));
}

void SetAreaCondition(std::uint8_t player, const std::uint16_t* area, std::uint8_t kind, std::uint8_t value) {
    S3RE_CALL(kSetAreaCondition, AI_SendSetAreaCondition)(&player, area, &kind, &value);
}

void RaiseGoodsPriority(const std::uint8_t* goods, const std::uint8_t* player, const std::uint16_t* area) {
    S3RE_CALL(kRaiseGoodsPriority, AI_SendRaiseGoodsPriority)(goods, player, area);
}

bool IsForceProduction(std::uint16_t player, std::uint16_t area) {
    return S3RE_CALL(kIsForceProduction, AI_IsForceProduction)(player, area) != 0;
}

void ForceProduction(const std::uint16_t* player, const std::uint16_t* area, bool on) {
    const std::uint8_t flag = on ? 1 : 0;
    S3RE_CALL(kForceProduction, COMP_ForceProduction)(player, area, &flag);
}

void LogDebugString(const char* text) { TellDebugger(text); }

// (kind, value) of one SetAreaCondition command.
struct AreaCondition {
    std::uint8_t kind;
    std::uint8_t value;
};

}  // namespace

using EmergencyFn = void(__fastcall*)(const std::uint16_t* player, const std::uint16_t* area, const std::uint8_t* on);
using NoteCheckFn = std::uint32_t(__fastcall*)(void* self, void* edx, RequestNote* note);

void __fastcall COMP_ForceProduction(const std::uint16_t* player, const std::uint16_t* area, const std::uint8_t* on);
void __fastcall COMP_EmergencyPowersActWood(const std::uint16_t* player, const std::uint16_t* area,
                                            const std::uint8_t* on);
void __fastcall COMP_EmergencyPowersActStone(const std::uint16_t* player, const std::uint16_t* area,
                                             const std::uint8_t* on);
std::uint32_t __fastcall AI_EnsureGoodsSupply(const std::uint8_t* goods, const std::uint8_t* player,
                                              const std::uint16_t* area);
void __fastcall AI_OrderMissingTools(const std::uint16_t* player, const std::uint16_t* area);
std::uint32_t __fastcall LOCAL_WARE_REQUEST_AGENT_CheckWorkerOrTool(void* self, void* edx, RequestNote* note);
std::uint32_t __fastcall LOCAL_WARE_REQUEST_AGENT_WorkOnNote(ai::LocalWareRequestAgent* self, void* edx, RequestNote* note);

using ForceProductionFn = decltype(&COMP_ForceProduction);
S3RE_HOOK(0x00572fc0, COMP_ForceProduction, ForceProductionFn, Original_COMP_ForceProduction, COMP_ForceProduction);
S3RE_HOOK(0x00573670, COMP_EmergencyPowersActWood, decltype(&COMP_EmergencyPowersActWood), Original_COMP_EmergencyPowersActWood,
          COMP_EmergencyPowersActWood);
S3RE_HOOK(0x00573560, COMP_EmergencyPowersActStone, decltype(&COMP_EmergencyPowersActStone), Original_COMP_EmergencyPowersActStone,
          COMP_EmergencyPowersActStone);
using EnsureGoodsFn = decltype(&AI_EnsureGoodsSupply);
S3RE_HOOK(0x00573760, AI_EnsureGoodsSupply, EnsureGoodsFn, Original_AI_EnsureGoodsSupply, AI_EnsureGoodsSupply);
using OrderToolsFn = decltype(&AI_OrderMissingTools);
S3RE_HOOK(0x0059bf70, AI_OrderMissingTools, OrderToolsFn, Original_AI_OrderMissingTools, AI_OrderMissingTools);
S3RE_HOOK(0x0057abc0, LOCAL_WARE_REQUEST_AGENT_CheckWorkerOrTool, decltype(&LOCAL_WARE_REQUEST_AGENT_CheckWorkerOrTool),
          Original_LOCAL_WARE_REQUEST_AGENT_CheckWorkerOrTool, LOCAL_WARE_REQUEST_AGENT_CheckWorkerOrTool);
S3RE_HOOK(0x0057ab70, LOCAL_WARE_REQUEST_AGENT_WorkOnNote, decltype(&LOCAL_WARE_REQUEST_AGENT_WorkOnNote), Original_LOCAL_WARE_REQUEST_AGENT_WorkOnNote,
          LOCAL_WARE_REQUEST_AGENT_WorkOnNote);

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
    switch (race) {  // jump table 0x573534
    case Value(Race::Roman): set({10, 4}); break;
    case Value(Race::Egyptian): set({11, 4}); break;
    case Value(Race::Asian): set({12, 4}); break;
    case Value(Race::Amazon): set({47, 4}); break;
    default: break;
    }
}

// 0x57330b..0x573530: the commands when it is switched off.
void ForceOff(std::uint8_t player, const std::uint16_t* area, std::uint16_t race) {
    const auto set = [&](AreaCondition condition) {
        SetAreaCondition(player, area, condition.kind, condition.value);
    };
    for (AreaCondition condition : {AreaCondition{4, 16}, AreaCondition{8, 16}, AreaCondition{1, 16},
                                    AreaCondition{2, 12}, AreaCondition{3, 4}, AreaCondition{7, 4},
                                    AreaCondition{9, 4}}) {
        set(condition);
    }
    switch (race) {  // jump table 0x573544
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

// Purpose: Switches "force production" of a computer player's economy area
// on or off: records it in the area's node and sets the area's production
// conditions (which ones depend on the coal and iron in stock and on the
// race).
void __fastcall COMP_ForceProduction(const std::uint16_t* player, const std::uint16_t* area,
                                     const std::uint8_t* on) {
    char text[kTextBytes];
    // (the original logs "AUS" (off) when switching on and "AN" when off)
    const GameText& format = *on != 0 ? texts::kForceProductionOff : texts::kForceProductionOn;
    msvc6::Sprintf(text, format.c_str(), static_cast<std::uint32_t>(*player),
                                            static_cast<std::uint32_t>(*area));
    LogDebugString(text);
    AiAreaNode* node = AreaNode(*player, *area);
    if (node == nullptr) {
        LogDebugString(texts::kForceProductionNotOwner.c_str());
        return;
    }
    node->value.force_production = *on;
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
    return art == B::Stonecutter || art == B::Woodcutter || art == B::Sawmill ||
           art == B::Forester || art == B::SmallTower;
}

}  // namespace

// Purpose: In a wood emergency of a computer player's economy area, stops
// (or, when it is over, restarts) the construction sites still waiting for
// boards, except those of the wood industry and small towers.
void __fastcall COMP_EmergencyPowersActWood(const std::uint16_t* player, const std::uint16_t* area,
                                            const std::uint8_t* on) {
    AiAreaNode* node = AreaNode(*player, *area);
    if (node == nullptr) {
        LogDebugString(texts::kEmergencyWoodNotOwner.c_str());
        return;
    }
    node->value.short_of_wood = *on;
    std::uint32_t error = 0;
    std::uint32_t id = 0;
    do {
        ++id;
        const layout::Building* building = ai::BuildingOf(id, &error);
        if (building == nullptr || *player != building->owner || building->buildup == 0) {
            continue;
        }
        const std::uint32_t number = id;
        using BuildingAreaFn = std::uint32_t(__fastcall*)(const std::uint32_t* building);
        if (*area != static_cast<std::uint16_t>(S3RE_CALL(kBuildingArea, AI_BuildingArea)(ai::LowWord(number)))) {
            continue;
        }
        if (KeepsWorking(building->art) || building->site.boards_missing == 0) {
            continue;
        }
        const std::uint8_t working = *on == 0 ? 1 : 0;
        const auto playerByte = static_cast<std::uint8_t>(*player);
        S3RE_CALL(kSetBuildingWorking, AI_SendSetBuildingWorking)(&playerByte, &number, &working);
    } while (error == 0);
}

namespace {

// The sites the stone emergency leaves alone (besides the stonecutters,
// which get priority): the wood industry and the small tower.
bool KeepsStones(BuildingType art) {
    return art == B::Woodcutter || art == B::Sawmill || art == B::Forester ||
           art == B::SmallTower;
}

}  // namespace

// Purpose: In a stone emergency of a computer player's economy area, gives
// the stonecutter sites priority and stops (or, when it is over, restarts)
// the other construction sites still waiting for stones, except those of the
// wood industry and small towers.
void __fastcall COMP_EmergencyPowersActStone(const std::uint16_t* player, const std::uint16_t* area,
                                             const std::uint8_t* on) {
    AiAreaNode* node = AreaNode(*player, *area);
    if (node == nullptr) {
        LogDebugString(texts::kEmergencyStoneNotOwner.c_str());
        return;
    }
    node->value.short_of_stone = *on;
    std::uint32_t error = 0;
    std::uint32_t id = 0;
    do {
        ++id;
        const layout::Building* building = ai::BuildingOf(id, &error);
        if (building == nullptr || *player != building->owner || building->buildup == 0) {
            continue;
        }
        const std::uint32_t number = id;
        using BuildingAreaFn = std::uint32_t(__fastcall*)(const std::uint32_t* building);
        if (*area != static_cast<std::uint16_t>(S3RE_CALL(kBuildingArea, AI_BuildingArea)(ai::LowWord(number)))) {
            continue;
        }
        const auto playerByte = static_cast<std::uint8_t>(*player);
        if (building->art == B::Stonecutter) {
            S3RE_CALL(kPrioritizeSite, AI_SendPrioritizeSite)(&number, &playerByte);
            continue;
        }
        if (KeepsStones(building->art) || building->site.stones_missing == 0) {
            continue;
        }
        const std::uint8_t working = *on == 0 ? 1 : 0;
        S3RE_CALL(kSetBuildingWorking, AI_SendSetBuildingWorking)(&playerByte, &number, &working);
    } while (error == 0);
}

// Purpose: Makes sure an economy area of a computer player gets a goods
// type (a tool): fine if it is in stock; impossible without a toolsmith;
// otherwise forces production and raises the goods' priority.
std::uint32_t __fastcall AI_EnsureGoodsSupply(const std::uint8_t* goods, const std::uint8_t* player,
                                              const std::uint16_t* area) {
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

// Purpose: Gets tools made for a computer player's buildings that stand
// without a worker for lack of a tool (raising the tool's priority and
// forcing production), and stops the forced production when no tool is
// missing any more.
void __fastcall AI_OrderMissingTools(const std::uint16_t* player, const std::uint16_t* area) {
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
        const AiToolAndWorker& entry = g_aiBuildingToolAndWorker[Value(building->art)];  // (art up to 255: past the table)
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

// Purpose: Checks whether the worker of a building a computer player wants
// can start: no tool needed, a worker already waiting in the area, or the
// tool can be had (EnsureGoodsSupply); logs "no suitable tool" otherwise.
std::uint32_t __fastcall LOCAL_WARE_REQUEST_AGENT_CheckWorkerOrTool(void* /*self*/, void* /*edx*/,
                                                                     RequestNote* note) {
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
    using EnsureFn = std::uint32_t(__fastcall*)(const std::uint8_t* goods, const std::uint8_t* player,
                                                const void* area);
    if (S3RE_CALL(kEnsureGoodsSupply, AI_EnsureGoodsSupply)(&goods, &g_aiPlayerNumber.get(), ai::LowWord(area)) != 0) {
        return 1;
    }
    LogDebugString(texts::kAiNoSuitableTool.c_str());
    return 0;
}

std::uint32_t LocalWareRequestAgent::WorkOnNote(BlackBoardNote* wareRequest) {
    auto* const note = static_cast<RequestNote*>(wareRequest);
    S3RE_CALL(kDeactivateNoteOf, CComputerPlayer_DeactivateNoteOf)(g_aiPlayer, nullptr, note);
    note->SetFlags(kNoteFlagWorkedOn);
    const std::uint32_t found = S3RE_CALL(kCheckWorkerOrTool, LOCAL_WARE_REQUEST_AGENT_CheckWorkerOrTool)(this, nullptr, note);
    note->ReportToRequester(found != 0 ? kToolFound : 0, 0);
    return kWorkOnNoteResult;
}

// Purpose: The LOCAL_WARE_REQUEST_AGENT's turn on its note: takes the note
// off the active list and reports to whoever asked whether the building's
// worker can start (100) or not (0).
std::uint32_t __fastcall LOCAL_WARE_REQUEST_AGENT_WorkOnNote(ai::LocalWareRequestAgent* self, void* /*edx*/, RequestNote* note) {
    return self->LocalWareRequestAgent::WorkOnNote(note);
}

}  // namespace s3re::game
