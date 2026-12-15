// Menus::priv::CGameSetupDialog::ApplyTeamSetup (0x0048a150;
// Dirk\netdialogs.cpp, r20-part4). thiscall (), no arguments; EAX left over
// (ours 0; the callers ignore it).
//
// The team settings of the game setup dialog: the team setup +0x31b8
// (0 from the map / free, 1 "teams", 2 the fixed setups) and its variant
// +0x31bc; two Watcom pointer vectors of per-team values, A +0x31e8 (the
// team sizes or kinds) and B +0x3204 (0 per team), the team count
// +0x31c8, +0x31d0 / +0x31d4 (A[0] / B[0]), flags +0x31b4..+0x31b7,
// +0x31c4, +0x31c5, +0x31e2; the map file +0x32c8 and its owner +0x31b0.
//
//   setup 0 with a map: +0x31b5/+0x31b6 = 1/1 when +0x31b4 is set, else
//     0/+0x31b7; +0x31c4/+0x31c5/+0x31e2 = 0; the map's party setup
//     (CMapFile::ReadPartySetup 0x4a67c0 on +0x31b0: (variant, &A, &B,
//     &+0x31b6)); the team count = A's length; +0x31d0 = A[0], +0x31d4 =
//     B[0] (PtrVector::IndexCheck 0x428ee0);
//   otherwise +0x31b5 = +0x31b6 = 0, +0x31d4 = 0 and, by setup/variant:
//     0 (no map) or 1/0: +0x31d0 = 1, two teams: A = {1, 1}, B = {0, 0};
//       +0x31c4 = 1 unless +0x31b7 is set;
//     1/3: +0x31d0 = 1, one team: A = {1}, B = {0};
//     1/1..: +0x31d0 = 1, the team count (0 -> 2) times A += 1, B += 0;
//     2/0: +0x31d0 = 2, A = {2, 2}; 2/1: 3, A = {3, 3}; 2/2: 4, A = {4, 4}
//       (two teams, B = {0, 0});
//     2/3: +0x31d0 = 2, three teams: A = {2, 2, 2}; B emptied inline (its
//       block freed, filled = min(0, length)), then {0, 0, 0} (insertAt
//       0x428d10, then two inlined appends);
//     other: nothing more;
//     (each A / B rebuilt by resize(0) 0x429a00, length 0, insertAt
//     0x428d10 at 0 and at the length);
//   +0x31c4 (unless set above), +0x31c5, +0x31e2 = 0;
//   when +0x31b7 is set: B[0] = A[0] - 1 when A[0] >= 1 (A[0] read through
//     two index checks), else 0; then B[i] = A[i] for i = 1 .. B's length
//     - 1 (the index checks inlined; they behave as 0x428ee0).

#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "watcom/vector_base.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "hooks.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
std::uint32_t __fastcall PtrVector_Index(PtrVector* self, void*, std::int32_t index);
std::uint32_t __fastcall PtrVector_Resize(PtrVector* self, void*, std::uint32_t n);
// watcom/vector_insert.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, std::uint32_t value);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// fileformats/map_party_setup.cpp
std::uint32_t __fastcall CMapFile_ReadPartySetup(game::fileformats::CMapFile* self, void*, std::uint32_t subIndex,
                                                 watcom::VectorBase* parties, watcom::VectorBase* computers,
                                                 std::uint8_t* hasComputer);

