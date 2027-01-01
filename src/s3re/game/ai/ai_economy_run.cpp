// The economy agent's run (Rainer\CompDoBuildHouseReq.cpp; re/computer_players.md "The economy agent").

#include "game/ai/ai_economy_snapshot.h"
#include "game/ai/ai_force_production.h"
#include "game/ai/ai_has_basic_economy.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/tables.h"
#include "game/world.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

namespace {

constexpr std::uint32_t kRunsBetweenActions = 14;  // past player number + 14 runs
constexpr std::uint32_t kStageColumns = 5;         // the stock tables' row length (race * 5 + stage)
constexpr std::uint32_t kShortageStage = 1;        // the column the limits come from
constexpr std::uint8_t kShortBelow = 8;            // start below entry / 8
constexpr std::int32_t kEnoughAbove = 6;           // end above entry / 6

using EmergencyFn = decltype(&COMP_EmergencyPowersActWood);

// Player::race of a player of g_aiWorld (the number is not range-checked).
Race PlayerRace(std::uint8_t number) { return (&g_aiWorld.get()->players[0])[number].race; }

bool HasBasicEconomy() { return AI_HasBasicEconomy() != 0; }

// The stage-1 entry of a per-race stock table (not range-checked: the
// original's address arithmetic, wrapping).
std::uint8_t StockEntry(const std::uint8_t (&table)[4][5], Race race) {
    return (&table[0][0])[static_cast<std::uint32_t>(race) * kStageColumns + kShortageStage];
}

// 0x56aa60..0x56ab06 (boards) and 0x56ab06..0x56abb2 (stones).
void UpdateShortage(EconomyAgent* self, std::uint16_t stock, std::uint8_t entry, std::uint32_t AiArea::* isShort,
                    EmergencyFn emergency) {
    const auto shortFlag = [isShort] { return g_aiPlayerData->*isShort; };
    std::uint8_t on = 0;
    if (stock < static_cast<std::uint8_t>(entry / kShortBelow) && shortFlag() == 0 && !HasBasicEconomy()) {
        on = 1;
    } else if (static_cast<std::int32_t>(stock) <= entry / kEnoughAbove || shortFlag() == 0) {
        return;
    }
    const std::uint16_t player = g_aiPlayerNumber;
    emergency(&player, &self->area, &on);
}

}  // namespace

S3RE_METHOD(0x0056aa60, ai::EconomyAgent::UpdateMaterialShortages);

void EconomyAgent::Run() {
    area = static_cast<std::uint16_t>(g_aiPlayer.get()->area);
    race = PlayerRace(g_aiPlayerNumber);
    T_ECONOMY_AGENT_TakeAreaSnapshot(this);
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

// 0x56aa60: Starts or ends a computer player's wood and stone emergencies in the current economy area, from its boards
// and stones in stock: below an eighth of what its race wants an emergency starts (unless the area has its basic
// economy), above a sixth it ends.
void ai::EconomyAgent::UpdateMaterialShortages() {
    UpdateShortage(this, boards, StockEntry(g_aiWantedWoodStock.get(), race), &AiArea::short_of_wood,
                   &COMP_EmergencyPowersActWood);
    UpdateShortage(this, stones, StockEntry(g_aiWantedStoneStock.get(), race), &AiArea::short_of_stone,
                   &COMP_EmergencyPowersActStone);
}

}  // namespace s3re::game
