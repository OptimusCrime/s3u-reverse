// The computer players' agents (BLACK_BOARD_AGENT subclasses, RTTI) and
// small helpers around them (computer players, batch 1;
// re/computer_players.md).
//
// The factory 0x56f6d0 (fastcall kind 0..10) allocates an agent, stores the
// subclass vtable and then calls one of these constructors (thiscall, no
// arguments). Each stores the kind with BLACK_BOARD_AGENT_Init (0x55ca60, word +4)
// and clears the subclass's fields. EAX: not used (the factory returns the
// object), so none of them is compared.
//   0x0056cd00 GLOBAL_EXPAND_EMPIRE_AGENT  kind 3, dword +8 = 0
//   0x00584680 COMPUTER_PLAYER_AGENT       kind 5, word +8 = 0
//   0x0057cda0 T_MAP_WORKER_AGENT          kind 6, dwords +8, +0xc and word +0x10 = 0
//   0x0055ebe0 T_ATTACK_AGENT              kind 7, dwords +8, +0xc = 0
//   0x00567850 T_ECONOMY_AGENT             kind 8, dwords +0x10..+0x28 = 0 (+8..+0xf untouched)
//   0x00586830 T_SAFETY_AGENT              kind 9, dwords +8..+0x18 = 0
//   0x00560dd0 CCentrumCheckAgent          kind 10, dwords +8..+0x24 = 0, then word +8 = 140
//
// Helpers:
//   AI_CountPlayersTakingPart (0x00572370): () the number of the 20 player
//     records of g_aiWorld with Player::active != 0 (0x551b80 stores it in
//     0x7e02f0).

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

// ai_helpers.cpp
void BLACK_BOARD_AGENT_Init(s3re::game::ai::BlackBoardAgent* self, std::uint32_t value);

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

// Purpose: Sets up the agent that expands a computer player's land
// (kind 3).
std::uint32_t GLOBAL_EXPAND_EMPIRE_AGENT_Init(ExpandEmpireAgent* self) {
    SetKind(self, AgentKind::GlobalExpandEmpire);
    self->military_cursor = 0;
    return 0;
}

S3RE_FUNCTION(0x00584680, COMPUTER_PLAYER_AGENT_Init);

// Purpose: Sets up the computer player's general agent (kind 5).
std::uint32_t COMPUTER_PLAYER_AGENT_Init(ComputerPlayerAgent* self) {
    SetKind(self, AgentKind::ComputerPlayer);
    self->runs = 0;
    return 0;
}

S3RE_FUNCTION(0x0057cda0, T_MAP_WORKER_AGENT_Init);

// Purpose: Sets up the map worker agent (patrols, towers; kind 6).
std::uint32_t T_MAP_WORKER_AGENT_Init(MapWorkerAgent* agent) {
    SetKind(agent, AgentKind::MapWorker);
    agent->run_count = 0;  // (the original clears +0x08..+0x11 as two dwords and a word)
    std::memset(agent->unk09, 0, sizeof(agent->unk09));
    agent->residence_cursor = 0;
    agent->unk10 = 0;
    return 0;
}

S3RE_FUNCTION(0x0055ebe0, T_ATTACK_AGENT_Init);

// Purpose: Sets up the attack agent (kind 7).
std::uint32_t T_ATTACK_AGENT_Init(s3re::game::ai::AttackAgent* self) {
    SetKind(self, AgentKind::Attack);
    self->unk08 = 0;
    self->unk0c = 0;
    return 0;
}

S3RE_FUNCTION(0x00567850, T_ECONOMY_AGENT_Init);

// Purpose: Sets up the economy agent (kind 8).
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

// Purpose: Sets up the safety (defence) agent (kind 9).
std::uint32_t T_SAFETY_AGENT_Init(s3re::game::ai::SafetyAgent* self) {
    SetKind(self, AgentKind::Safety);
    // the original clears the five dwords +0x08..+0x1b
    self->run_count = 0;
    self->cell_x = 0;
    self->cell_y = 0;
    std::memset(self->unk0e, 0, sizeof(self->unk0e));
    return 0;
}

S3RE_FUNCTION(0x00560dd0, CCentrumCheckAgent_Init);

// Purpose: Sets up the agent that checks the computer player's
// centre (kind 10; "Centrum", probably its castle).
std::uint32_t CCentrumCheckAgent_Init(s3re::game::ai::CentrumCheckAgent* self) {
    SetKind(self, AgentKind::CentrumCheck);
    // the original clears the eight dwords from +8 (rep stos), then sets +8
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

// The agents' constructors, inlined in the factory AI::CreateAgent 0x56f6d0:
// the vtable (over the base class's), then the agent's Init.
ExpandEmpireAgent::ExpandEmpireAgent() { GLOBAL_EXPAND_EMPIRE_AGENT_Init(this); }
ComputerPlayerAgent::ComputerPlayerAgent() { COMPUTER_PLAYER_AGENT_Init(this); }
MapWorkerAgent::MapWorkerAgent() { T_MAP_WORKER_AGENT_Init(this); }
AttackAgent::AttackAgent() { T_ATTACK_AGENT_Init(this); }
EconomyAgent::EconomyAgent() { T_ECONOMY_AGENT_Init(this); }
SafetyAgent::SafetyAgent() { T_SAFETY_AGENT_Init(this); }
CentrumCheckAgent::CentrumCheckAgent() { CCentrumCheckAgent_Init(this); }

// ---------------------------------------------------------------- helpers

S3RE_FUNCTION(0x00572370, AI_CountPlayersTakingPart);

// Purpose: How many players take part in the game (set up once for the
// computer players, 0x551b80).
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
