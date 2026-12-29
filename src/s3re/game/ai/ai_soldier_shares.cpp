// T_ECONOMY_AGENT::AdjustSoldierShares (0x0056a840; computer players,
// session 56): thiscall, no arguments; EAX not used (its caller, the
// economy agent's snapshot 0x567910, clobbers it).
//
// The population (EconomyAgent::population, a word) chooses a stage: above
// g_aiPopulationStages[3] / 2 (250) stage 3, above [2] (100) stage 2, above
// [1] (40) stage 1, else 0. Nothing happens while the area node's
// share_stage already holds that stage; at or below 40 also nothing when
// the population is exactly 40 and share_stage was set before (not 0xff:
// the original's `jae` on the equal case). Otherwise share_stage = stage
// and each of the area's three weapon shares (Area::settings_extra, kinds
// 1..3) moves towards g_aiWeaponShares[stage]: (target - current) / 5
// (signed, truncated) ChangeToolSettings commands (AI::SendChangeToolSettings
// 0x58e740 with the player, the area, the kind and the direction byte 1 up /
// 0 down), the current value read once per share.

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/tables.h"
#include "game/world.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall AI_SendChangeToolSettings(const void* player, const void* area, const void* kind, const void* value);  // ai/ai_commands.cpp

namespace {

constexpr std::uintptr_t kSendChangeToolSettings = 0x0058e740;  // fastcall (player*, area*; kind*, up*)
constexpr std::uint8_t kNoStage = 0xff;
constexpr std::size_t kShares = 3;
constexpr std::int32_t kShareStep = 5;  // one command moves a share by 5

// 0x56a842..0x56a8cc: the stage for the population, or -1 when the shares
// stay as they are.
std::int32_t NewStage(std::uint16_t population, std::uint8_t current) {
    const auto& stages = g_aiPopulationStages;
    std::uint8_t stage = 0;
    if (population > static_cast<std::uint16_t>(stages[3] >> 1)) {
        stage = 3;
    } else if (population > stages[2]) {
        stage = 2;
    } else if (population > stages[1]) {
        stage = 1;
    } else if (current != kNoStage && population >= stages[1]) {
        return -1;  // (exactly 40, quirk kept)
    }
    return stage == current ? -1 : stage;
}

}  // namespace

void __fastcall T_ECONOMY_AGENT_AdjustSoldierShares(EconomyAgent* self, void* edx);
using AdjustFn = decltype(&T_ECONOMY_AGENT_AdjustSoldierShares);
S3RE_HOOK(0x0056a840, T_ECONOMY_AGENT_AdjustSoldierShares, AdjustFn, Original_T_ECONOMY_AGENT_AdjustSoldierShares,
          T_ECONOMY_AGENT_AdjustSoldierShares);

// Purpose: The economy agent's weapon split: as the area's population grows
// through the stages, the computer player sends ChangeToolSettings commands
// that move the area's three weapon shares towards the stage's split.
void __fastcall T_ECONOMY_AGENT_AdjustSoldierShares(EconomyAgent* self, void* /*edx*/) {
    AiAreaNode* data = g_aiPlayerData;
    const std::int32_t stage = NewStage(self->population, data->value.share_stage);
    if (stage < 0) {
        return;
    }
    data->value.share_stage = static_cast<std::uint8_t>(stage);
    const std::uint8_t* targets = g_aiWeaponShares[g_aiPlayerData.get()->value.share_stage];
    for (std::size_t k = 0; k < kShares; ++k) {
        // The area is not range-checked (the original's address arithmetic).
        const layout::Area* area = g_aiWorld.get()->areas + self->area;
        const std::uint8_t current = area->settings_extra[k];
        if (current == targets[k]) {
            continue;
        }
        const std::int32_t steps = (static_cast<std::int32_t>(targets[k]) - current) / kShareStep;
        std::uint8_t up = steps > 0 ? 1 : 0;
        for (std::int32_t n = std::abs(steps); n > 0; --n) {
            std::uint8_t kind = static_cast<std::uint8_t>(k + 1);
            S3RE_CALL(kSendChangeToolSettings, AI_SendChangeToolSettings)(&g_aiPlayerNumber.get(), &self->area, &kind, &up);
        }
    }
}

}  // namespace s3re::game
