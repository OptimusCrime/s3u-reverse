// The player behind a row of the game launch dialog's player list
// (Dirk\netdialogs.cpp; netdialogs-r17).
//
// Menus::priv::CGameLaunchDialog::PlayerIdForRow (0x004916d0): (row)
//   ret 4 -> player id or -1, thiscall (`this` unused). The list shows, per
//   team of g_gameSettings, a team row followed by one row per player. A
//   local WCValSortedVector<int> (WCValVector<int>(10, 5) 0x4376b0, then
//   the sorted vector's vtable) takes each team's player ids in turn:
//   GameSettings::TeamAt 0x435680, CTeam::PlayerIds 0x4a07b0 into a
//   temporary, then (unless it is the local itself) resize(0) 0x437fe0 and
//   assign 0x463ab0; the temporary is destroyed with WCVectorBase<int>'s
//   vtable through ~WCBareVectorBase<int> 0x414590. With `first` the row
//   of the team's first player (0 for the first team): end = first +
//   length; row == end (the next team's row) -> -1; row < end -> the id at
//   index check 0x428ee0 (row - first); otherwise first = end + 1 and the
//   next team (GameSettings::TeamCount 0x435660 asked again each time,
//   signed). Both returning paths destroy the local like the temporary;
//   after the last team it is destroyed inline (WCBareVectorBase<int>'s
//   vtable, an empty call 0x59f200 and operator delete of its block when it
//   has one) and the result is -1. The comparisons of end and row are
//   unsigned.

#include "game/call.h"
#include "watcom/ptr_vector.h"
#include "game/globals.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"
#include "watcom/error_hook.h"

#if S3RE_WITH_TESTS
#include <windows.h>
#endif

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
// watcom/vector_copies.cpp
std::uint32_t __fastcall DwordVector_Assign(VectorBase* self, void*, const VectorBase* from);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/framework_small.cpp
watcom::IntVector* __fastcall WCIntVector_Construct(watcom::IntVector* self, void*, std::uint32_t capacity, std::uint32_t b);
std::uint32_t __fastcall WCIntVector_Destroy(watcom::VectorBase* self, void*);
// ui/game_settings_access.cpp
// ui/game_settings_counts.cpp
CTeam* __fastcall GameSettings_TeamAt(GameSettings* self, void*, std::int32_t index);
// ui/game_teams.cpp
watcom::WCValSortedVector<int>* __fastcall CTeam_PlayerIds(const CTeam* self, void*,
                                                          watcom::WCValSortedVector<int>* result);

namespace {

constexpr std::uintptr_t kTeamCount = 0x00435660;           // GameSettings::TeamCount (ours)
constexpr std::uintptr_t kTeamAt = 0x00435680;              // GameSettings::TeamAt (ours)
constexpr std::uintptr_t kPlayerIds = 0x004a07b0;           // Dirk::CTeam::PlayerIds (ours)
constexpr std::int32_t kNoPlayer = -1;

}  // namespace

// Purpose: Finds the player shown in a given row of the game launch
// dialog's player list (-1 for a team row), for the cell handlers that
// remove a player, close a slot or chat.
std::int32_t __fastcall CGameLaunchDialog_PlayerIdForRow(CGameLaunchDialog*, void*, std::uint32_t row) {
    GameSettings* settings = &g_gameSettings;
    watcom::WCValSortedVector<int> ids;
    std::uint32_t first = 0;
    for (std::int32_t team = 0;
         team < static_cast<std::int32_t>(settings->TeamCount()); ++team) {
        {
            const CTeam* const teamObject =
                S3RE_CALL(kTeamAt, GameSettings_TeamAt)(settings, nullptr, team);
            const watcom::ReturnedVector<watcom::WCValSortedVector<int>> teamIds(
                [&](watcom::WCValSortedVector<int>* result) {
                    return S3RE_CALL(kPlayerIds, CTeam_PlayerIds)(teamObject, nullptr, result);
                });
            watcom::AssignDwordsClamped(&ids, teamIds.get());
        }
        const std::uint32_t end = ids.length + first;
        if (end == row) {
            return kNoPlayer;
        }
        if (end > row) {
            return ids[ids.Plain()->Index(static_cast<std::int32_t>(row - first))];
        }
        first = end + 1;
    }
    return kNoPlayer;
}

using PlayerIdForRowFn = std::int32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t row);
S3RE_HOOK(0x004916d0, CGameLaunchDialog_PlayerIdForRow, decltype(&CGameLaunchDialog_PlayerIdForRow), Original_CGameLaunchDialog_PlayerIdForRow,
          CGameLaunchDialog_PlayerIdForRow);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the settings' and teams' functions are recording stubs working on
// fake data (a scenario of 0..5 teams with 0..6 player ids each; the list
// returned has a block from the game's heap, or none); the vector code runs.
// Recorded: each call with its arguments. Compared: the result and the call
// log.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kLocalTag = 0x57ac0000u;
constexpr int kMaxTeams = 5;
constexpr int kMaxIds = 6;

struct Scenario {
    std::int32_t teams = 0;
    std::uint32_t lengths[kMaxTeams] = {};
    std::int32_t ids[kMaxTeams][kMaxIds] = {};
    std::uint32_t teamObjects[kMaxTeams] = {};
};