namespace {

using namespace ui::dialog;
using watcom::PtrVector;

constexpr std::uintptr_t kReadPartySetup = 0x004a67c0;  // Dirk::CMapFile::ReadPartySetup
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;      // watcom::PtrVector::IndexCheck
constexpr std::uintptr_t kResize = 0x00429a00;          // watcom::PtrVector::resize
constexpr std::uintptr_t kInsertAt = 0x00428d10;        // watcom::PtrVector::insertAt

constexpr std::size_t kMapOwner = 0x31b0;
constexpr std::size_t kMapTeamsLocked = 0x31b4;
constexpr std::size_t kFlagB5 = 0x31b5;
constexpr std::size_t kFlagB6 = 0x31b6;
constexpr std::size_t kTeamFlag = 0x31b7;
constexpr std::size_t kTeamSetup = 0x31b8;
constexpr std::size_t kTeamVariant = 0x31bc;
constexpr std::size_t kFlagC4 = 0x31c4;
constexpr std::size_t kFlagC5 = 0x31c5;
constexpr std::size_t kTeamCount = 0x31c8;
constexpr std::size_t kFirstA = 0x31d0;
constexpr std::size_t kFirstB = 0x31d4;
constexpr std::size_t kFlagE2 = 0x31e2;
constexpr std::size_t kVectorA = 0x31e8;
constexpr std::size_t kVectorB = 0x3204;
constexpr std::size_t kMapFile = 0x32c8;

constexpr std::uint32_t kSetupFree = 0;
constexpr std::uint32_t kSetupTeams = 1;
constexpr std::uint32_t kSetupFixed = 2;

PtrVector* Vector(std::uintptr_t self, std::size_t offset) { return reinterpret_cast<PtrVector*>(self + offset); }

std::uint32_t At(PtrVector* v, std::int32_t index) {
    const std::uint32_t i = CallThis(S3RE_CALL(kIndexCheck, watcom::PtrVector_Index), v, index);
    return v->data[i];
}

// resize(0) and length 0.
void Reset(PtrVector* v) {
    CallThis(S3RE_CALL(kResize, watcom::PtrVector_Resize), v, 0u);
    v->length = 0;
}

void Insert(PtrVector* v, std::uint32_t index, std::uint32_t value) {
    std::uint32_t local = value;
    CallThis(S3RE_CALL(kInsertAt, watcom::WordVectorInsertAt), v, index, &local);
}

void Append(PtrVector* v, std::uint32_t value) { Insert(v, v->length, value); }

// The fixed setups' rebuild: A = `count` times `kind`, B = `count` zeros.
void Rebuild(std::uintptr_t self, std::uint32_t kind, std::uint32_t count) {
    Byte(self, kFlagB5) = 0;
    Byte(self, kFlagB6) = 0;
    Field(self, kFirstA) = kind;
    Field(self, kFirstB) = 0;
    Field(self, kTeamCount) = count;
    PtrVector* a = Vector(self, kVectorA);
    PtrVector* b = Vector(self, kVectorB);
    Reset(a);
    Insert(a, 0, kind);
    Append(a, kind);
    Reset(b);
    Insert(b, 0, 0);
    Append(b, 0);
}

// 0x48a6b9: B emptied inline (no resize call).
void EmptyInline(PtrVector* v) {
    const std::int32_t filled = v->filled >= 0 ? 0 : v->filled;
    CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete), v->data);
    v->filled = filled;
    v->data = nullptr;
    v->capacity = 0;
    v->length = 0;
}

