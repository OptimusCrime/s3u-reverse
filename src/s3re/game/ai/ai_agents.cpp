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
//   std_multimap_end_580220 (0x00580220; was AI::List::begin_580220):
//     (iterator* out) thiscall, ret 4: *out = dword +4 (the MSVC6 _Tree's
//     _Head, i.e. end()); EAX = out. The container is the build-order tree
//     at AiAreaNode value +0x68c: MakeBuildOrders 0x57ce90 does end(),
//     -- (0x580270), * (0x580260), erase (0x580240), taking the last
//     (highest-key, best) entry.
//   std_multimap_empty_580230 (0x00580230; was AI::List::empty_580230):
//     () thiscall: EAX = (dword +0xc == 0) (_Size).
//   AI_Pair5_Construct (0x0059c5a0): (const u32* a, const u8* b) thiscall,
//     ret 8: dword +0 = *a, byte +4 = *b; EAX = this.
//   AI_CountPlayersTakingPart (0x00572370): () the number of the 20 player
//     records of g_aiWorld with Player::active != 0 (0x551b80 stores it in
//     0x7e02f0).

#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"
#include "test/world_buffer.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// ai_helpers.cpp
void __fastcall BLACK_BOARD_AGENT_Init(s3re::game::ai::BlackBoardAgent* self, void* edx, std::uint32_t value);

using namespace ai;
using layout::kPlayers;

namespace {

// The agent kinds: ai::AgentKind (ai_layout.h).

constexpr std::uintptr_t kExpandEmpireAgentInit = 0x0056cd00;
constexpr std::uintptr_t kComputerPlayerAgentInit = 0x00584680;
constexpr std::uintptr_t kMapWorkerAgentInit = 0x0057cda0;
constexpr std::uintptr_t kAttackAgentInit = 0x0055ebe0;
constexpr std::uintptr_t kEconomyAgentInit = 0x00567850;
constexpr std::uintptr_t kSafetyAgentInit = 0x00586830;
constexpr std::uintptr_t kCentrumCheckAgentInit = 0x00560dd0;

constexpr std::uint16_t kCentrumCheckInitial = 140;  // 0x560dd0: word +8 after the clearing

void SetKind(BlackBoardAgent* self, AgentKind kind) { BLACK_BOARD_AGENT_Init(self, nullptr, static_cast<std::uint16_t>(kind)); }

// An MSVC6 std::_Tree (map/multimap) object: the build-order tree.
struct TreeHeader {
    std::uint32_t unk0;   // +0 comparator and allocator (empty objects)
    std::uint32_t head;   // +4 _Head (end())
    std::uint32_t unk8;   // +8 _Multi
    std::uint32_t count;  // +0xc _Size
};
static_assert(offsetof(TreeHeader, count) == 0xc);

}  // namespace

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);

std::uint32_t __fastcall GLOBAL_EXPAND_EMPIRE_AGENT_Init(s3re::game::ai::ExpandEmpireAgent* self, void* edx);
std::uint32_t __fastcall COMPUTER_PLAYER_AGENT_Init(s3re::game::ai::ComputerPlayerAgent* self, void* edx);
std::uint32_t __fastcall T_MAP_WORKER_AGENT_Init(s3re::game::ai::MapWorkerAgent* self, void* edx);
std::uint32_t __fastcall T_ATTACK_AGENT_Init(s3re::game::ai::AttackAgent* self, void* edx);
std::uint32_t __fastcall T_ECONOMY_AGENT_Init(s3re::game::ai::EconomyAgent* self, void* edx);
std::uint32_t __fastcall T_SAFETY_AGENT_Init(s3re::game::ai::SafetyAgent* self, void* edx);
std::uint32_t __fastcall CCentrumCheckAgent_Init(s3re::game::ai::CentrumCheckAgent* self, void* edx);
std::uint32_t* __fastcall std_multimap_end_580220(const TreeHeader* self, void* edx, std::uint32_t* out);
std::uint32_t __fastcall std_multimap_empty_580230(const TreeHeader* self, void* edx);
SiteTreeInsertResult* __fastcall AI_Pair5_Construct(SiteTreeInsertResult* self, void* edx, SiteTreeNode* const* where,
                                                    const std::uint8_t* inserted);
