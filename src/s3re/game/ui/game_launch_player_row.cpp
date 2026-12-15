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
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
std::uint32_t __fastcall PtrVector_Index(PtrVector* self, void*, std::int32_t index);
std::uint32_t __fastcall PtrVector_ResizeClampLength(PtrVector* self, void*, std::uint32_t n);
// watcom/vector_copies.cpp
std::uint32_t __fastcall DwordVector_Assign(VectorBase* self, void*, const VectorBase* from);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/framework_small.cpp
std::uint32_t __fastcall WCIntVector_Construct(void* self, void*, std::uint32_t capacity, std::uint32_t b);
std::uint32_t __fastcall WCIntVector_Destroy(void* self, void*);
// ui/game_settings_access.cpp
std::uint32_t __fastcall GameSettings_TeamCount(GameSettings* self, void*);
// ui/game_settings_counts.cpp
CTeam* __fastcall GameSettings_TeamAt(GameSettings* self, void*, std::int32_t index);
// ui/game_teams.cpp
watcom::VectorBase* __fastcall CTeam_PlayerIds(const CTeam* self, void*, watcom::VectorBase* result);

namespace {

using EmptyFn = void(__fastcall*)(watcom::VectorBase* self, void* edx);

constexpr std::uintptr_t kIntVectorConstruct = 0x004376b0;  // WCValVector<int>(capacity, grow) (ours)
constexpr std::uintptr_t kTeamCount = 0x00435660;           // GameSettings::TeamCount (ours)
constexpr std::uintptr_t kTeamAt = 0x00435680;              // GameSettings::TeamAt (ours)
constexpr std::uintptr_t kPlayerIds = 0x004a07b0;           // Dirk::CTeam::PlayerIds (ours)
constexpr std::uintptr_t kResize = 0x00437fe0;              // watcom::PtrVector::resize_437fe0 (ours)
constexpr std::uintptr_t kAssign = 0x00463ab0;              // DwordVector_Assign (ours)
constexpr std::uintptr_t kIntVectorDestroy = 0x00414590;    // ~WCBareVectorBase<int> (ours)
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;          // watcom::PtrVector::IndexCheck (ours)
constexpr std::uintptr_t kEmpty = 0x0059f200;               // NoOp (a lone ret)
constexpr std::uint32_t kLocalCapacity = 10;
constexpr std::uint32_t kLocalGrow = 5;
constexpr std::int32_t kNoPlayer = -1;

// 0x491756 / 0x4917d2 / 0x4917eb: a vector destroyed through
// ~WCBareVectorBase<int> with WCVectorBase<int>'s vtable.
void DestroyVector(watcom::VectorBase* vector) {
    vector->vtable = vtables::kWCVectorBase_int;
    S3RE_CALL(kIntVectorDestroy, WCIntVector_Destroy)(vector, nullptr);
}

}  // namespace

