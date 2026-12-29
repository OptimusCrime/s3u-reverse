// The economy agent's run (computer players, round 13;
// Rainer\CompDoBuildHouseReq.cpp; re/computer_players.md). Both thiscall
// on the T_ECONOMY_AGENT (ai_layout.h EconomyAgent), no arguments; EAX is
// not used by their callers.
//
//   0x00567890 T_ECONOMY_AGENT::Run, vtable slot 8 (agent_slot::kRun,
//              CComputerPlayer::RunAgents 0x551590): area = the current
//              computer player's area (ComputerPlayer::area, low word), race
//              = Player::race of g_aiPlayerNumber in g_aiWorld; then
//              TakeAreaSnapshot 0x567910 and ConsiderBuildings 0x56a1a0.
//              run_count + 1; once it is above the player number + 14 it
//              goes back to 0 and DemolishSurplusResidence 0x56a000,
//              PromoteSoldiers 0x56a0f0, AdjustSoldierShares 0x56a840 and
//              UpdateMaterialShortages run (so player n's agent does that
//              every n + 15th run).
//   0x0056aa60 T_ECONOMY_AGENT::UpdateMaterialShortages: boards, then
//              stones. The race's stage-1 entry of g_aiWantedWoodStock /
//              g_aiWantedStoneStock (index race * 5 + 1, not range-checked)
//              gives the limits: below entry / 8 in stock, with the area
//              node (g_aiPlayerData) not short yet and the basic economy
//              not established yet (AI::HasBasicEconomy 0x5720b0), the
//              emergency starts (COMP_EmergencyPowersActWood 0x573670 /
//              COMP_EmergencyPowersActStone 0x573560 with on = 1); otherwise
//              above entry / 6 while short it ends (on = 0). The player
//              argument points at g_aiPlayerNumber widened to a word, the
//              area argument at the agent's area.

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/tables.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall COMP_EmergencyPowersActWood(const std::uint16_t* player, const std::uint16_t* area, const std::uint8_t* on);  // ai/ai_force_production.cpp
void __fastcall COMP_EmergencyPowersActStone(const std::uint16_t* player, const std::uint16_t* area, const std::uint8_t* on);  // ai/ai_force_production.cpp
std::uint32_t __cdecl AI_HasBasicEconomy();  // ai/ai_has_basic_economy.cpp
std::uint32_t __fastcall T_ECONOMY_AGENT_TakeAreaSnapshot(ai::EconomyAgent* agent, void*);  // ai/ai_economy_snapshot.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kTakeAreaSnapshot = 0x00567910;     // T_ECONOMY_AGENT::TakeAreaSnapshot
constexpr std::uintptr_t kConsiderBuildings = 0x0056a1a0;    // T_ECONOMY_AGENT::ConsiderBuildings
constexpr std::uintptr_t kDemolishSurplus = 0x0056a000;      // T_ECONOMY_AGENT::DemolishSurplusResidence
constexpr std::uintptr_t kPromoteSoldiers = 0x0056a0f0;      // T_ECONOMY_AGENT::PromoteSoldiers
constexpr std::uintptr_t kAdjustSoldierShares = 0x0056a840;  // T_ECONOMY_AGENT::AdjustSoldierShares
constexpr std::uintptr_t kUpdateShortages = 0x0056aa60;      // T_ECONOMY_AGENT::UpdateMaterialShortages
constexpr std::uintptr_t kHasBasicEconomy = 0x005720b0;      // AI::HasBasicEconomy (cdecl)
constexpr std::uintptr_t kEmergencyWood = 0x00573670;        // COMP_EmergencyPowersActWood (fastcall)
constexpr std::uintptr_t kEmergencyStone = 0x00573560;       // COMP_EmergencyPowersActStone (fastcall)

constexpr std::uint32_t kRunsBetweenActions = 14;  // past player number + 14 runs
constexpr std::uint32_t kStageColumns = 5;         // the stock tables' row length (race * 5 + stage)
constexpr std::uint32_t kShortageStage = 1;        // the column the limits come from
constexpr std::uint8_t kShortBelow = 8;            // start below entry / 8
constexpr std::int32_t kEnoughAbove = 6;           // end above entry / 6

