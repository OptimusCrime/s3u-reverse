// Menus::priv::CGameSetupDialog::OnTeamCountChanged (0x00487030;
// Dirk\netdialogs.cpp; a start Ghidra missed, wip/b1-part3:
// re/extra_functions.tsv). thiscall (a) ret 4: the functor of the team
// count up-down of the game setup dialog.
//
// While the dialog fills its controls itself (+0x3250 set): nothing, AL =
// the flag (the rest of EAX is the caller's). Otherwise:
// - ReadControls 0x488ac0 (the controls into the fields; the team count
//   +0x31c8 among them);
// - the per-team vector A (+0x31e8) resized to the team count
//   (PtrVector::resize 0x429a00; when it succeeds, its length clamped to
//   the count, unsigned);
// - the vector B (+0x3204) resized to the team count inline (0x48706e):
//   a new block of count entries (none for 0; operator new failing: the
//   library's error hook NoOp 0x59f200 and B stays as it was) gets the
//   first min(filled, count) entries (signed), the old block is freed,
//   filled = that, capacity = count, the length clamped (unsigned);
// - for i from +0x31cc up to the team count (signed, the count read each
//   time): A gets +0x31d0 appended (PtrVector::insertAt 0x428d10 at its
//   length) and B gets +0x31d4 appended inline (0x48711f: a negative length
//   calls NoOp and inserts at 0; a full vector calls NoOp and grows by its
//   step +0x18 through resize (step 0 or a failed resize: nothing
//   appended; the length clamped to the new capacity); then the entries
//   from the insert position up move one place and the value is stored;
//   length and filled + 1);
// - UpdateGameTypeOptions 0x4887d0, UpdateControls 0x488dc0 (EAX = its).
// No exception frame.

#include "game/call.h"
#include "watcom/vector_base.h"
#include "game/tables.h"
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
void* __cdecl Crt_OperatorNew(std::uint32_t size);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
std::uint32_t __fastcall PtrVector_Resize(PtrVector* self, void*, std::uint32_t n);
// watcom/vector_insert.cpp
std::uint32_t __fastcall WordVectorInsertAt(VectorBase* self, void*, std::int32_t index, std::uint32_t value);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// ui/game_setup_read_controls.cpp
std::uint32_t __fastcall CGameSetupDialog_ReadControls(std::uintptr_t self, void*);
// ui/game_setup_type_options.cpp
std::uint32_t __fastcall CGameSetupDialog_UpdateGameTypeOptions(std::uintptr_t self, void*);
// ui/game_setup_update_controls.cpp
std::uint32_t __fastcall CGameSetupDialog_UpdateControls(std::uintptr_t self, void*);

namespace {

using namespace ui::dialog;
using watcom::PtrVector;

constexpr std::uintptr_t kReadControls = 0x00488ac0;          // CGameSetupDialog::ReadControls
constexpr std::uintptr_t kUpdateGameTypeOptions = 0x004887d0;  // CGameSetupDialog::UpdateGameTypeOptions
constexpr std::uintptr_t kUpdateControls = 0x00488dc0;         // CGameSetupDialog::UpdateControls
constexpr std::uintptr_t kResize = 0x00429a00;                 // watcom::PtrVector::resize
constexpr std::uintptr_t kInsertAt = 0x00428d10;               // watcom::PtrVector::insertAt
constexpr std::uintptr_t kVectorError = 0x0059f200;            // NoOp (the library's error hook)

#pragma pack(push, 1)
struct SetupTeamFields {
    std::uint8_t unk0000[0x31c8];
    std::int32_t teamCount;  // +0x31c8
    std::int32_t firstNew;   // +0x31cc the first team index the loop appends for
    std::uint32_t valueA;    // +0x31d0 appended to A
    std::uint32_t valueB;    // +0x31d4 appended to B
    std::uint8_t unk31d8[0x10];
    PtrVector teamsA;        // +0x31e8
    std::uint32_t stepA;     // +0x3200 A's growth step
    PtrVector teamsB;        // +0x3204
    std::uint32_t stepB;     // +0x321c B's growth step
    std::uint8_t unk3220[0x30];
    std::uint8_t updating;   // +0x3250
};
#pragma pack(pop)
static_assert(offsetof(SetupTeamFields, teamsA) == 0x31e8);
static_assert(offsetof(SetupTeamFields, teamsB) == 0x3204);
static_assert(offsetof(SetupTeamFields, stepB) == 0x321c);
static_assert(offsetof(SetupTeamFields, updating) == 0x3250);

std::uintptr_t Entry(const PtrVector* v, std::int32_t index) {
    return reinterpret_cast<std::uintptr_t>(v->data) + static_cast<std::uint32_t>(index) * 4u;
}
std::uint32_t& Word(std::uintptr_t address) { return *reinterpret_cast<std::uint32_t*>(address); }

// resize(n) and the length clamped (0x48705a).
void ResizeA(PtrVector* v, std::uint32_t n) {
    if (CallThis(S3RE_CALL(kResize, watcom::PtrVector_Resize), v, n) != 0 && v->length > n) {
        v->length = n;
    }
}

// The inlined resize of B (0x48706e).
void ResizeInline(PtrVector* v, std::uint32_t n) {
    const std::int32_t keep = v->filled < static_cast<std::int32_t>(n) ? v->filled : static_cast<std::int32_t>(n);
    std::uintptr_t block = 0;
    if (n != 0) {
        block = CallCdecl(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew), n * 4);
        if (block == 0) {
            CallThis(S3RE_CALL(kVectorError, NoOp), v);
            return;
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            const std::uintptr_t to = block + static_cast<std::uint32_t>(i) * 4u;
            if (to != 0) {
                Word(to) = Word(Entry(v, i));
            }
        }
    }
    CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete), v->data);
    v->filled = keep;
    v->data = reinterpret_cast<std::uint32_t*>(block);
    v->capacity = n;
    if (v->length > n) {
        v->length = n;
    }
}