// Purpose: Finds the player shown in a given row of the game launch
// dialog's player list (-1 for a team row), for the cell handlers that
// remove a player, close a slot or chat.
std::int32_t __fastcall GameLaunchDialog_PlayerIdForRow(std::uintptr_t, void*, std::uint32_t row) {
    GameSettings* settings = &g_gameSettings;
    watcom::VectorBase ids;
    S3RE_CALL(kIntVectorConstruct, WCIntVector_Construct)(&ids, nullptr, kLocalCapacity, kLocalGrow);
    ids.vtable = vtables::kWCValSortedVector_int;
    std::uint32_t first = 0;
    for (std::int32_t team = 0;
         team < static_cast<std::int32_t>(S3RE_CALL(kTeamCount, GameSettings_TeamCount)(settings, nullptr)); ++team) {
        watcom::VectorBase teamIds;
        const std::uintptr_t teamObject =
            reinterpret_cast<std::uintptr_t>(S3RE_CALL(kTeamAt, GameSettings_TeamAt)(settings, nullptr, team));
        watcom::VectorBase* got =
            S3RE_CALL(kPlayerIds, CTeam_PlayerIds)(reinterpret_cast<const CTeam*>(teamObject), nullptr, &teamIds);
        if (&ids != got) {
            S3RE_CALL(kResize, watcom::PtrVector_ResizeClampLength)(reinterpret_cast<watcom::PtrVector*>(&ids), nullptr,
                                                                    0);
            S3RE_CALL(kAssign, watcom::DwordVector_Assign)(&ids, nullptr, got);
        }
        DestroyVector(&teamIds);
        const std::uint32_t end = ids.length + first;
        if (end == row) {
            DestroyVector(&ids);
            return kNoPlayer;
        }
        if (end > row) {
            const std::int32_t index = S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
                reinterpret_cast<watcom::PtrVector*>(&ids), nullptr, static_cast<std::int32_t>(row - first));
            const std::int32_t id = reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(ids.data))[index];
            DestroyVector(&ids);
            return id;
        }
        first = end + 1;
    }
    // 0x49178c: the local destroyed inline.
    ids.vtable = vtables::kWCBareVectorBase_int;
    if (ids.data != 0) {
        S3RE_CALL_AS(kEmpty, NoOp, EmptyFn)(&ids, nullptr);
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(ids.data)));
    }
    return kNoPlayer;
}

using PlayerIdForRowFn = std::int32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t row);
S3RE_HOOK(0x004916d0, GameLaunchDialog_PlayerIdForRow, PlayerIdForRowFn, Original_GameLaunchDialog_PlayerIdForRow,
          GameLaunchDialog_PlayerIdForRow);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: every callee a recording stub working on fake data (a scenario of
// 0..5 teams with 0..6 player ids each, static blocks, so both runs see the
// same addresses). Recorded: each call with its arguments (pointers to
// locals as a tag, and the fields of the vectors passed). Compared: the
// result and the call log.
// ---------------------------------------------------------------------------

namespace {

constexpr std::uint32_t kLocalTag = 0x57ac0000u;
constexpr int kMaxTeams = 5;
constexpr int kMaxIds = 6;

struct Scenario {
    std::int32_t teams = 0;
    std::uint32_t lengths[kMaxTeams] = {};
    std::int32_t ids[kMaxTeams][kMaxIds] = {};
    std::int32_t localBlock[16] = {};
    std::uint32_t teamObjects[kMaxTeams] = {};
    bool returnLocal = false;  // PlayerIds returns the local (the self-assign check)
};

Scenario g_scenario;
std::vector<std::uint32_t>* g_log = nullptr;
std::uintptr_t g_local = 0;  // the local vector of the run (for returnLocal)

bool OnStack(std::uintptr_t value) {
    const NT_TIB* tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    return value >= reinterpret_cast<std::uintptr_t>(tib->StackLimit) &&
           value < reinterpret_cast<std::uintptr_t>(tib->StackBase);
}

std::uint32_t Tag(std::uintptr_t value) { return OnStack(value) ? kLocalTag : static_cast<std::uint32_t>(value); }

void Log(std::uint32_t callee, std::initializer_list<std::uint32_t> values) {
    g_log->push_back(callee);
    for (std::uint32_t v : values) {
        g_log->push_back(v);
    }
}

void LogVector(const watcom::VectorBase* v) {
    Log(0, {v->vtable, v->data, v->capacity, v->length, v->grow});
}

void* __fastcall ConstructStub(watcom::VectorBase* self, void*, std::uint32_t capacity, std::uint32_t grow) {
    Log(kIntVectorConstruct, {Tag(reinterpret_cast<std::uintptr_t>(self)), capacity, grow});
    g_local = reinterpret_cast<std::uintptr_t>(self);
    self->vtable = 0x11110000u;
    self->unk04 = 0;
    self->data = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_scenario.localBlock));
    self->capacity = capacity;
    self->filled = 0;
    self->length = 0;
    self->grow = grow;
    return self;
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
    Log(kPlayerIds, {static_cast<std::uint32_t>(team), Tag(reinterpret_cast<std::uintptr_t>(result))});
    const auto index = static_cast<int>((team - reinterpret_cast<std::uintptr_t>(g_scenario.teamObjects)) / 4);
    result->vtable = 0x22220000u;
    result->data = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_scenario.ids[index]));
    result->capacity = kMaxIds;
    result->length = g_scenario.lengths[index];
    result->grow = 3;
    if (g_scenario.returnLocal && index == 0) {
        return reinterpret_cast<watcom::VectorBase*>(g_local);
    }
    return result;
}

