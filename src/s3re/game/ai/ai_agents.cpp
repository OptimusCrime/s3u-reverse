// The computer players' agents and their start values (re/computer_players.md "Classes").

#include "game/ai/ai_agents.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

using namespace ai;
using layout::kPlayers;

// ---------------------------------------------------------------- the agents' constructors

S3RE_METHOD(0x0055ca60, ai::BlackBoardAgent::BlackBoardAgent);
S3RE_METHOD(0x0056cd00, ai::ExpandEmpireAgent::ExpandEmpireAgent);
S3RE_METHOD(0x00584680, ai::ComputerPlayerAgent::ComputerPlayerAgent);
S3RE_METHOD(0x0057cda0, ai::MapWorkerAgent::MapWorkerAgent);
S3RE_METHOD(0x0055ebe0, ai::AttackAgent::AttackAgent);
S3RE_METHOD(0x00567850, ai::EconomyAgent::EconomyAgent);
S3RE_METHOD(0x00586830, ai::SafetyAgent::SafetyAgent);
S3RE_METHOD(0x00560dd0, ai::CentrumCheckAgent::CentrumCheckAgent);

// 0x55ca60
ai::BlackBoardAgent::BlackBoardAgent(AgentKind agentKind) : kind(Value(agentKind)) {}

// 0x56cd00: The agent that expands a computer player's land.
ai::ExpandEmpireAgent::ExpandEmpireAgent() : BlackBoardAgent(AgentKind::GlobalExpandEmpire), military_cursor(0) {}

// 0x584680: The computer player's general agent.
ai::ComputerPlayerAgent::ComputerPlayerAgent() : BlackBoardAgent(AgentKind::ComputerPlayer), runs(0) {}

// 0x57cda0: The map worker agent (patrols, towers).
ai::MapWorkerAgent::MapWorkerAgent()
    : BlackBoardAgent(AgentKind::MapWorker), run_count(0), unk09{}, residence_cursor(0), unk10(0) {}

// 0x55ebe0
ai::AttackAgent::AttackAgent() : BlackBoardAgent(AgentKind::Attack), unk08(0), unk0c(0) {}

// 0x567850
ai::EconomyAgent::EconomyAgent() : BlackBoardAgent(AgentKind::Economy), run_count(0), unk12(0), unk14{} {}

// 0x586830: The safety (defence) agent.
ai::SafetyAgent::SafetyAgent() : BlackBoardAgent(AgentKind::Safety), run_count(0), cell_x(0), cell_y(0), unk0e{} {}

// 0x560dd0: The agent that checks the computer player's centre ("Centrum", probably its castle). Its first run does
// the check at once: the counter starts above the 42 runs between checks.
ai::CentrumCheckAgent::CentrumCheckAgent()
    : BlackBoardAgent(AgentKind::CentrumCheck),
      run_count(140),
      unk0a(0),
      waterworks_steps(0),
      unk0e(0),
      unk10(0),
      forester_steps(0),
      unk14{} {}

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
