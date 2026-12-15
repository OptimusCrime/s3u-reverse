// Menus::priv::CGameSetupDialog::UpdateGameTypeOptions (0x004887d0;
// Dirk\netdialogs.cpp, wip/r19-part5). thiscall, no arguments; EAX is not
// used by the callers (ours leaves 0).
//
// Remembers the three game type flags (+0x31c4, +0x31c5, +0x31e2), probes
// setup kind 2 / index 4 (+0x31b8 = 2, +0x31bc = 4, ApplyTeamSetup
// 0x48a150) and decides from the result which of three options are
// possible (A, B, C, all true at first):
//   +0x31e2 set: A = B = false; +0x31c4 set: C = false;
//   team count +0x31c8 != 2: all false; otherwise, with P the players per
//   team vector (+0x31e8) and Q the computers per team vector (+0x3204),
//   all false when P[0] != P[1] (operator[] 0x428ee0; P[0]'s address taken
//   before P[1]'s index check), Q[0] != 0 or Q[1] != 0; A false when
//   P[0] > 1 or P[1] > 1; B false when P[1] < 2 (signed).
// Then, for the remembered flags: +0x31c4 was set: without +0x31c5, A sets
// +0x31c4; with it, B sets +0x31c4 and +0x31c5. +0x31e2 was set and C:
// sets +0x31e2. (So the flags are set again only where still possible;
// clearing them is ApplyTeamSetup's.)
// The index checks from Q[1] on are inlined copies of the vectors'
// operator[] (watcom::CheckedIndex): Q[1] and P[0] grow an empty vector
// with resize 0x437fe0, the two P[1] with 0x429a00.

#include "game/call.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
std::uint32_t __fastcall PtrVector_Index(PtrVector* self, void*, std::int32_t index);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/game_setup_apply_teams.cpp
std::uint32_t __fastcall CGameSetupDialog_ApplyTeamSetup(std::uintptr_t self, void*);

namespace {

constexpr std::uintptr_t kApplyTeamSetup = 0x0048a150;  // CGameSetupDialog::ApplyTeamSetup (original)
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;      // watcom::PtrVector::IndexCheck (ours)

constexpr std::size_t kSetupKind = 0x31b8;
constexpr std::size_t kSetupIndex = 0x31bc;
constexpr std::size_t kFlagLadder = 0x31c4;      // probably the ladder / team game flags
constexpr std::size_t kFlagLadderTeams = 0x31c5;
constexpr std::size_t kTeamCount = 0x31c8;
constexpr std::size_t kFlagCoop = 0x31e2;
constexpr std::size_t kPlayersPerTeam = 0x31e8;
constexpr std::size_t kComputersPerTeam = 0x3204;
constexpr std::uint32_t kProbeKind = 2;
constexpr std::uint32_t kProbeIndex = 4;
constexpr std::int32_t kTwoTeams = 2;

std::uint8_t& Byte(std::uintptr_t self, std::size_t offset) {
    return *reinterpret_cast<std::uint8_t*>(self + offset);  // raw-ok: the dialog's flags
}
std::uint32_t& Dword(std::uintptr_t self, std::size_t offset) {
    return *reinterpret_cast<std::uint32_t*>(self + offset);  // raw-ok: the dialog's fields
}


watcom::VectorBase* Vector(std::uintptr_t self, std::size_t offset) {
    return reinterpret_cast<watcom::VectorBase*>(self + offset);
}

// The entry address after the real operator[] check (0x428ee0).
const std::int32_t* EntryChecked(watcom::VectorBase* vector, std::int32_t index) {
    const std::uint32_t i = S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
        reinterpret_cast<watcom::PtrVector*>(reinterpret_cast<std::uintptr_t>(vector)), nullptr, index);
    return reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(vector->data + i * 4));
}

