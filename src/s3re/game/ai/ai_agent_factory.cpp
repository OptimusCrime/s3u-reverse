// The computer players' agent factory (Rainer\compGlobs.cpp;
// re/computer_players.md "Classes").
//
//   0x0056f6d0 AI::CreateAgent(kind) fastcall (ECX, low word; jump table
//              0x56fa68): operator new of the agent's size, the vtable
//              stored (the inlined constructor), the agent's Init called
//              (thiscall; it stores the kind and the fields); null: Win32::ThrowOutOfMemory
//              ("agentPtr", "E:\Siedler3\Rainer\compGlobs.cpp", the line of
//              the kind). EAX = the agent; 0 for a kind above 10.

#include "game/ai/ai_agent_factory.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>
#include <memory>
#include <cstring>

namespace s3re::game {

using namespace ai;

std::unique_ptr<ai::BlackBoardAgent> AI_CreateAgent(std::uint32_t kind);

S3RE_FUNCTION(0x0056f6d0, AI_CreateAgent);

// Purpose: Makes a computer player's agent of a kind (economy, attack,
// safety, map worker, the request handlers, ...).
std::unique_ptr<ai::BlackBoardAgent> AI_CreateAgent(std::uint32_t kind) {
    switch (static_cast<AgentKind>(static_cast<std::uint16_t>(kind))) {  // jump table 0x56fa68
    case AgentKind::LocalWareRequest: return std::make_unique<LocalWareRequestAgent>();
    case AgentKind::HouseGroundRequest: return std::make_unique<HouseGroundRequestAgent>();
    case AgentKind::HouseRequest: return std::make_unique<HouseRequestAgent>();
    case AgentKind::GlobalExpandEmpire: return std::make_unique<ExpandEmpireAgent>();
    case AgentKind::DoBuildHouse: return std::make_unique<DoBuildHouseAgent>();
    case AgentKind::ComputerPlayer: return std::make_unique<ComputerPlayerAgent>();
    case AgentKind::MapWorker: return std::make_unique<MapWorkerAgent>();
    case AgentKind::Attack: return std::make_unique<AttackAgent>();
    case AgentKind::Economy: return std::make_unique<EconomyAgent>();
    case AgentKind::Safety: return std::make_unique<SafetyAgent>();
    case AgentKind::CentrumCheck: return std::make_unique<CentrumCheckAgent>();
    }
    return nullptr;
}

}  // namespace s3re::game
