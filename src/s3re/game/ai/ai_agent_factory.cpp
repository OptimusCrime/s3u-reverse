// The computer players' agent factory (Rainer\compGlobs.cpp;
// re/computer_players.md "Classes").
//
//   0x0056f6d0 AI::CreateAgent(kind) fastcall (ECX, low word; jump table
//              0x56fa68): operator new of the agent's size, the vtable
//              stored (the inlined constructor), the agent's Init called
//              (thiscall; it stores the kind and the fields); null: Win32::ThrowOutOfMemory
//              ("agentPtr", "E:\Siedler3\Rainer\compGlobs.cpp", the line of
//              the kind). EAX = the agent; 0 for a kind above 10.

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

namespace {

constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;  // Win32::ThrowOutOfMemory (never returns)

// One case of the factory: the agent, or the out-of-memory error with the
// line of the check in compGlobs.cpp.
template <typename Agent>
BlackBoardAgent* NewAgent(std::int32_t line) {
    auto* const agent = new Agent;
    if (agent == nullptr) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)(texts::kAgentPtr.c_str(), texts::kCompGlobsSourceFile.c_str(), line);
    }
    return agent;
}

}  // namespace

ai::BlackBoardAgent* __fastcall AI_CreateAgent(std::uint32_t kind);

using CreateAgentFn = decltype(&AI_CreateAgent);
S3RE_HOOK(0x0056f6d0, AI_CreateAgent, CreateAgentFn, Original_AI_CreateAgent, AI_CreateAgent);

// Purpose: Makes a computer player's agent of a kind (economy, attack,
// safety, map worker, the request handlers, ...).
ai::BlackBoardAgent* __fastcall AI_CreateAgent(std::uint32_t kind) {
    switch (static_cast<AgentKind>(static_cast<std::uint16_t>(kind))) {  // jump table 0x56fa68
    case AgentKind::LocalWareRequest: return NewAgent<LocalWareRequestAgent>(169);
    case AgentKind::HouseGroundRequest: return NewAgent<HouseGroundRequestAgent>(177);
    case AgentKind::HouseRequest: return NewAgent<HouseRequestAgent>(185);
    case AgentKind::GlobalExpandEmpire: return NewAgent<ExpandEmpireAgent>(193);
    case AgentKind::DoBuildHouse: return NewAgent<DoBuildHouseAgent>(201);
    case AgentKind::ComputerPlayer: return NewAgent<ComputerPlayerAgent>(209);
    case AgentKind::MapWorker: return NewAgent<MapWorkerAgent>(217);
    case AgentKind::Attack: return NewAgent<AttackAgent>(225);
    case AgentKind::Economy: return NewAgent<EconomyAgent>(233);
    case AgentKind::Safety: return NewAgent<SafetyAgent>(240);
    case AgentKind::CentrumCheck: return NewAgent<CentrumCheckAgent>(248);
    }
    return nullptr;
}

}  // namespace s3re::game