std::uint32_t __fastcall ResizeStub(watcom::VectorBase* self, void*, std::uint32_t length) {
    Log(kResize, {Tag(reinterpret_cast<std::uintptr_t>(self)), length});
    LogVector(self);
    self->length = 0;
    return 1;
}

watcom::VectorBase* __fastcall AssignStub(watcom::VectorBase* self, void*, const watcom::VectorBase* from) {
    Log(kAssign, {Tag(reinterpret_cast<std::uintptr_t>(self)), Tag(reinterpret_cast<std::uintptr_t>(from))});
    LogVector(from);
    // The local's block takes the copied ids.
    std::memcpy(g_scenario.localBlock, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(from->data)),
                from->length * 4);
    self->length = from->length;
    return self;
}

void __fastcall DestroyStub(watcom::VectorBase* self, void*) {
    Log(kIntVectorDestroy, {Tag(reinterpret_cast<std::uintptr_t>(self))});
    LogVector(self);
}

std::int32_t __fastcall IndexCheckStub(watcom::VectorBase* self, void*, std::int32_t index) {
    Log(kIndexCheck, {Tag(reinterpret_cast<std::uintptr_t>(self)), static_cast<std::uint32_t>(index)});
    LogVector(self);
    const auto length = static_cast<std::int32_t>(self->length);
    if (index >= 0 && index < length) {
        return index;
    }
    return length == 0 || index < 0 ? 0 : length - 1;
}

void __cdecl DeleteStub(void* block) {
    Log(msvc6::kOperatorDelete, {static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(block))});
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
    for (std::int32_t& v : g_scenario.localBlock) {
        v = static_cast<std::int32_t>(r.Next32());
    }
    g_scenario.returnLocal = r.Chance(1, 8);
}

struct Result {
    std::int32_t eax;
    std::vector<std::uint32_t> log;
};

void Compare(test::Context& ctx, PlayerIdForRowFn ours, int cases) {
    test::ScopedJump construct(kIntVectorConstruct, reinterpret_cast<const void*>(&ConstructStub));
    test::ScopedJump teamCount(kTeamCount, reinterpret_cast<const void*>(&TeamCountStub));
    test::ScopedJump teamAt(kTeamAt, reinterpret_cast<const void*>(&TeamAtStub));
    test::ScopedJump playerIds(kPlayerIds, reinterpret_cast<const void*>(&PlayerIdsStub));
    test::ScopedJump resize(kResize, reinterpret_cast<const void*>(&ResizeStub));
    test::ScopedJump assign(kAssign, reinterpret_cast<const void*>(&AssignStub));
    test::ScopedJump destroy(kIntVectorDestroy, reinterpret_cast<const void*>(&DestroyStub));
    test::ScopedJump indexCheck(kIndexCheck, reinterpret_cast<const void*>(&IndexCheckStub));
    test::ScopedJump release(msvc6::kOperatorDelete, reinterpret_cast<const void*>(&DeleteStub));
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
        const Result a = run(Original_GameLaunchDialog_PlayerIdForRow);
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
    const std::int32_t id = GameLaunchDialog_PlayerIdForRow(self, nullptr, row);
    return id == kNoPlayer && row != 0 ? GameLaunchDialog_PlayerIdForRow(self, nullptr, row + 1) : id;
}

}  // namespace

S3RE_TEST(GameLaunchPlayerRow_MatchOriginal) {
    Compare(ctx, &GameLaunchDialog_PlayerIdForRow, 2000);
}

S3RE_TEST(GameLaunchPlayerRow_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongPlayerIdForRow, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