// The map's or the chosen setup's teams; false when +0x31c4 is already set
// (the 0x48a834 exit).
bool SetUpTeams(std::uintptr_t self, bool& fromMap) {
    const std::uint32_t setup = Field(self, kTeamSetup);
    const std::uint32_t variant = Field(self, kTeamVariant);
    PtrVector* a = Vector(self, kVectorA);
    PtrVector* b = Vector(self, kVectorB);
    if (setup == kSetupFree && Field(self, kMapFile) != 0) {
        // 0x48a175: the map's party setup.
        if (Byte(self, kMapTeamsLocked) == 0) {
            Byte(self, kFlagB5) = 0;
            Byte(self, kFlagB6) = Byte(self, kTeamFlag);
        } else {
            Byte(self, kFlagB5) = 1;
            Byte(self, kFlagB6) = 1;
        }
        Byte(self, kFlagC4) = 0;
        Byte(self, kFlagC5) = 0;
        Byte(self, kFlagE2) = 0;
        CallThis(S3RE_CALL(kReadPartySetup, CMapFile_ReadPartySetup), Field(self, kMapOwner), variant, a, b,
                 self + kFlagB6);
        Field(self, kTeamCount) = a->length;
        Field(self, kFirstA) = At(a, 0);
        Field(self, kFirstB) = At(b, 0);
        fromMap = true;
        return true;
    }
    if (setup == kSetupFree || (setup == kSetupTeams && variant == 0)) {
        // 0x48a241: two free teams.
        Rebuild(self, 1, 2);
        if (Byte(self, kTeamFlag) == 0) {
            Byte(self, kFlagC4) = 1;
            return false;
        }
        return true;
    }
    if (setup == kSetupTeams && variant == 3) {
        // 0x48a2fc: one team.
        Byte(self, kFlagB5) = 0;
        Byte(self, kFlagB6) = 0;
        Field(self, kFirstA) = 1;
        Field(self, kFirstB) = 0;
        Field(self, kTeamCount) = 1;
        Reset(a);
        Reset(b);
        Append(a, 1);
        Append(b, 0);
        return true;
    }
    if (setup == kSetupTeams && static_cast<std::int32_t>(variant) >= 1) {
        // 0x48a381: as many teams as set (2 when none).
        Byte(self, kFlagB5) = 0;
        Byte(self, kFlagB6) = 0;
        Field(self, kFirstA) = 1;
        Field(self, kFirstB) = 0;
        Reset(a);
        Reset(b);
        if (Field(self, kTeamCount) == 0) {
            Field(self, kTeamCount) = 2;
        }
        for (std::int32_t i = 0; i < static_cast<std::int32_t>(Field(self, kTeamCount)); ++i) {
            Append(a, 1);
            Append(b, 0);
        }
        return true;
    }
    if (setup == kSetupFixed && variant <= 2) {
        // 0x48a442 / 0x48a4ea / 0x48a59a: two teams of kind 2, 3, 4.
        Rebuild(self, 2 + variant, 2);
        return true;
    }
    if (setup == kSetupFixed && variant == 3) {
        // 0x48a64b: three teams of kind 2.
        Byte(self, kFlagB5) = 0;
        Byte(self, kFlagB6) = 0;
        Field(self, kFirstA) = 2;
        Field(self, kFirstB) = 0;
        Field(self, kTeamCount) = 3;
        Reset(a);
        Insert(a, 0, 2);
        Append(a, 2);
        Append(a, 2);
        EmptyInline(b);
        Insert(b, 0, 0);
        Append(b, 0);
        Append(b, 0);
        return true;
    }
    // 0x48a822
    Byte(self, kFlagB5) = 0;
    Byte(self, kFlagB6) = 0;
    return true;
}

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_ApplyTeamSetup(std::uintptr_t self, void* edx);
using ApplyTeamsFn = decltype(&CGameSetupDialog_ApplyTeamSetup);

S3RE_HOOK(0x0048a150, CGameSetupDialog_ApplyTeamSetup, ApplyTeamsFn, Original_CGameSetupDialog_ApplyTeamSetup,
          CGameSetupDialog_ApplyTeamSetup);

