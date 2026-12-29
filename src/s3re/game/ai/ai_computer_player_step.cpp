// A computer player's step (the unnamed source file before
// Rainer\Cevaland.cpp; re/computer_players.md "The per-step entry").
//
//   0x00550f80 CComputerPlayer::Step() thiscall, called once per computer
//              player and logic step by CLogicThread::Step 0x53db30. With p
//              = player (+0x76c, the whole dword in every comparison and
//              index), the three step timers are staggered by p:
//              ++steps; ++timer274 and, once it passes p + 14 (unsigned),
//              timer274 = p and every node of CEvaLand::lists[p] lowers its
//              57 candidate_values by one (not below 0; the loop re-reads
//              the list head each round). Then the land evaluation's
//              UpdateNextCells 0x5547a0 and ProcessPendingEvents 0x554980
//              (through land_evaluation +0x774, re-read for each call);
//              non-zero: done. A player without nodes (list count 0):
//              SetCurrentPlayer 0x551a30 and agents[7] (T_ATTACK_AGENT)
//              slot 8 (run), done. Otherwise the current node moves on:
//              with area != 0xffffffff and areas_changed[p] == 0 to
//              data->next (the head: its first node), else to the first
//              node and areas_changed[p] = 0; area = the node's area word.
//              SetCurrentPlayer; ++timer278 past p + 71: timer278 = p + 1,
//              DiscountExploitedResources 0x59bc20 (ECX: p's low word, the
//              upper half of p + 71's), SetForestersWorking 0x59c0f0
//              (&area, &p as words in stack dwords whose upper halves are
//              leftovers), done. Else UpdateBlackboard 0x5517d0,
//              StartBestBuilding 0x551a70; ++timer27c past p + 844:
//              timer27c = p + 4, OrderMissingTools 0x59bf70 (&p, &area),
//              COMP_FoodForMines 0x5724e0 (&p, &area), CheckBasicEconomy
//              0x5720c0 (&p, data). Last RaiseBuildPriorities 0x551b10 and
//              ++data->value.steps_since_expansion (data re-read). EAX: the last
//              callee's or ProcessPendingEvents' result; CLogicThread::Step
//              doesn't use it (void here).

#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "hooks.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall AI_SetCurrentPlayer(ai::ComputerPlayer* player);  // ai/ai_helpers.cpp
void __fastcall AI_DiscountExploitedResources(std::uint32_t player);  // ai/ai_evaland_cells.cpp
void __fastcall AI_SetForestersWorking(const std::uint16_t* area, const std::uint16_t* player);  // ai/ai_building_orders.cpp
void __fastcall AI_OrderMissingTools(const std::uint16_t* player, const std::uint16_t* area);  // ai/ai_force_production.cpp
void __fastcall COMP_FoodForMines(const std::uint16_t* player, const std::uint16_t* area);  // ai/ai_area_events.cpp
std::uint32_t __fastcall AI_CheckBasicEconomy(const std::uint16_t* player, void*, ai::AiAreaNode* data);  // ai/ai_site_queries.cpp

namespace {

// Callees, called through their S3.EXE addresses.
constexpr std::uintptr_t kUpdateNextCells = 0x005547a0;        // CEvaLand::UpdateNextCells (thiscall)
constexpr std::uintptr_t kProcessPendingEvents = 0x00554980;   // CEvaLand::ProcessPendingEvents (thiscall)
constexpr std::uintptr_t kSetCurrentPlayer = 0x00551a30;       // AI::SetCurrentPlayer (fastcall)
constexpr std::uintptr_t kDiscountExploited = 0x0059bc20;      // AI::DiscountExploitedResources (fastcall)
constexpr std::uintptr_t kSetForestersWorking = 0x0059c0f0;    // AI::SetForestersWorking (fastcall)
constexpr std::uintptr_t kUpdateBlackboard = 0x005517d0;       // CComputerPlayer::UpdateBlackboard (thiscall)
constexpr std::uintptr_t kStartBestBuilding = 0x00551a70;      // CComputerPlayer::StartBestBuilding (thiscall)
constexpr std::uintptr_t kOrderMissingTools = 0x0059bf70;      // AI::OrderMissingTools (fastcall)
constexpr std::uintptr_t kFoodForMines = 0x005724e0;           // COMP_FoodForMines (fastcall)
constexpr std::uintptr_t kCheckBasicEconomy = 0x005720c0;      // AI::CheckBasicEconomy (fastcall)
constexpr std::uintptr_t kRaiseBuildPriorities = 0x00551b10;   // CComputerPlayer::RaiseBuildPriorities (thiscall)

// The three timers: each runs its work when it passes player + its period
// and restarts at player + its start (so the computer players take turns).
constexpr std::uint32_t kCountdownPeriod = 14;   // timer274: candidate countdowns (every 15 steps)
constexpr std::uint32_t kResourcePeriod = 71;    // timer278: exploited resources, foresters
constexpr std::uint32_t kResourceStart = 1;
constexpr std::uint32_t kEconomyPeriod = 844;    // timer27c: tools, mine food, basic economy
constexpr std::uint32_t kEconomyStart = 4;
constexpr std::uint32_t kNoArea = 0xffffffff;    // area before the first step (Init)
constexpr std::size_t kRunSlot = 8;              // BlackBoardAgent vtable slot 8 (+0x20): Run

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
AiLandEvaluation* LandOf(const ComputerPlayer* self) {
    return self->land_evaluation;
}

AiAreaNode* FirstNode(const AiList& list) {
    return list.head->next;
}

// 0x550fb4: every node's countdowns one lower.
void CountDownCandidates(const ComputerPlayer* self) {
    auto* node = FirstNode(LandOf(self)->lists[self->player]);
    while (node != LandOf(self)->lists[self->player].head) {
        for (std::uint16_t& value : node->value.candidate_values) {
            if (value != 0) {
                --value;
            }
        }
        node = node->next;
    }
}

// 0x551052: the next node, round robin (the first one after a change of
// the player's areas).
void MoveToNextNode(ComputerPlayer* self) {
    AiLandEvaluation* land = LandOf(self);
    const std::uint32_t p = self->player;
    if (self->area != kNoArea && land->areas_changed[p] == 0) {
        self->data = self->data->next;
        const AiAreaNode* head = LandOf(self)->lists[self->player].head;
        if (self->data == head) {
            self->data = head->next;
        }
        self->area = self->data->value.area;
    } else {
        land->areas_changed[p] = 0;
        AiList& list = LandOf(self)->lists[self->player];
        self->area = FirstNode(list)->value.area;
        self->data = FirstNode(list);
    }
}

// A word passed by address in a stack dword, as the original does.
std::uint32_t WordSlot(std::uint32_t value) {
    return value & 0xffff;
}

}  // namespace