Scenario g_scenario;
std::vector<std::uint32_t>* g_log = nullptr;

bool OnStack(std::uintptr_t value) {
    const NT_TIB* tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    return value >= reinterpret_cast<std::uintptr_t>(tib->StackLimit) &&
           value < reinterpret_cast<std::uintptr_t>(tib->StackBase);
}

std::uint32_t Tag(const watcom::VectorBase* value) { return OnStack(reinterpret_cast<std::uintptr_t>(value)) ? kLocalTag : reinterpret_cast<std::uintptr_t>(value); }

void Log(std::uint32_t callee, std::initializer_list<std::uint32_t> values) {
    g_log->push_back(callee);
    for (std::uint32_t v : values) {
        g_log->push_back(v);
    }
}

std::int32_t __fastcall TeamCountStub(GameSettings* self, void*) {
    Log(kTeamCount, {static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self))});
    return g_scenario.teams;
}

std::uintptr_t __fastcall TeamAtStub(GameSettings* self, void*, std::int32_t index) {
    Log(kTeamAt, {static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self)), static_cast<std::uint32_t>(index)});
    return reinterpret_cast<std::uintptr_t>(&g_scenario.teamObjects[index]);
}

watcom::VectorBase* __fastcall PlayerIdsStub(std::uintptr_t team, void*, watcom::VectorBase* result) {
    Log(kPlayerIds, {static_cast<std::uint32_t>(team), Tag(result)});
    const auto index = static_cast<int>((team - reinterpret_cast<std::uintptr_t>(g_scenario.teamObjects)) / 4);
    const std::uint32_t length = g_scenario.lengths[index];
    auto* const ids = watcom::VectorOf<watcom::WCValSortedVector<int>>(result);
    ::new (static_cast<void*>(ids)) watcom::WCValSortedVector<int>(length == 0 ? 0 : kMaxIds, 3);
    if (length != 0) {
        std::memcpy(ids->data, g_scenario.ids[index], length * sizeof(int));
    }
    ids->filled = static_cast<std::int32_t>(length);
    ids->length = length;
    return result;
}

void MakeScenario(test::Rng& r) {
    g_scenario = Scenario{};
    g_scenario.teams = r.Chance(1, 10) ? -static_cast<std::int32_t>(r.Below(3)) : static_cast<std::int32_t>(r.Below(kMaxTeams + 1));
    for (int t = 0; t < kMaxTeams; ++t) {
        g_scenario.lengths[t] = r.Below(kMaxIds + 1);
        for (int i = 0; i < kMaxIds; ++i) {
            g_scenario.ids[t][i] = static_cast<std::int32_t>(r.Next32());
        }
    }
}

struct Result {
    std::int32_t eax;
    std::vector<std::uint32_t> log;
};

void Compare(test::Context& ctx, PlayerIdForRowFn ours, int cases) {
    test::ScopedJump teamCount(kTeamCount, reinterpret_cast<const void*>(&TeamCountStub));
    test::ScopedJump teamAt(kTeamAt, reinterpret_cast<const void*>(&TeamAtStub));
    test::ScopedJump playerIds(kPlayerIds, reinterpret_cast<const void*>(&PlayerIdsStub));
    for (int i = 0; i < cases; ++i) {
        const std::uint64_t seed = ctx.rng().Next64();
        const std::uint32_t row = ctx.rng().Chance(1, 10) ? ctx.rng().Next32() : ctx.rng().Below(40);
        const std::uint32_t self = ctx.rng().Next32();
        auto run = [&](PlayerIdForRowFn fn) {
            test::Rng r(seed);
            MakeScenario(r);
            Result result;
            g_log = &result.log;
            result.eax = fn(self, nullptr, row);
            g_log = nullptr;
            return result;
        };
        const Result a = run(reinterpret_cast<PlayerIdForRowFn>(Original_CGameLaunchDialog_PlayerIdForRow));
        const Result b = run(ours);
        if (!S3RE_EXPECT_EQ(a.eax, b.eax) || !S3RE_EXPECT_EQ(a.log.size(), b.log.size()) ||
            !S3RE_EXPECT(a.log == b.log)) {
            ctx.Fail(__FILE__, __LINE__, "  PlayerIdForRow case %d (row %u)", i, row);
            return;
        }
    }
}

// Wrong: a team row counted as the team's first player.
std::int32_t __fastcall WrongPlayerIdForRow(std::uintptr_t self, void*, std::uint32_t row) {
    const std::int32_t id = CGameLaunchDialog_PlayerIdForRow(reinterpret_cast<CGameLaunchDialog*>(self), nullptr, row);
    return id == kNoPlayer && row != 0 ? CGameLaunchDialog_PlayerIdForRow(reinterpret_cast<CGameLaunchDialog*>(self), nullptr, row + 1) : id;
}

}  // namespace

S3RE_TEST(GameLaunchPlayerRow_MatchOriginal) {
    Compare(ctx, reinterpret_cast<PlayerIdForRowFn>(&CGameLaunchDialog_PlayerIdForRow), 2000);
}

S3RE_TEST(GameLaunchPlayerRow_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongPlayerIdForRow, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