// Purpose: Turns the chosen team setup of the game setup dialog (from the
// map, free, or one of the fixed setups) into the per-team lists the
// dialog shows and the game starts with.
std::uint32_t __fastcall CGameSetupDialog_ApplyTeamSetup(std::uintptr_t self, void*) {
    bool fromMap = false;
    const bool clearC4 = SetUpTeams(self, fromMap);
    if (!fromMap) {
        if (clearC4) {
            Byte(self, kFlagC4) = 0;
        }
        Byte(self, kFlagC5) = 0;
        Byte(self, kFlagE2) = 0;
    }
    // 0x48a840
    if (Byte(self, kTeamFlag) == 0) {
        return 0;
    }
    PtrVector* a = Vector(self, kVectorA);
    PtrVector* b = Vector(self, kVectorB);
    std::uint32_t first = 0;
    if (static_cast<std::int32_t>(watcom::PtrVector_At(a, 0) - 1) >= 0) {
        first = watcom::PtrVector_At(a, 0) - 1;
    }
    const std::uint32_t firstIndex = watcom::PtrVector_Index(b, nullptr, 0);  // may reallocate b->data
    b->data[firstIndex] = first;
    for (std::uint32_t i = 1; i < b->length; ++i) {
        const std::uint32_t ia = watcom::PtrVector_Index(a, nullptr, static_cast<std::int32_t>(i));
        const std::uint32_t ib = watcom::PtrVector_Index(b, nullptr, static_cast<std::int32_t>(i));
        b->data[ib] = a->data[ia];
    }
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog's team
// fields and the two vectors in the scene (their blocks in the scene or
// empty; lengths, capacities, steps at random; the vtable the scene's fake
// one, slot 1 recording the "length changed" call); ReadPartySetup a
// recording stub; the vector functions run for real on the fake heap, some
// allocations failing.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;  // the fields from +0x31b0 to +0x32cc: scene 0x32b0..0x33cc
constexpr std::size_t kBlockA = 0x3600;
constexpr std::size_t kBlockB = 0x3700;

// A "negative" length only for A (B's length bounds the final copy loop).
void PutVector(test::Rng& fill, std::size_t at, std::size_t block, bool oddLength) {
    scene::Put32(at, scene::ThisVtableAddress());
    const std::uint32_t capacity = fill.Below(6);
    scene::Put32(at + 8, scene::SceneAt(block));
    scene::Put32(at + 0xc, capacity);
    scene::Put32(at + 0x10, fill.Chance(1, 8) ? fill.Next32() : fill.Below(capacity + 1));
    scene::Put32(at + 0x14, oddLength && fill.Chance(1, 10) ? 0x80000000u + fill.Below(4) : fill.Below(capacity + 1));
    scene::Put32(at + 0x18, fill.Below(4));
}

void Compare(test::Context& ctx, ApplyTeamsFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kReadPartySetup, 4>();
    scene::ThisSlot(4, 1);
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        scene::Put32(kThis + kTeamSetup, fill.Below(4));
        scene::Put32(kThis + kTeamVariant, fill.Chance(1, 8) ? fill.Next32() : fill.Below(5));
        scene::Put32(kThis + kMapFile, fill.Chance(1, 2) ? 0 : fill.Next32() | 1);
        scene::Put32(kThis + kTeamCount, fill.Chance(1, 4) ? 0 : fill.Below(5) - 1);
        s[kThis + kMapTeamsLocked] = fill.Chance(1, 2) ? 0 : 1;
        s[kThis + kTeamFlag] = fill.Chance(1, 2) ? 0 : 1;
        PutVector(fill, kThis + kVectorA, kBlockA, true);
        PutVector(fill, kThis + kVectorB, kBlockB, false);
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 6) ? static_cast<int>(fill.Below(4)) : -1;
        const scene::Result a =
            dt::RunCase(initial, options, -1, [&] { return Original_CGameSetupDialog_ApplyTeamSetup(self, nullptr); });
        const scene::Result b = dt::RunCase(initial, options, -1, [&] { return ours(self, nullptr); });
        if (!scene::Same(ctx, a, b, 0, "ApplyTeamSetup", i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
}

// Wrong: B[0] is A[0] itself.
std::uint32_t __fastcall WrongApplyTeams(std::uintptr_t self, void* edx) {
    const std::uint32_t result = CGameSetupDialog_ApplyTeamSetup(self, edx);
    PtrVector* a = Vector(self, kVectorA);
    PtrVector* b = Vector(self, kVectorB);
    if (Byte(self, kTeamFlag) != 0 && a->length != 0 && b->length != 0 && a->data != nullptr && b->data != nullptr) {
        b->data[0] = a->data[0];
    }
    return result;
}

}  // namespace

S3RE_TEST(GameSetupApplyTeams_MatchOriginal) {
    Compare(ctx, &CGameSetupDialog_ApplyTeamSetup, 4000);
}

S3RE_TEST(GameSetupApplyTeams_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongApplyTeams, 400);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
