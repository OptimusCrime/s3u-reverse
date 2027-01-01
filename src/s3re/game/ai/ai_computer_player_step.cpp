// A computer player's step (re/computer_players.md "The per-step entry").

#include "game/ai/ai_area_events.h"
#include "game/ai/ai_building_orders.h"
#include "game/ai/ai_evaland_cells.h"
#include "game/ai/ai_force_production.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_site_queries.h"
#include "game/ai/ai_map_access.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "registration.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

namespace {

// The three timers: each runs its work when it passes player + its period
// and restarts at player + its start (so the computer players take turns).
constexpr std::uint32_t kCountdownPeriod = 14;  // timer274: candidate countdowns (every 15 steps)
constexpr std::uint32_t kResourcePeriod = 71;   // timer278: exploited resources, foresters
constexpr std::uint32_t kResourceStart = 1;
constexpr std::uint32_t kEconomyPeriod = 844;  // timer27c: tools, mine food, basic economy
constexpr std::uint32_t kEconomyStart = 4;
constexpr std::uint32_t kNoArea = 0xffffffff;  // area before the first step (Init)

AiLandEvaluation* LandOf(const ComputerPlayer* self) { return self->land_evaluation.get(); }

// 0x550fb4: every record's countdowns one lower.
void CountDownCandidates(const ComputerPlayer* self) {
    for (AiArea& record : LandOf(self)->areas[self->player]) {
        for (std::uint16_t& value : record.candidate_values) {
            if (value != 0) {
                --value;
            }
        }
    }
}

// The next record, round robin (the first one after a change of the player's areas).
void MoveToNextArea(ComputerPlayer* self) {
    AiLandEvaluation* land = LandOf(self);
    std::list<AiArea>& records = land->areas[self->player];
    auto next = records.begin();
    if (self->area != kNoArea && land->areas_changed[self->player] == 0) {
        next = std::find_if(records.begin(), records.end(), [self](const AiArea& one) { return &one == self->data; });
        if (next == records.end() || ++next == records.end()) {
            next = records.begin();
        }
    }
    land->areas_changed[self->player] = 0;
    self->data = &*next;
    self->area = next->area;
}

// The low word.
std::uint32_t WordSlot(std::uint32_t value) { return value & 0xffff; }

}  // namespace

S3RE_METHOD(0x00550f80, ai::ComputerPlayer::Step);

// 0x550f80: One logic step of a computer player: keeps its land evaluation current, then works on one of its economy
// areas in turn (the blackboard agents, the next building), with slower periodic checks (building countdowns every 15
// steps, resources and foresters every 71, tools, mine food and the basic economy every 841), staggered between the
// computer players by their number.
void ai::ComputerPlayer::Step() {
    ++steps;
    ++timer274;
    if (timer274 > this->player + kCountdownPeriod) {
        timer274 = static_cast<std::uint16_t>(this->player);
        CountDownCandidates(this);
    }
    LandOf(this)->UpdateNextCells();
    if (LandOf(this)->ProcessPendingEvents() != 0) {
        return;
    }
    if (LandOf(this)->areas[this->player].empty()) {
        // 0x55103a: without land a computer player can only fight.
        AI_SetCurrentPlayer(this);
        BlackBoardAgent* attack = agents[Value(AgentKind::Attack)].get();
        attack->Run();
        return;
    }
    MoveToNextArea(this);
    AI_SetCurrentPlayer(this);

    ++timer278;
    if (timer278 > this->player + kResourcePeriod) {
        // 0x551108
        timer278 = static_cast<std::uint16_t>(this->player + kResourceStart);
        const std::uint32_t ecx = ((this->player + kResourcePeriod) & 0xffff0000) | (this->player & 0xffff);
        AI_DiscountExploitedResources(ecx);
        const std::uint32_t area = WordSlot(this->area);
        const std::uint32_t player = WordSlot(this->player);
        AI_SetForestersWorking(ai::LowWord(area), ai::LowWord(player));
        return;
    }
    UpdateBlackboard();
    StartBestBuilding();
    ++timer27c;
    if (timer27c > this->player + kEconomyPeriod) {
        // 0x55117e
        timer27c = static_cast<std::uint16_t>(this->player + kEconomyStart);
        const std::uint32_t player = WordSlot(this->player);
        const std::uint32_t area = WordSlot(this->area);
        AI_OrderMissingTools(ai::LowWord(player), ai::LowWord(area));
        COMP_FoodForMines(ai::LowWord(player), ai::LowWord(area));
        AI_CheckBasicEconomy(ai::LowWord(player), data);
    }
    RaiseBuildPriorities();
    ++data->steps_since_expansion;
}

}  // namespace s3re::game