using AgentStepFn = void(__fastcall*)(EconomyAgent* self, void* edx);
using EmergencyFn = decltype(&COMP_EmergencyPowersActWood);

// Player::race of a player of g_aiWorld (the number is not range-checked).
Race PlayerRace(std::uint8_t number) { return (&g_aiWorld.get()->players[0])[number].race; }

bool HasBasicEconomy() {
    return S3RE_CALL(kHasBasicEconomy, AI_HasBasicEconomy)() != 0;
}

// The stage-1 entry of a per-race stock table (not range-checked: the
// original's address arithmetic, wrapping).
std::uint8_t StockEntry(const std::uint8_t (&table)[4][5], Race race) {
    return (&table[0][0])[static_cast<std::uint32_t>(race) * kStageColumns + kShortageStage];
}

// 0x56aa60..0x56ab06 (boards) and 0x56ab06..0x56abb2 (stones).
void UpdateShortage(EconomyAgent* self, std::uint16_t stock, std::uint8_t entry, std::uint32_t AiArea::*isShort,
                    EmergencyFn emergency) {
    const auto shortFlag = [isShort] {
        return g_aiPlayerData.get()->value.*isShort;
    };
    std::uint8_t on = 0;
    if (stock < static_cast<std::uint8_t>(entry / kShortBelow) && shortFlag() == 0 && !HasBasicEconomy()) {
        on = 1;
    } else if (!(static_cast<std::int32_t>(stock) > entry / kEnoughAbove && shortFlag() != 0)) {
        return;
    }
    const std::uint16_t player = g_aiPlayerNumber;
    emergency(&player, &self->area, &on);
}

}  // namespace

void __fastcall T_ECONOMY_AGENT_Run(EconomyAgent* self, void* edx);
void __fastcall T_ECONOMY_AGENT_UpdateMaterialShortages(EconomyAgent* self, void* edx);

S3RE_HOOK(0x00567890, T_ECONOMY_AGENT_Run, decltype(&T_ECONOMY_AGENT_Run), Original_T_ECONOMY_AGENT_Run, T_ECONOMY_AGENT_Run);
S3RE_HOOK(0x0056aa60, T_ECONOMY_AGENT_UpdateMaterialShortages, decltype(&T_ECONOMY_AGENT_UpdateMaterialShortages),
          Original_T_ECONOMY_AGENT_UpdateMaterialShortages, T_ECONOMY_AGENT_UpdateMaterialShortages);

void EconomyAgent::Run() {
    area = static_cast<std::uint16_t>(g_aiPlayer.get()->area);
    race = PlayerRace(g_aiPlayerNumber);
    S3RE_CALL(kTakeAreaSnapshot, T_ECONOMY_AGENT_TakeAreaSnapshot)(this, nullptr);
    ConsiderBuildings();
    ++run_count;
    if (static_cast<std::int32_t>(run_count) <= static_cast<std::int32_t>(g_aiPlayerNumber + kRunsBetweenActions)) {
        return;
    }
    run_count = 0;
    DemolishSurplusResidence();
    PromoteSoldiers();
    AdjustSoldierShares();
    UpdateMaterialShortages();
}

// Purpose: One turn of a computer player's economy agent: takes stock of the
// current economy area and decides what to build; every few turns also
// tears down surplus residences, promotes soldiers, adjusts the weapon split
// and handles wood and stone emergencies.
void __fastcall T_ECONOMY_AGENT_Run(EconomyAgent* self, void* /*edx*/) {
    self->EconomyAgent::Run();
}

// Purpose: Starts or ends a computer player's wood and stone emergencies in
// the current economy area, from its boards and stones in stock.
void __fastcall T_ECONOMY_AGENT_UpdateMaterialShortages(EconomyAgent* self, void* /*edx*/) {
    UpdateShortage(self, self->boards, StockEntry(g_aiWantedWoodStock.get(), self->race),
                   &AiArea::short_of_wood, S3RE_CALL(kEmergencyWood, COMP_EmergencyPowersActWood));
    UpdateShortage(self, self->stones, StockEntry(g_aiWantedStoneStock.get(), self->race),
                   &AiArea::short_of_stone, S3RE_CALL(kEmergencyStone, COMP_EmergencyPowersActStone));
}

}  // namespace s3re::game