// The inlined append of B (0x48711f).
void AppendInline(PtrVector* v, std::uint32_t step, std::uint32_t value) {
    std::int32_t at = static_cast<std::int32_t>(v->length);
    if (at < 0) {
        CallThis(S3RE_CALL(kVectorError, NoOp), v);
        at = 0;
    }
    if (v->length == v->capacity) {
        CallThis(S3RE_CALL(kVectorError, NoOp), v);
        if (step == 0) {
            return;
        }
        const std::uint32_t grown = v->capacity + step;
        if (CallThis(S3RE_CALL(kResize, watcom::PtrVector_Resize), v, grown) == 0) {
            return;
        }
        if (v->length > grown) {
            v->length = grown;
        }
    }
    const std::int32_t length = static_cast<std::int32_t>(v->length);
    if (at == length) {
        const std::uintptr_t to = Entry(v, at);
        if (to != 0) {
            Word(to) = value;
        }
    } else {
        const std::uintptr_t last = Entry(v, length);
        if (last != 0) {
            Word(last) = Word(last - 4);
        }
        for (std::int32_t k = length - 2; k >= at; --k) {
            Word(Entry(v, k + 1)) = Word(Entry(v, k));
        }
        Word(Entry(v, at)) = value;
    }
    v->length += 1;
    v->filled += 1;
}

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_OnTeamCountChanged(std::uintptr_t self, void* edx, std::uint32_t a);
using OnTeamCountChangedFn = decltype(&CGameSetupDialog_OnTeamCountChanged);

S3RE_HOOK(0x00487030, CGameSetupDialog_OnTeamCountChanged, OnTeamCountChangedFn,
          Original_CGameSetupDialog_OnTeamCountChanged, CGameSetupDialog_OnTeamCountChanged);

