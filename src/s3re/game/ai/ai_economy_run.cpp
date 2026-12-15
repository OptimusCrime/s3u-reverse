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
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/world_buffer.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __cdecl AI_HasBasicEconomy();  // ai/ai_has_basic_economy.cpp
std::uint32_t __fastcall T_ECONOMY_AGENT_TakeAreaSnapshot(ai::EconomyAgent* agent, void*);  // ai/ai_economy_snapshot.cpp
void __fastcall T_ECONOMY_AGENT_ConsiderBuildings(ai::EconomyAgent* self, void*);  // ai/ai_economy_consider.cpp
void __fastcall T_ECONOMY_AGENT_DemolishSurplusResidence(ai::EconomyAgent*, void*);  // ai/ai_economy_actions.cpp
void __fastcall T_ECONOMY_AGENT_PromoteSoldiers(ai::EconomyAgent* self, void*);  // ai/ai_economy_actions.cpp
void __fastcall T_ECONOMY_AGENT_AdjustSoldierShares(ai::EconomyAgent* self, void*);  // ai/ai_soldier_shares.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kTakeAreaSnapshot = 0x00567910;     // T_ECONOMY_AGENT::TakeAreaSnapshot
constexpr std::uintptr_t kConsiderBuildings = 0x0056a1a0;    // T_ECONOMY_AGENT::ConsiderBuildings
constexpr std::uintptr_t kDemolishSurplus = 0x0056a000;      // T_ECONOMY_AGENT::DemolishSurplusResidence
constexpr std::uintptr_t kPromoteSoldiers = 0x0056a0f0;      // T_ECONOMY_AGENT::PromoteSoldiers
constexpr std::uintptr_t kAdjustSoldierShares = 0x0056a840;  // T_ECONOMY_AGENT::AdjustSoldierShares
constexpr std::uintptr_t kUpdateShortages = 0x0056aa60;      // T_ECONOMY_AGENT::UpdateMaterialShortages
constexpr std::uintptr_t kHasBasicEconomy = 0x005720b0;      // AI::HasBasicEconomy (cdecl)
S3RE_CODE_CONSTANT std::uintptr_t kEmergencyWood = S3RE_CODE(0x00573670, COMP_EmergencyPowersActWood);        // COMP_EmergencyPowersActWood (fastcall)
S3RE_CODE_CONSTANT std::uintptr_t kEmergencyStone = S3RE_CODE(0x00573560, COMP_EmergencyPowersActStone);       // COMP_EmergencyPowersActStone (fastcall)

constexpr std::uint32_t kRunsBetweenActions = 14;  // past player number + 14 runs
constexpr std::uint32_t kStageColumns = 5;         // the stock tables' row length (race * 5 + stage)
constexpr std::uint32_t kShortageStage = 1;        // the column the limits come from
constexpr std::uint8_t kShortBelow = 8;            // start below entry / 8
constexpr std::int32_t kEnoughAbove = 6;           // end above entry / 6

using AgentStepFn = void(__fastcall*)(EconomyAgent* self, void* edx);
using EmergencyFn = void(__fastcall*)(const std::uint16_t* player, const std::uint16_t* area, const std::uint8_t* on);

// Player::race of a player of g_aiWorld (the number is not range-checked).
std::int32_t PlayerRace(std::uint8_t number) { return (&g_aiWorld.get()->players[0])[number].race; }

void CallStep(std::uintptr_t address, EconomyAgent* self) { reinterpret_cast<AgentStepFn>(address)(self, nullptr); }

bool HasBasicEconomy() {
    using Fn = std::uint32_t(__cdecl*)();
    return S3RE_CALL_AS(kHasBasicEconomy, AI_HasBasicEconomy, Fn)() != 0;
}

// The stage-1 entry of a per-race stock table (not range-checked: the
// original's address arithmetic, wrapping).
std::uint8_t StockEntry(const std::uint8_t (&table)[4][5], std::int32_t race) {
    return (&table[0][0])[static_cast<std::uint32_t>(race) * kStageColumns + kShortageStage];
}