std::uint32_t __cdecl AI_CountPlayersTakingPart();

// ---------------------------------------------------------------- the agents' Init and constructors

S3RE_HOOK(0x0056cd00, GLOBAL_EXPAND_EMPIRE_AGENT_Init, decltype(&GLOBAL_EXPAND_EMPIRE_AGENT_Init), Original_GLOBAL_EXPAND_EMPIRE_AGENT_Init,
          GLOBAL_EXPAND_EMPIRE_AGENT_Init);

// Purpose: Sets up the agent that expands a computer player's land
// (kind 3).
std::uint32_t __fastcall GLOBAL_EXPAND_EMPIRE_AGENT_Init(ExpandEmpireAgent* self, void* /*edx*/) {
    SetKind(self, AgentKind::GlobalExpandEmpire);
    self->military_cursor = 0;
    return 0;
}

S3RE_HOOK(0x00584680, COMPUTER_PLAYER_AGENT_Init, decltype(&COMPUTER_PLAYER_AGENT_Init), Original_COMPUTER_PLAYER_AGENT_Init,
          COMPUTER_PLAYER_AGENT_Init);

// Purpose: Sets up the computer player's general agent (kind 5).
std::uint32_t __fastcall COMPUTER_PLAYER_AGENT_Init(ComputerPlayerAgent* self, void* /*edx*/) {
    SetKind(self, AgentKind::ComputerPlayer);
    self->runs = 0;
    return 0;
}

S3RE_HOOK(0x0057cda0, T_MAP_WORKER_AGENT_Init, decltype(&T_MAP_WORKER_AGENT_Init), Original_T_MAP_WORKER_AGENT_Init,
          T_MAP_WORKER_AGENT_Init);

// Purpose: Sets up the map worker agent (patrols, towers; kind 6).
std::uint32_t __fastcall T_MAP_WORKER_AGENT_Init(MapWorkerAgent* agent, void* /*edx*/) {
    SetKind(agent, AgentKind::MapWorker);
    agent->run_count = 0;  // (the original clears +0x08..+0x11 as two dwords and a word)
    std::memset(agent->unk09, 0, sizeof(agent->unk09));
    agent->residence_cursor = 0;
    agent->unk10 = 0;
    return 0;
}

S3RE_HOOK(0x0055ebe0, T_ATTACK_AGENT_Init, decltype(&T_ATTACK_AGENT_Init), Original_T_ATTACK_AGENT_Init, T_ATTACK_AGENT_Init);

// Purpose: Sets up the attack agent (kind 7).
std::uint32_t __fastcall T_ATTACK_AGENT_Init(s3re::game::ai::AttackAgent* self, void* /*edx*/) {
    SetKind(self, AgentKind::Attack);
    self->unk08 = 0;
    self->unk0c = 0;
    return 0;
}

S3RE_HOOK(0x00567850, T_ECONOMY_AGENT_Init, decltype(&T_ECONOMY_AGENT_Init), Original_T_ECONOMY_AGENT_Init,
          T_ECONOMY_AGENT_Init);

// Purpose: Sets up the economy agent (kind 8).
std::uint32_t __fastcall T_ECONOMY_AGENT_Init(EconomyAgent* agent, void* /*edx*/) {
    SetKind(agent, AgentKind::Economy);
    // The seven dwords +0x10..+0x2b (EconomyAgent in ai_layout.h).
    agent->run_count = 0;
    agent->unk12 = 0;
    for (std::uint32_t& value : agent->unk14) {
        value = 0;
    }
    return 0;
}

S3RE_HOOK(0x00586830, T_SAFETY_AGENT_Init, decltype(&T_SAFETY_AGENT_Init), Original_T_SAFETY_AGENT_Init, T_SAFETY_AGENT_Init);