// Purpose: The team count of the game setup dialog changed: the per-team
// lists get one entry per team (new teams with the default values), then
// the allowed game settings and the controls are refreshed.
std::uint32_t __fastcall CGameSetupDialog_OnTeamCountChanged(std::uintptr_t self, void*, std::uint32_t) {
    auto* dialog = reinterpret_cast<SetupTeamFields*>(self);
    if (dialog->updating != 0) {
        return dialog->updating;  // AL; the rest of EAX is the caller's in the original
    }
    CallThis(S3RE_CALL(kReadControls, CGameSetupDialog_ReadControls), self);
    ResizeA(&dialog->teamsA, static_cast<std::uint32_t>(dialog->teamCount));
    ResizeInline(&dialog->teamsB, static_cast<std::uint32_t>(dialog->teamCount));
    for (std::int32_t i = dialog->firstNew; i < dialog->teamCount; ++i) {
        CallThis(S3RE_CALL(kInsertAt, watcom::WordVectorInsertAt), &dialog->teamsA, dialog->teamsA.length,
                 &dialog->valueA);
        AppendInline(&dialog->teamsB, dialog->stepB, dialog->valueB);
    }
    CallThis(S3RE_CALL(kUpdateGameTypeOptions, CGameSetupDialog_UpdateGameTypeOptions), self);
    return CallThis(S3RE_CALL(kUpdateControls, CGameSetupDialog_UpdateControls), self);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog's team
// fields and the two vectors in the scene (blocks in the scene, lengths,
// capacities, fills and steps at random, sometimes full or with a
// "negative" length and capacity); ReadControls, UpdateGameTypeOptions,
// UpdateControls and NoOp recording stubs; resize and insertAt run for real
// on the fake heap, some allocations failing. Compared: EAX (low byte while
// updating), the scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;  // the fields +0x31c8..+0x3250: scene 0x32c8..0x3350
constexpr std::size_t kBlockA = 0x3600;
constexpr std::size_t kBlockB = 0x3700;

void PutVector(test::Rng& fill, std::size_t at, std::size_t block, bool odd) {
    scene::Put32(at, scene::ThisVtableAddress());
    const std::uint32_t capacity = fill.Below(6);
    scene::Put32(at + 8, scene::SceneAt(block));
    scene::Put32(at + 0xc, capacity);
    scene::Put32(at + 0x10, fill.Chance(1, 8) ? fill.Next32() : fill.Below(capacity + 1));
    scene::Put32(at + 0x14, fill.Chance(1, 3) ? capacity : fill.Below(capacity + 1));
    scene::Put32(at + 0x18, fill.Chance(1, 4) ? 0 : fill.Below(4));
    if (odd && fill.Chance(1, 12)) {
        // A "negative" length equal to the capacity, no step: the append's
        // NoOp branches without a runaway shift.
        const std::uint32_t length = 0x80000000u + fill.Below(2);
        scene::Put32(at + 0xc, length);
        scene::Put32(at + 0x14, length);
        scene::Put32(at + 0x18, 0);
    }
}

void Compare(test::Context& ctx, OnTeamCountChangedFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kReadControls, 0>().This<kUpdateGameTypeOptions, 0>().This<kUpdateControls, 0>();
    stubs.This<kVectorError, 0>();
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        s[kThis + 0x3250] = fill.Chance(1, 6) ? static_cast<std::uint8_t>(1 + fill.Below(255)) : 0;
        scene::Put32(kThis + 0x31c8, fill.Chance(1, 10) ? 0 : fill.Below(6));
        scene::Put32(kThis + 0x31cc, fill.Below(9) - 3);  // -3..5 (a far negative start would loop 2^31 times)
        PutVector(fill, kThis + 0x31e8, kBlockA, false);
        PutVector(fill, kThis + 0x3204, kBlockB, true);
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t a = fill.Next32();
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 5) ? static_cast<int>(fill.Below(4)) : -1;
        const scene::Result r1 = dt::RunCase(initial, options, -1, [&] {
            return Original_CGameSetupDialog_OnTeamCountChanged(self, nullptr, a);
        });
        const scene::Result r2 = dt::RunCase(initial, options, -1, [&] { return ours(self, nullptr, a); });
        const std::uint32_t mask = initial[kThis + 0x3250] != 0 ? 0xffu : 0xffffffffu;
        if (!scene::Same(ctx, r1, r2, mask, "OnTeamCountChanged", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            break;
        }
    }
}

// Wrong: B's new entries get A's default value.
std::uint32_t __fastcall WrongOnTeamCountChanged(std::uintptr_t self, void* edx, std::uint32_t a) {
    auto* dialog = reinterpret_cast<SetupTeamFields*>(self);
    const std::uint32_t saved = dialog->valueB;
    dialog->valueB = dialog->valueA;
    const std::uint32_t result = CGameSetupDialog_OnTeamCountChanged(self, edx, a);
    dialog->valueB = saved;
    return result;
}

}  // namespace

S3RE_TEST(GameSetupTeamCount_MatchOriginal) {
    Compare(ctx, &CGameSetupDialog_OnTeamCountChanged, 4000);
}

S3RE_TEST(GameSetupTeamCount_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnTeamCountChanged, 400);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