// 0x56aa60..0x56ab06 (boards) and 0x56ab06..0x56abb2 (stones).
void UpdateShortage(EconomyAgent* self, std::uint16_t stock, std::uint8_t entry, std::size_t shortOffset,
                    std::uintptr_t emergency) {
    const auto shortFlag = [shortOffset] {
        return *reinterpret_cast<const std::uint32_t*>(reinterpret_cast<const std::uint8_t*>(g_aiPlayerData.get()) +
                                                       shortOffset);
    };
    std::uint8_t on = 0;
    if (stock < static_cast<std::uint8_t>(entry / kShortBelow) && shortFlag() == 0 && !HasBasicEconomy()) {
        on = 1;
    } else if (!(static_cast<std::int32_t>(stock) > entry / kEnoughAbove && shortFlag() != 0)) {
        return;
    }
    const std::uint16_t player = g_aiPlayerNumber;
    reinterpret_cast<EmergencyFn>(emergency)(&player, &self->area, &on);
}

}  // namespace

void __fastcall T_ECONOMY_AGENT_Run(EconomyAgent* self, void* edx);
void __fastcall T_ECONOMY_AGENT_UpdateMaterialShortages(EconomyAgent* self, void* edx);

S3RE_HOOK(0x00567890, T_ECONOMY_AGENT_Run, AgentStepFn, Original_T_ECONOMY_AGENT_Run, T_ECONOMY_AGENT_Run);
S3RE_HOOK(0x0056aa60, T_ECONOMY_AGENT_UpdateMaterialShortages, AgentStepFn,
          Original_T_ECONOMY_AGENT_UpdateMaterialShortages, T_ECONOMY_AGENT_UpdateMaterialShortages);

// Purpose: One turn of a computer player's economy agent: takes stock of the
// current economy area and decides what to build; every few turns also
// tears down surplus residences, promotes soldiers, adjusts the weapon split
// and handles wood and stone emergencies.
void __fastcall T_ECONOMY_AGENT_Run(EconomyAgent* self, void* /*edx*/) {
    self->area = static_cast<std::uint16_t>(g_aiPlayer.get()->area);
    self->race = PlayerRace(g_aiPlayerNumber);
    CallStep(CallAddress(S3RE_CALL(kTakeAreaSnapshot, T_ECONOMY_AGENT_TakeAreaSnapshot)), self);
    CallStep(CallAddress(S3RE_CALL(kConsiderBuildings, T_ECONOMY_AGENT_ConsiderBuildings)), self);
    ++self->run_count;
    if (static_cast<std::int32_t>(self->run_count) <= static_cast<std::int32_t>(g_aiPlayerNumber + kRunsBetweenActions)) {
        return;
    }
    self->run_count = 0;
    CallStep(CallAddress(S3RE_CALL(kDemolishSurplus, T_ECONOMY_AGENT_DemolishSurplusResidence)), self);
    CallStep(CallAddress(S3RE_CALL(kPromoteSoldiers, T_ECONOMY_AGENT_PromoteSoldiers)), self);
    CallStep(CallAddress(S3RE_CALL(kAdjustSoldierShares, T_ECONOMY_AGENT_AdjustSoldierShares)), self);
    CallStep(CallAddress(S3RE_CALL(kUpdateShortages, T_ECONOMY_AGENT_UpdateMaterialShortages)), self);
}