void __fastcall CComputerPlayer_Step(ComputerPlayer* self, void* edx);

using StepFn = decltype(&CComputerPlayer_Step);
S3RE_HOOK(0x00550f80, CComputerPlayer_Step, StepFn, Original_CComputerPlayer_Step, CComputerPlayer_Step);

// Purpose: One logic step of a computer player: keeps its land evaluation
// current, then works on one of its economy areas in turn (the blackboard
// agents, the next building), with slower periodic checks (resources,
// foresters, tools, mine food) staggered between the computer players.
void __fastcall CComputerPlayer_Step(ComputerPlayer* self, void* /*edx*/) {
    ++self->steps;
    ++self->timer274;
    if (self->timer274 > self->player + kCountdownPeriod) {
        self->timer274 = static_cast<std::uint16_t>(self->player);
        CountDownCandidates(self);
    }
    LandOf(self)->UpdateNextCells();
    if (LandOf(self)->ProcessPendingEvents() != 0) {
        return;
    }
    if (LandOf(self)->lists[self->player].count == 0) {
        // 0x55103a: without land a computer player can only fight.
        S3RE_CALL(kSetCurrentPlayer, AI_SetCurrentPlayer)(self);
        BlackBoardAgent* attack = self->agents[Value(AgentKind::Attack)];
        attack->Run();
        return;
    }
    MoveToNextNode(self);
    S3RE_CALL(kSetCurrentPlayer, AI_SetCurrentPlayer)(self);

    ++self->timer278;
    if (self->timer278 > self->player + kResourcePeriod) {
        // 0x551108
        self->timer278 = static_cast<std::uint16_t>(self->player + kResourceStart);
        const std::uint32_t ecx = ((self->player + kResourcePeriod) & 0xffff0000) | (self->player & 0xffff);
        S3RE_CALL(kDiscountExploited, AI_DiscountExploitedResources)(ecx);
        const std::uint32_t area = WordSlot(self->area);
        const std::uint32_t player = WordSlot(self->player);
        S3RE_CALL(kSetForestersWorking, AI_SetForestersWorking)(ai::LowWord(area), ai::LowWord(player));
        return;
    }
    self->UpdateBlackboard();
    self->StartBestBuilding();
    ++self->timer27c;
    if (self->timer27c > self->player + kEconomyPeriod) {
        // 0x55117e
        self->timer27c = static_cast<std::uint16_t>(self->player + kEconomyStart);
        const std::uint32_t player = WordSlot(self->player);
        const std::uint32_t area = WordSlot(self->area);
        S3RE_CALL(kOrderMissingTools, AI_OrderMissingTools)(ai::LowWord(player), ai::LowWord(area));
        S3RE_CALL(kFoodForMines, COMP_FoodForMines)(ai::LowWord(player), ai::LowWord(area));
        S3RE_CALL(kCheckBasicEconomy, AI_CheckBasicEconomy)(ai::LowWord(player), nullptr, self->data);
    }
    self->RaiseBuildPriorities();
    ++self->data->value.steps_since_expansion;
}

}  // namespace s3re::game
