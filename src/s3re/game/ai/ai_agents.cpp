// The computer players' agents and their start values (re/computer_players.md "Classes").

#include "game/ai/ai_agents.h"
#include "game/ai/ai_helpers.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using namespace ai;
using layout::kPlayers;

namespace {

// The agent kinds: ai::AgentKind (ai_layout.h).

constexpr std::uint16_t kCentrumCheckInitial = 140;  // 0x560dd0: word +8 after the clearing

void SetKind(BlackBoardAgent* self, AgentKind kind) { BLACK_BOARD_AGENT_Init(self, static_cast<std::uint16_t>(kind)); }

}  // namespace

std::uint32_t GLOBAL_EXPAND_EMPIRE_AGENT_Init(s3re::game::ai::ExpandEmpireAgent* self);
std::uint32_t COMPUTER_PLAYER_AGENT_Init(s3re::game::ai::ComputerPlayerAgent* self);
std::uint32_t T_MAP_WORKER_AGENT_Init(s3re::game::ai::MapWorkerAgent* self);
std::uint32_t T_ATTACK_AGENT_Init(s3re::game::ai::AttackAgent* self);
std::uint32_t T_ECONOMY_AGENT_Init(s3re::game::ai::EconomyAgent* self);
std::uint32_t T_SAFETY_AGENT_Init(s3re::game::ai::SafetyAgent* self);
std::uint32_t CCentrumCheckAgent_Init(s3re::game::ai::CentrumCheckAgent* self);
std::uint32_t AI_CountPlayersTakingPart();

// ---------------------------------------------------------------- the agents' Init and constructors

S3RE_FUNCTION(0x0056cd00, GLOBAL_EXPAND_EMPIRE_AGENT_Init);

// 0x56cd00: Sets up the agent that expands a computer player's land (kind 3).
std::uint32_t GLOBAL_EXPAND_EMPIRE_AGENT_Init(ExpandEmpireAgent* self) {
    SetKind(self, AgentKind::GlobalExpandEmpire);
    self->military_cursor = 0;
    return 0;
}

S3RE_FUNCTION(0x00584680, COMPUTER_PLAYER_AGENT_Init);

// 0x584680: Sets up the computer player's general agent (kind 5).
std::uint32_t COMPUTER_PLAYER_AGENT_Init(ComputerPlayerAgent* self) {
    SetKind(self, AgentKind::ComputerPlayer);
    self->runs = 0;
    return 0;
}

S3RE_FUNCTION(0x0057cda0, T_MAP_WORKER_AGENT_Init);

// 0x57cda0: Sets up the map worker agent (patrols, towers; kind 6).
std::uint32_t T_MAP_WORKER_AGENT_Init(MapWorkerAgent* agent) {
    SetKind(agent, AgentKind::MapWorker);
    agent->run_count = 0;
    std::memset(agent->unk09, 0, sizeof(agent->unk09));
    agent->residence_cursor = 0;
    agent->unk10 = 0;
    return 0;
}

S3RE_FUNCTION(0x0055ebe0, T_ATTACK_AGENT_Init);

// 0x55ebe0: Sets up the attack agent (kind 7).
std::uint32_t T_ATTACK_AGENT_Init(s3re::game::ai::AttackAgent* self) {
    SetKind(self, AgentKind::Attack);
    self->unk08 = 0;
    self->unk0c = 0;
    return 0;
}

S3RE_FUNCTION(0x00567850, T_ECONOMY_AGENT_Init);

// 0x567850: Sets up the economy agent (kind 8).
std::uint32_t T_ECONOMY_AGENT_Init(EconomyAgent* agent) {
    SetKind(agent, AgentKind::Economy);
    // The seven dwords +0x10..+0x2b (EconomyAgent in ai_layout.h).
    agent->run_count = 0;
    agent->unk12 = 0;
    for (std::uint32_t& value : agent->unk14) {
        value = 0;
    }
    return 0;
}

S3RE_FUNCTION(0x00586830, T_SAFETY_AGENT_Init);

// 0x586830: Sets up the safety (defence) agent (kind 9).
std::uint32_t T_SAFETY_AGENT_Init(s3re::game::ai::SafetyAgent* self) {
    SetKind(self, AgentKind::Safety);
    self->run_count = 0;
    self->cell_x = 0;
    self->cell_y = 0;
    std::memset(self->unk0e, 0, sizeof(self->unk0e));
    return 0;
}

S3RE_FUNCTION(0x00560dd0, CCentrumCheckAgent_Init);

// 0x560dd0: Sets up the agent that checks the computer player's centre (kind 10; "Centrum", probably its castle).
std::uint32_t CCentrumCheckAgent_Init(s3re::game::ai::CentrumCheckAgent* self) {
    SetKind(self, AgentKind::CentrumCheck);
    self->unk0a = 0;
    self->waterworks_steps = 0;
    self->unk0e = 0;
    self->unk10 = 0;
    self->forester_steps = 0;
    for (std::uint16_t& value : self->unk14) {
        value = 0;
    }
    self->run_count = kCentrumCheckInitial;
    return 0;
}

// The constructors: the kind and the start values.
ExpandEmpireAgent::ExpandEmpireAgent() { GLOBAL_EXPAND_EMPIRE_AGENT_Init(this); }
ComputerPlayerAgent::ComputerPlayerAgent() { COMPUTER_PLAYER_AGENT_Init(this); }
MapWorkerAgent::MapWorkerAgent() { T_MAP_WORKER_AGENT_Init(this); }
AttackAgent::AttackAgent() { T_ATTACK_AGENT_Init(this); }
EconomyAgent::EconomyAgent() { T_ECONOMY_AGENT_Init(this); }
SafetyAgent::SafetyAgent() { T_SAFETY_AGENT_Init(this); }
CentrumCheckAgent::CentrumCheckAgent() { CCentrumCheckAgent_Init(this); }

// ---------------------------------------------------------------- helpers

S3RE_FUNCTION(0x00572370, AI_CountPlayersTakingPart);

// 0x572370: How many players take part in the game (set up once for the computer players,
// CComputerPlayer::InitAiGlobals).
std::uint32_t AI_CountPlayersTakingPart() {
    const CGameData* world = g_aiWorld;
    std::uint32_t count = 0;
    for (std::size_t p = 0; p < kPlayers; ++p) {
        if (world->players[p].active != 0) {
            ++count;
        }
    }
    return count;
}

}  // namespace s3re::game