// Purpose: Sets up the safety (defence) agent (kind 9).
std::uint32_t __fastcall T_SAFETY_AGENT_Init(s3re::game::ai::SafetyAgent* self, void* /*edx*/) {
    SetKind(self, AgentKind::Safety);
    // the original clears the five dwords +0x08..+0x1b
    self->run_count = 0;
    self->cell_x = 0;
    self->cell_y = 0;
    std::memset(self->unk0e, 0, sizeof(self->unk0e));
    return 0;
}

S3RE_HOOK(0x00560dd0, CCentrumCheckAgent_Init, decltype(&CCentrumCheckAgent_Init), Original_CCentrumCheckAgent_Init,
          CCentrumCheckAgent_Init);

// Purpose: Sets up the agent that checks the computer player's
// centre (kind 10; "Centrum", probably its castle).
std::uint32_t __fastcall CCentrumCheckAgent_Init(s3re::game::ai::CentrumCheckAgent* self, void* /*edx*/) {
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
ExpandEmpireAgent::ExpandEmpireAgent() {
    S3RE_ORIGINAL_VTABLE(this, kGlobalExpandEmpireAgent);
    S3RE_CALL(kExpandEmpireAgentInit, GLOBAL_EXPAND_EMPIRE_AGENT_Init)(this, nullptr);
}
ComputerPlayerAgent::ComputerPlayerAgent() {
    S3RE_ORIGINAL_VTABLE(this, kComputerPlayerAgent);
    S3RE_CALL(kComputerPlayerAgentInit, COMPUTER_PLAYER_AGENT_Init)(this, nullptr);
}
MapWorkerAgent::MapWorkerAgent() {
    S3RE_ORIGINAL_VTABLE(this, kMapWorkerAgent);
    S3RE_CALL(kMapWorkerAgentInit, T_MAP_WORKER_AGENT_Init)(this, nullptr);
}
AttackAgent::AttackAgent() {
    S3RE_ORIGINAL_VTABLE(this, kAttackAgent);
    S3RE_CALL(kAttackAgentInit, T_ATTACK_AGENT_Init)(this, nullptr);
}
EconomyAgent::EconomyAgent() {
    S3RE_ORIGINAL_VTABLE(this, kEconomyAgent);
    S3RE_CALL(kEconomyAgentInit, T_ECONOMY_AGENT_Init)(this, nullptr);
}
SafetyAgent::SafetyAgent() {
    S3RE_ORIGINAL_VTABLE(this, kSafetyAgent);
    S3RE_CALL(kSafetyAgentInit, T_SAFETY_AGENT_Init)(this, nullptr);
}
CentrumCheckAgent::CentrumCheckAgent() {
    S3RE_ORIGINAL_VTABLE(this, kCentrumCheckAgent);
    S3RE_CALL(kCentrumCheckAgentInit, CCentrumCheckAgent_Init)(this, nullptr);
}

// ---------------------------------------------------------------- helpers

using ThisArgFn = decltype(&std_multimap_end_580220);
S3RE_HOOK(0x00580220, std_multimap_end_580220, ThisArgFn, Original_std_multimap_end_580220,
          std_multimap_end_580220);

// Purpose: end() of the computer player's build-order tree (an iterator at
// its head node, returned through a pointer; inlined container code).
std::uint32_t* __fastcall std_multimap_end_580220(const TreeHeader* self, void* /*edx*/, std::uint32_t* out) {
    *out = self->head;
    return out;
}

S3RE_HOOK(0x00580230, std_multimap_empty_580230, decltype(&std_multimap_empty_580230), Original_std_multimap_empty_580230,
          std_multimap_empty_580230);

// Purpose: Whether the build-order tree is empty (inlined container code).
std::uint32_t __fastcall std_multimap_empty_580230(const TreeHeader* self, void* /*edx*/) {
    return self->count == 0 ? 1 : 0;
}

using PairFn = decltype(&AI_Pair5_Construct);
S3RE_HOOK(0x0059c5a0, AI_Pair5_Construct, PairFn, Original_AI_Pair5_Construct, AI_Pair5_Construct);

// Purpose: Constructs a tree insertion's result, std::pair<iterator, bool>
// (container code; used by 0x59c330).
SiteTreeInsertResult* __fastcall AI_Pair5_Construct(SiteTreeInsertResult* self, void* /*edx*/, SiteTreeNode* const* where,
                                                    const std::uint8_t* inserted) {
    self->where = *where;
    self->inserted = *inserted;
    return self;
}

using CountFn = decltype(&AI_CountPlayersTakingPart);
S3RE_HOOK(0x00572370, AI_CountPlayersTakingPart, CountFn, Original_AI_CountPlayersTakingPart,
          AI_CountPlayersTakingPart);

// Purpose: How many players take part in the game (set up once for the
// computer players, 0x551b80).
std::uint32_t __cdecl AI_CountPlayersTakingPart() {
    const CGameData* world = g_aiWorld;
    std::uint32_t count = 0;
    for (std::size_t p = 0; p < kPlayers; ++p) {
        if (world->players[p].active != 0) {
            ++count;
        }
    }
    return count;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Objects are random 0x40-byte buffers; the player count runs on a world
// pair with g_aiWorld pointed at each side.

namespace {

struct AgentFunctions {
    ThisFn constructors[7];
    ThisArgFn begin;
    ThisFn empty;
    PairFn pair;
    CountFn count;
};

AgentFunctions OriginalAgents() {
    return {{test::AnyFunction(Original_GLOBAL_EXPAND_EMPIRE_AGENT_Init), test::AnyFunction(Original_COMPUTER_PLAYER_AGENT_Init),
             test::AnyFunction(Original_T_MAP_WORKER_AGENT_Init), test::AnyFunction(Original_T_ATTACK_AGENT_Init),
             test::AnyFunction(Original_T_ECONOMY_AGENT_Init), test::AnyFunction(Original_T_SAFETY_AGENT_Init),
             test::AnyFunction(Original_CCentrumCheckAgent_Init)},
            Original_std_multimap_end_580220,
            test::AnyFunction(Original_std_multimap_empty_580230),
            Original_AI_Pair5_Construct,
            Original_AI_CountPlayersTakingPart};
}

AgentFunctions OurAgents() {
    return {{test::AnyFunction(&GLOBAL_EXPAND_EMPIRE_AGENT_Init), test::AnyFunction(&COMPUTER_PLAYER_AGENT_Init), test::AnyFunction(&T_MAP_WORKER_AGENT_Init),
             test::AnyFunction(&T_ATTACK_AGENT_Init), test::AnyFunction(&T_ECONOMY_AGENT_Init), test::AnyFunction(&T_SAFETY_AGENT_Init),
             test::AnyFunction(&CCentrumCheckAgent_Init)},
            &std_multimap_end_580220,
            test::AnyFunction(&std_multimap_empty_580230),
            &AI_Pair5_Construct,
            &AI_CountPlayersTakingPart};
}

constexpr std::size_t kObjectBytes = 0x40;
constexpr std::size_t kWorldBytes = offsetof(CGameData, players) + sizeof(CGameData::players);

void CompareAgents(test::Context& ctx, const AgentFunctions& candidate, int cases) {
    const AgentFunctions original = OriginalAgents();
    test::WorldPair worlds(ctx, kWorldBytes);
    CGameData* const savedWorld = g_aiWorld;
    std::vector<std::uint8_t> a(kObjectBytes), b(kObjectBytes);
    for (int i = 0; i < cases && ctx.failures() == 0; ++i) {
        const int op = static_cast<int>(ctx.rng().Below(11));
        ctx.rng().Fill(a.data(), a.size());
        if (ctx.rng().Chance(1, 3)) {
            reinterpret_cast<TreeHeader*>(a.data())->count = 0;
        }
        b = a;
        std::uint32_t ra = 0, rb = 0;
        if (op < 7) {
            // EAX is not used by the factory.
            original.constructors[op](a.data(), nullptr);
            candidate.constructors[op](b.data(), nullptr);
        } else if (op == 7) {
            ra = reinterpret_cast<std::uint32_t>(original.begin(reinterpret_cast<const TreeHeader*>(a.data()), nullptr, reinterpret_cast<std::uint32_t*>(a.data() + 0x21))) -
                 reinterpret_cast<std::uint32_t>(a.data());
            rb = reinterpret_cast<std::uint32_t>(candidate.begin(reinterpret_cast<const TreeHeader*>(b.data()), nullptr, reinterpret_cast<std::uint32_t*>(b.data() + 0x21))) -
                 reinterpret_cast<std::uint32_t>(b.data());
        } else if (op == 8) {
            ra = original.empty(a.data(), nullptr);
            rb = candidate.empty(b.data(), nullptr);
        } else if (op == 9) {
            const auto construct = [](PairFn pair, std::uint8_t* bytes) {
                SiteTreeInsertResult* made = pair(test::AnyPointer(bytes), nullptr, test::AnyPointer(bytes + 0x13), bytes + 0x31);
                return static_cast<std::uint32_t>(reinterpret_cast<std::uint8_t*>(made) - bytes);
            };
            ra = construct(original.pair, a.data());
            rb = construct(candidate.pair, b.data());
        } else {
            for (std::size_t p = 0; p < kPlayers; ++p) {
                const std::int32_t active = ctx.rng().Chance(1, 2) ? 0 : static_cast<std::int32_t>(ctx.rng().Next32());
                worlds.Both([&](CGameData* w) { w->players[p].active = active; });
            }
            g_aiWorld = worlds.original();
            ra = original.count();
            g_aiWorld = worlds.ours();
            rb = candidate.count();
            g_aiWorld = savedWorld;
        }
        bool same = S3RE_EXPECT_EQ(ra, rb);
        same &= S3RE_EXPECT_MEM_EQ(a.data(), b.data(), a.size());
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d, op %d", i, op);
        }
    }
    g_aiWorld = savedWorld;
}

std::uint32_t __fastcall WrongCentrumCheck(ai::CentrumCheckAgent* self, void* /*edx*/) {
    // Wrong: the initial value goes into the second word.
    CCentrumCheckAgent_Init(self, nullptr);
    self->run_count = 0;
    self->unk0a = kCentrumCheckInitial;
    return 0;
}

std::uint32_t __fastcall WrongEconomy(EconomyAgent* self, void* /*edx*/) {
    // Wrong: clears from +8 like the other agents.
    SetKind(self, AgentKind::Economy);
    std::memset(&self->race, 0, 7 * 4);
    return 0;
}

std::uint32_t __cdecl WrongCount() {
    // Wrong: counts only players with active == 1.
    std::uint32_t count = 0;
    for (std::size_t p = 0; p < kPlayers; ++p) {
        count += g_aiWorld.get()->players[p].active == 1 ? 1 : 0;
    }
    return count;
}

}  // namespace

S3RE_TEST(AiAgents_MatchOriginal) {
    CompareAgents(ctx, OurAgents(), 20000);
}

S3RE_TEST(AiAgents_ComparisonDetectsWrongImplementation) {
    const auto probe = [&](auto change) {
        test::Context quiet(ctx.name(), 1, /*quiet=*/true);
        AgentFunctions wrong = OurAgents();
        change(wrong);
        CompareAgents(quiet, wrong, 5000);
        S3RE_EXPECT(quiet.failures() > 0);
    };
    probe([](AgentFunctions& f) { f.constructors[6] = test::AnyFunction(&WrongCentrumCheck); });
    probe([](AgentFunctions& f) { f.constructors[4] = test::AnyFunction(&WrongEconomy); });
    probe([](AgentFunctions& f) { f.count = &WrongCount; });
    probe([](AgentFunctions& f) { f.constructors[3] = f.constructors[0]; });
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