// The entry after an inlined check that grows with `resize`.
std::int32_t EntryInlined(watcom::VectorBase* vector, std::int32_t index, watcom::ResizeFn resize) {
    const std::uint32_t i = watcom::CheckedIndex(vector, index, [&] {
        return resize(reinterpret_cast<watcom::PtrVector*>(vector), nullptr, 1);
    });
    return *reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(vector->data + i * 4));
}

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_UpdateGameTypeOptions(std::uintptr_t self, void* edx);
using UpdateGameTypeOptionsFn = decltype(&CGameSetupDialog_UpdateGameTypeOptions);

S3RE_HOOK(0x004887d0, CGameSetupDialog_UpdateGameTypeOptions, UpdateGameTypeOptionsFn,
          Original_CGameSetupDialog_UpdateGameTypeOptions, CGameSetupDialog_UpdateGameTypeOptions);

// Purpose: Checks which game types the chosen map's team setup allows and
// sets the game type flags again where they are still possible.
std::uint32_t __fastcall CGameSetupDialog_UpdateGameTypeOptions(std::uintptr_t self, void*) {
    const bool hadTeams = Byte(self, kFlagLadderTeams) != 0;
    const bool hadLadder = Byte(self, kFlagLadder) != 0;
    const bool hadCoop = Byte(self, kFlagCoop) != 0;
    bool optionA = true;
    bool optionB = true;
    bool optionC = true;
    Dword(self, kSetupKind) = kProbeKind;
    Dword(self, kSetupIndex) = kProbeIndex;
    S3RE_CALL(kApplyTeamSetup, CGameSetupDialog_ApplyTeamSetup)(self, nullptr);
    if (Byte(self, kFlagCoop) != 0) {
        optionA = false;
        optionB = false;
    }
    if (Byte(self, kFlagLadder) != 0) {
        optionC = false;
    }
    if (static_cast<std::int32_t>(Dword(self, kTeamCount)) != kTwoTeams) {
        optionA = false;
        optionB = false;
        optionC = false;
    } else {
        watcom::VectorBase* players = Vector(self, kPlayersPerTeam);
        watcom::VectorBase* computers = Vector(self, kComputersPerTeam);
        const std::int32_t* first = EntryChecked(players, 0);
        const std::int32_t* second = EntryChecked(players, 1);
        if (*first != *second) {
            optionA = optionB = optionC = false;
        }
        if (*EntryChecked(computers, 0) != 0) {
            optionA = optionB = optionC = false;
        }
        if (EntryInlined(computers, 1, &watcom::PtrVector_ResizeClampLength) != 0) {
            optionA = optionB = optionC = false;
        }
        if (EntryInlined(players, 0, &watcom::PtrVector_ResizeClampLength) > 1) {
            optionA = false;
        }
        if (EntryInlined(players, 1, &watcom::PtrVector_Resize) > 1) {
            optionA = false;
        }
        if (EntryInlined(players, 1, &watcom::PtrVector_Resize) < 2) {
            optionB = false;
        }
    }
    // 0x488a5a
    if (hadLadder) {
        if (!hadTeams) {
            if (optionA) {
                Byte(self, kFlagLadder) = 1;
            }
        } else if (optionB) {
            Byte(self, kFlagLadder) = 1;
            Byte(self, kFlagLadderTeams) = 1;
        }
    }
    if (hadCoop && optionC) {
        Byte(self, kFlagCoop) = 1;
    }
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the dialog in the scene; ApplyTeamSetup a stub that
// randomizes the flags, the team count (mostly 2) and the two vectors
// (length 0..3, capacity 0 or more, small entries, sometimes equal);
// resize and the index check ours, on the fake heap; the vectors' slot 1
// the scene's recording vtable. Compared: the scene, heap and logs.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kBlocks = 0x3800;  // the vectors' blocks (0x40 each)

void PutVector(test::Rng& rng, std::size_t offset, std::size_t block) {
    scene::Put32(offset, scene::ThisVtableAddress());
    const std::uint32_t capacity = rng.Chance(1, 3) ? 0 : 1 + rng.Below(4);
    const bool noBlock = capacity == 0 && rng.Chance(1, 2);
    const std::uint32_t length = noBlock || rng.Chance(1, 4) ? 0 : rng.Below(capacity + 2);
    scene::Put32(offset + 8, noBlock ? 0 : scene::SceneAt(block));
    scene::Put32(offset + 0xc, capacity);
    scene::Put32(offset + 0x10, rng.Below(capacity + 1));
    scene::Put32(offset + 0x14, length);
    for (std::size_t i = 0; i < 16; ++i) {
        scene::Put32(block + 4 * i, rng.Chance(1, 2) ? rng.Below(4) : static_cast<std::uint32_t>(rng.Range(-2, 3)));
    }
}

std::uint32_t __fastcall ApplyTeamSetupStub(std::uintptr_t self, void*) {
    scene::Log({static_cast<std::uint32_t>(kApplyTeamSetup), scene::Norm(static_cast<std::uint32_t>(self)),
                Dword(self, kSetupKind), Dword(self, kSetupIndex)});
    test::Rng& rng = scene::Current().rng;
    if (rng.Chance(1, 3)) {
        Byte(self, kFlagLadder) = rng.Chance(1, 2) ? 0 : 1;
        Byte(self, kFlagLadderTeams) = rng.Chance(1, 2) ? 0 : 1;
        Byte(self, kFlagCoop) = rng.Chance(1, 2) ? 0 : 1;
    }
    Dword(self, kTeamCount) = rng.Chance(4, 5) ? 2 : rng.Below(5);
    return 0x11;
}

void Compare(test::Context& ctx, UpdateGameTypeOptionsFn ours, int cases) {
    test::ScopedJump apply(kApplyTeamSetup, reinterpret_cast<const void*>(&ApplyTeamSetupStub));
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        s[kThis + kFlagLadder] = fill.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(fill.Next32());
        s[kThis + kFlagLadderTeams] = fill.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(fill.Next32());
        s[kThis + kFlagCoop] = fill.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(fill.Next32());
        PutVector(fill, kThis + kPlayersPerTeam, kBlocks);
        PutVector(fill, kThis + kComputersPerTeam, kBlocks + 0x40);
        if (fill.Chance(1, 2)) {  // equal players per team, no computers
            const std::uint32_t players = 1 + fill.Below(3);
            scene::Put32(kBlocks, players);
            scene::Put32(kBlocks + 4, players);
            scene::Put32(kBlocks + 0x40, 0);
            scene::Put32(kBlocks + 0x44, 0);
        }
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        scene::RunOptions options;
        options.seed = fill.Next64();
        const auto setup = [] { scene::ThisSlot(4, 1); };
        const scene::Result a = scene::Run(initial, options, [&] {
            setup();
            Original_CGameSetupDialog_UpdateGameTypeOptions(self, nullptr);
            return 0u;
        });
        const scene::Result b = scene::Run(initial, options, [&] {
            setup();
            ours(self, nullptr);
            return 0u;
        });
        if (!scene::Same(ctx, a, b, 0xffffffffu, "UpdateGameTypeOptions", i)) {
            return;
        }
    }
}

// Wrong: option B also needs P[1] < 3.
std::uint32_t __fastcall WrongUpdate(std::uintptr_t self, void* edx) {
    const std::uint32_t result = CGameSetupDialog_UpdateGameTypeOptions(self, edx);
    auto* players = Vector(self, kPlayersPerTeam);
    if (Byte(self, kFlagLadderTeams) != 0 && players->length > 1 &&
        *reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(players->data + 4)) >= 3) {
        Byte(self, kFlagLadderTeams) = 0;
    }
    return result;
}

}  // namespace

S3RE_TEST(UpdateGameTypeOptions_MatchOriginal) {
    Compare(ctx, &CGameSetupDialog_UpdateGameTypeOptions, 3000);
}

S3RE_TEST(UpdateGameTypeOptions_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongUpdate, 1000);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