// Purpose: Starts or ends a computer player's wood and stone emergencies in
// the current economy area, from its boards and stones in stock.
void __fastcall T_ECONOMY_AGENT_UpdateMaterialShortages(EconomyAgent* self, void* /*edx*/) {
    UpdateShortage(self, self->boards, StockEntry(g_aiWantedWoodStock.get(), self->race),
                   offsetof(AiPlayerData, short_of_wood), kEmergencyWood);
    UpdateShortage(self, self->stones, StockEntry(g_aiWantedStoneStock.get(), self->race),
                   offsetof(AiPlayerData, short_of_stone), kEmergencyStone);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the callees are recording stubs (the agent steps and HasBasicEconomy
// through CalleeStubs; the two emergencies through ScopedJump, recording
// the player word, whether the area pointer is the agent's, and the flag).
// ---------------------------------------------------------------------------

namespace {

struct RunCall {
    std::uint32_t callee;
    std::uint32_t values[3];
    bool operator==(const RunCall& other) const { return std::memcmp(this, &other, sizeof(*this)) == 0; }
};

std::vector<RunCall>* g_runLog = nullptr;
const EconomyAgent* g_runAgent = nullptr;
std::uint32_t g_basicEconomy = 0;

template <std::uintptr_t Address>
void __fastcall RecordEmergency(const std::uint16_t* player, const std::uint16_t* area, const std::uint8_t* on) {
    g_runLog->push_back({Address, {*player, area == &g_runAgent->area ? 1u : 0u, *on}});
}

struct SavedRunGlobals {
    CGameData* world = g_aiWorld;
    ComputerPlayer* player = g_aiPlayer;
    AiPlayerData* data = g_aiPlayerData;
    std::uint8_t number = g_aiPlayerNumber;
    ~SavedRunGlobals() {
        g_aiWorld = world;
        g_aiPlayer = player;
        g_aiPlayerData = data;
        g_aiPlayerNumber = number;
    }
};

void CompareRun(test::Context& ctx, AgentStepFn run, AgentStepFn shortages, int cases) {
    SavedRunGlobals saved;
    test::WorldBuffer buffer(sizeof(CGameData));
    CGameData* world = buffer.world();
    g_aiWorld = world;
    std::vector<std::uint8_t> computerBytes(sizeof(ComputerPlayer));
    g_aiPlayer = reinterpret_cast<ComputerPlayer*>(computerBytes.data());
    std::vector<std::uint8_t> dataA(sizeof(AiPlayerData)), dataB(sizeof(AiPlayerData));

    test::CalleeStubs stubs;
    stubs.SetWorld(nullptr);
    const auto step = [&](std::uintptr_t callee) {
        return [callee](CGameData*, std::uint32_t self, const std::uint32_t*) {
            g_runLog->push_back({static_cast<std::uint32_t>(callee),
                                 {self == reinterpret_cast<std::uint32_t>(g_runAgent) ? 1u : 0u, 0, 0}});
            return 0u;
        };
    };
    stubs.Install<0, kTakeAreaSnapshot>(step(kTakeAreaSnapshot));
    stubs.Install<0, kConsiderBuildings>(step(kConsiderBuildings));
    stubs.Install<0, kDemolishSurplus>(step(kDemolishSurplus));
    stubs.Install<0, kPromoteSoldiers>(step(kPromoteSoldiers));
    stubs.Install<0, kAdjustSoldierShares>(step(kAdjustSoldierShares));
    stubs.Install<0, kHasBasicEconomy>([](CGameData*, std::uint32_t, const std::uint32_t*) {
        g_runLog->push_back({static_cast<std::uint32_t>(kHasBasicEconomy), {g_basicEconomy, 0, 0}});
        return g_basicEconomy;
    });
    test::ScopedJump wood(kEmergencyWood, reinterpret_cast<const void*>(&RecordEmergency<kEmergencyWood>));
    test::ScopedJump stone(kEmergencyStone, reinterpret_cast<const void*>(&RecordEmergency<kEmergencyStone>));
    // Run's call of UpdateMaterialShortages is recorded in the Run cases;
    // the shortage cases call it directly.
    stubs.Install<0, kUpdateShortages>(step(kUpdateShortages));

    int emergencies = 0;
    for (int i = 0; i < cases && ctx.failures() == 0; ++i) {
        test::Rng& rng = ctx.rng();
        const bool runCase = rng.Chance(1, 2);
        g_aiPlayerNumber = static_cast<std::uint8_t>(rng.Chance(1, 10) ? rng.Below(256) : rng.Below(20));
        g_aiPlayer.get()->area = rng.Next32();
        (&world->players[0])[g_aiPlayerNumber].race =
            static_cast<std::int32_t>(rng.Chance(1, 10) ? rng.Below(40) : rng.Below(4));  // (the tables' neighbours too)
        g_basicEconomy = rng.Chance(1, 2) ? 0 : rng.Next32() | 1;
        rng.Fill(dataA.data(), dataA.size());
        auto* data = reinterpret_cast<AiPlayerData*>(dataA.data());
        data->short_of_wood = rng.Chance(1, 2) ? 0 : rng.Next32() | 1;
        data->short_of_stone = rng.Chance(1, 2) ? 0 : rng.Next32() | 1;
        dataB = dataA;
        EconomyAgent agentA{};
        rng.Fill(&agentA, sizeof(agentA));
        agentA.race = static_cast<std::int32_t>(rng.Chance(1, 10) ? rng.Below(40) : rng.Below(4));
        agentA.run_count = static_cast<std::uint16_t>(rng.Chance(3, 4) ? g_aiPlayerNumber + 13 + rng.Below(4)
                                                                        : rng.Next32());
        agentA.boards = static_cast<std::uint16_t>(rng.Chance(3, 4) ? rng.Below(40) : rng.Next32());
        agentA.stones = static_cast<std::uint16_t>(rng.Chance(3, 4) ? rng.Below(40) : rng.Next32());
        EconomyAgent agentB = agentA;

        std::vector<RunCall> logA, logB;
        g_runLog = &logA;
        g_runAgent = &agentA;
        g_aiPlayerData = reinterpret_cast<AiPlayerData*>(dataA.data());
        (runCase ? Original_T_ECONOMY_AGENT_Run : Original_T_ECONOMY_AGENT_UpdateMaterialShortages)(&agentA, nullptr);
        g_runLog = &logB;
        g_runAgent = &agentB;
        g_aiPlayerData = reinterpret_cast<AiPlayerData*>(dataB.data());
        (runCase ? run : shortages)(&agentB, nullptr);
        stubs.Take();
        for (const RunCall& call : logA) {
            emergencies += call.callee == kEmergencyWood || call.callee == kEmergencyStone ? 1 : 0;
        }
        bool same = S3RE_EXPECT(logA == logB);
        same &= S3RE_EXPECT_MEM_EQ(&agentA, &agentB, sizeof(agentA));
        same &= S3RE_EXPECT_MEM_EQ(dataA.data(), dataB.data(), dataA.size());
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d (%s), %u vs %u calls", i, runCase ? "run" : "shortages",
                     static_cast<unsigned>(logA.size()), static_cast<unsigned>(logB.size()));
        }
    }
    g_runLog = nullptr;
    if (cases >= 1000) {
        S3RE_EXPECT(emergencies > cases / 10);
    }
}

void __fastcall WrongRun(EconomyAgent* self, void* /*edx*/) {
    // Wrong: the actions run one turn earlier (>= instead of >).
    self->area = static_cast<std::uint16_t>(g_aiPlayer.get()->area);
    self->race = PlayerRace(g_aiPlayerNumber);
    CallStep(kTakeAreaSnapshot, self);
    CallStep(kConsiderBuildings, self);
    ++self->run_count;
    if (static_cast<std::int32_t>(self->run_count) < static_cast<std::int32_t>(g_aiPlayerNumber + kRunsBetweenActions)) {
        return;
    }
    self->run_count = 0;
    CallStep(kDemolishSurplus, self);
    CallStep(kPromoteSoldiers, self);
    CallStep(kAdjustSoldierShares, self);
    CallStep(kUpdateShortages, self);
}

void __fastcall WrongShortages(EconomyAgent* self, void* /*edx*/) {
    // Wrong: the stone limits come from the wood table.
    UpdateShortage(self, self->boards, StockEntry(g_aiWantedWoodStock.get(), self->race),
                   offsetof(AiPlayerData, short_of_wood), kEmergencyWood);
    UpdateShortage(self, self->stones, StockEntry(g_aiWantedWoodStock.get(), self->race),
                   offsetof(AiPlayerData, short_of_stone), kEmergencyStone);
}

}  // namespace

S3RE_TEST(AiEconomyRun_MatchOriginal) {
    CompareRun(ctx, &T_ECONOMY_AGENT_Run, &T_ECONOMY_AGENT_UpdateMaterialShortages, 6000);
}

S3RE_TEST(AiEconomyRun_ComparisonDetectsWrongImplementation) {
    {
        test::Context quiet(ctx.name(), 1, /*quiet=*/true);
        CompareRun(quiet, &WrongRun, &T_ECONOMY_AGENT_UpdateMaterialShortages, 4000);
        S3RE_EXPECT(quiet.failures() > 0);
    }
    {
        test::Context quiet(ctx.name(), 2, /*quiet=*/true);
        CompareRun(quiet, &T_ECONOMY_AGENT_Run, &WrongShortages, 4000);
        S3RE_EXPECT(quiet.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
