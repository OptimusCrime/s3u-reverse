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
#include "test/difftest.h"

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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Every kind (and kinds with high bits or above 10) made by the original
// and by ours; compared: null or not, the vtable and the kind word (+4,
// stored by the constructors). The other fields of a new heap block may be
// left uninitialized by a constructor, so they are compared by the
// emulator (whose heap is the same for both).

namespace {

void CompareCreateAgent(test::Context& ctx, CreateAgentFn create, int cases) {
    for (int i = 0; i < cases && ctx.failures() == 0; ++i) {
        test::Rng& rng = ctx.rng();
        const std::uint32_t kind = rng.Below(14) | (rng.Chance(1, 4) ? rng.Next32() << 16 : 0);
        BlackBoardAgent* const a = Original_AI_CreateAgent(kind);
        BlackBoardAgent* const b = create(kind);
        bool same = S3RE_EXPECT_EQ(a == nullptr, b == nullptr);
        if (a != nullptr && b != nullptr) {
            same &= S3RE_EXPECT_MEM_EQ(a, b, 6);
            msvc6::GameOperatorDelete(a);
            msvc6::GameOperatorDelete(b);
        }
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, kind 0x%x", i, kind);
        }
    }
}

BlackBoardAgent* __fastcall WrongCreateAgent(std::uint32_t kind) {
    // Wrong: the safety and economy kinds swapped.
    const std::uint32_t index = kind & 0xffff;
    return AI_CreateAgent(index == 8 ? 9 : index == 9 ? 8 : kind);
}

}  // namespace

S3RE_TEST(AiCreateAgent_MatchOriginal) {
    CompareCreateAgent(ctx, &AI_CreateAgent, 500);
}

S3RE_TEST(AiCreateAgent_ComparisonDetectsWrongImplementation) {
    test::Context quiet(ctx.name(), 1, /*quiet=*/true);
    CompareCreateAgent(quiet, &WrongCreateAgent, 500);
    S3RE_EXPECT(quiet.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
