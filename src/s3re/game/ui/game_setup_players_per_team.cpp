// Menus::priv::CGameSetupDialog::OnPlayersPerTeamChanged (0x00487d50;
// Dirk\netdialogs.cpp; a start Ghidra missed, wip/b1-part3:
// re/extra_functions.tsv). thiscall (sender) ret 4: the functor of two
// up-downs of the game setup dialog.
//
// While updating (+0x3250): AL = the flag (the rest of EAX the caller's).
// Otherwise ReadControls 0x488ac0, then by sender (the elements of the
// controls +0x24f8 and +0x2780, a null check on the control's address):
// - +0x24f8 (the players per team): for every line of the team list
//   (+0x2a08, CListView::GetLineCount 0x424580 read each time), with the
//   per-team vectors A (+0x31e8, the team sizes) and B (+0x3204), the
//   default size +0x31d0 and the flag +0x31b7:
//     A[row] = +0x31d0;
//     row 0, flag set:   B[0] = A[0] - 1, or 0 when that is negative;
//     row 0, flag clear: B[0] = min(B[0], A[0]);
//     other rows, flag set:   B[row] = A[row];
//     other rows, flag clear: B[row] = min(B[row], A[row] - 1), 0 when
//       that is negative;
//   (signed comparisons with 32-bit wrap-around). The accesses use the
//   out-of-line index check PtrVector::IndexCheck 0x428ee0, except the
//   last case's from its second step on: those are inline copies of it
//   that grow an empty vector with resize_437fe0 0x437fe0.
// - +0x2780 (the second up-down): for every line, row 0: B[0] =
//   min(+0x31d4, +0x31d0 - 1) (inline check, resize_437fe0); other rows:
//   B[row] = +0x31d4 (inline check growing with resize 0x429a00 and the
//   length clamped).
// - anything else: nothing.
// Then UpdateGameTypeOptions 0x4887d0, UpdateControls 0x488dc0 (EAX =
// its). No exception frame.

#include "game/call.h"
#include "game/tables.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/ui/game_setup_inline_index.h"
#include "hooks.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"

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
// ui/game_setup_read_controls.cpp
std::uint32_t __fastcall CGameSetupDialog_ReadControls(std::uintptr_t self, void*);
// ui/game_setup_type_options.cpp
std::uint32_t __fastcall CGameSetupDialog_UpdateGameTypeOptions(std::uintptr_t self, void*);
// ui/game_setup_update_controls.cpp
std::uint32_t __fastcall CGameSetupDialog_UpdateControls(std::uintptr_t self, void*);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CListView_GetLineCount(ui::CListView* self, void*);

namespace {

using namespace ui::dialog;
using watcom::PtrVector;
using ui::setup::Grow;
using ui::setup::InlineAt;
using ui::setup::kVectorError;

constexpr std::uintptr_t kReadControls = 0x00488ac0;          // CGameSetupDialog::ReadControls
constexpr std::uintptr_t kUpdateGameTypeOptions = 0x004887d0;  // CGameSetupDialog::UpdateGameTypeOptions
constexpr std::uintptr_t kUpdateControls = 0x00488dc0;         // CGameSetupDialog::UpdateControls
constexpr std::uintptr_t kGetLineCount = 0x00424580;           // CListView::GetLineCount
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;             // watcom::PtrVector::IndexCheck

constexpr std::size_t kPlayersPerTeam = 0x24f8;  // the up-down sending "players per team"
constexpr std::size_t kSecondUpDown = 0x2780;    // the other up-down
constexpr std::size_t kTeamList = 0x2a08;        // CListView
constexpr std::size_t kDefaultA = 0x31d0;
constexpr std::size_t kDefaultB = 0x31d4;
constexpr std::size_t kTeamFlag = 0x31b7;
constexpr std::size_t kVectorA = 0x31e8;
constexpr std::size_t kVectorB = 0x3204;
constexpr std::size_t kUpdating = 0x3250;

PtrVector* Vector(std::uintptr_t self, std::size_t offset) { return reinterpret_cast<PtrVector*>(self + offset); }

std::int32_t AsInt(std::uint32_t value) { return static_cast<std::int32_t>(value); }

// The entry at the out-of-line checked index (the data read after the check).
std::uint32_t& At(PtrVector* v, std::int32_t index) {
    const std::uint32_t i = CallThis(S3RE_CALL(kIndexCheck, watcom::PtrVector_Index), v, index);
    return v->data[i];
}

// One line of the players-per-team update (0x487daf..0x48810b).
void UpdateTeamRow(std::uintptr_t self, std::int32_t row) {
    PtrVector* a = Vector(self, kVectorA);
    PtrVector* b = Vector(self, kVectorB);
    At(a, row) = Field(self, kDefaultA);
    const bool flag = Byte(self, kTeamFlag) != 0;
    if (row == 0) {
        if (flag) {
            // 0x487dd8: B[0] = A[0] - 1, at least 0.
            std::uint32_t value = 0;
            if (AsInt(At(a, 0) - 1) >= 0) {
                value = At(a, 0) - 1;
            }
            At(b, 0) = value;
        } else {
            // 0x487e1f: B[0] = min(B[0], A[0]).
            const std::uint32_t* first = &At(b, 0);
            const std::uint32_t value = AsInt(*first) < AsInt(At(a, 0)) ? At(b, 0) : At(a, 0);
            At(b, 0) = value;
        }
        return;
    }
    if (flag) {
        // 0x487e98: B[row] = A[row].
        const std::uint32_t* from = &At(a, row);
        At(b, row) = *from;
        return;
    }
    // 0x487ecb: B[row] = min(B[row], A[row] - 1), at least 0.
    const std::uint32_t* current = &At(b, row);
    const std::uint32_t limit = At(a, row) - 1;
    const std::uint32_t first = AsInt(*current) < AsInt(limit) ? At(b, row) : At(a, row) - 1;
    std::uint32_t value = 0;
    if (AsInt(first) >= 0) {
        // 0x487f2b: the same choice again through the inline checks.
        const std::uint32_t* again = &At(b, row);
        if (AsInt(*again) < AsInt(InlineAt(a, row, Grow::kResizeClamp) - 1)) {
            value = InlineAt(b, row, Grow::kResizeClamp);
        } else {
            value = InlineAt(a, row, Grow::kResizeClamp) - 1;
        }
    }
    InlineAt(b, row, Grow::kResizeClamp) = value;
}

// One line of the second up-down's update (0x488165..0x488274).
void UpdateSecondRow(std::uintptr_t self, std::int32_t row) {
    PtrVector* b = Vector(self, kVectorB);
    if (row == 0) {
        const std::uint32_t own = Field(self, kDefaultB);
        const std::uint32_t limit = Field(self, kDefaultA) - 1;
        const std::uint32_t value = AsInt(own) < AsInt(limit) ? own : limit;
        InlineAt(b, 0, Grow::kResizeClamp) = value;
        return;
    }
    InlineAt(b, row, Grow::kResize) = Field(self, kDefaultB);
}

std::int32_t LineCount(std::uintptr_t self) {
    return AsInt(CallThis(S3RE_CALL(kGetLineCount, CListView_GetLineCount), self + kTeamList));
}

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_OnPlayersPerTeamChanged(std::uintptr_t self, void* edx, std::uint32_t sender);
using OnPlayersPerTeamChangedFn = decltype(&CGameSetupDialog_OnPlayersPerTeamChanged);

S3RE_HOOK(0x00487d50, CGameSetupDialog_OnPlayersPerTeamChanged, OnPlayersPerTeamChangedFn,
          Original_CGameSetupDialog_OnPlayersPerTeamChanged, CGameSetupDialog_OnPlayersPerTeamChanged);

// Purpose: The players-per-team setting (or the related second up-down) of
// the game setup dialog changed: every team's size and its second value
// are set from it, then the allowed game settings and the controls are
// refreshed.
std::uint32_t __fastcall CGameSetupDialog_OnPlayersPerTeamChanged(std::uintptr_t self, void*, std::uint32_t sender) {
    const std::uint8_t updating = Byte(self, kUpdating);
    if (updating != 0) {
        return updating;  // AL; the rest of EAX is the caller's in the original
    }
    CallThis(S3RE_CALL(kReadControls, CGameSetupDialog_ReadControls), self);
    if (sender == static_cast<std::uint32_t>(ElementOf(self, kPlayersPerTeam))) {
        for (std::int32_t row = 0; row < LineCount(self); ++row) {
            UpdateTeamRow(self, row);
        }
    } else if (sender == static_cast<std::uint32_t>(ElementOf(self, kSecondUpDown))) {
        for (std::int32_t row = 0; row < LineCount(self); ++row) {
            UpdateSecondRow(self, row);
        }
    }
    CallThis(S3RE_CALL(kUpdateGameTypeOptions, CGameSetupDialog_UpdateGameTypeOptions), self);
    return CallThis(S3RE_CALL(kUpdateControls, CGameSetupDialog_UpdateControls), self);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog's fields in
// the scene, the two senders' vbptrs leading to scene elements (the sender
// one of them or random), the vectors A and B with blocks in the scene
// (lengths and capacities random, sometimes empty or without capacity;
// their vtable the scene's fake one, slot 4 recorded); the values +0x31d0,
// +0x31d4 and B's entries small (negative now and then), the flag random.
// Recording stubs: ReadControls, UpdateGameTypeOptions, UpdateControls,
// GetLineCount (a count fixed per case, 0..5), NoOp. The vector functions
// run for real on the fake heap, some allocations failing. Compared: EAX
// (its low byte while updating), the scene, the heap and the calls.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kBlockA = 0x3600;
constexpr std::size_t kBlockB = 0x3700;
constexpr std::size_t kVbTables = 0x3800;
constexpr std::size_t kElements = 0x3900;

std::uint32_t g_lines = 0;

std::uint32_t SmallValue(test::Rng& fill) {
    return fill.Chance(1, 8) ? fill.Next32() : fill.Below(6) - 1;
}

void PutVector(test::Rng& fill, std::size_t at, std::size_t block) {
    scene::Put32(at, scene::ThisVtableAddress());
    const std::uint32_t capacity = fill.Chance(1, 6) ? 0 : fill.Below(6);
    scene::Put32(at + 8, scene::SceneAt(block));
    scene::Put32(at + 0xc, capacity);
    scene::Put32(at + 0x10, fill.Below(capacity + 1));
    scene::Put32(at + 0x14, fill.Chance(1, 6) ? 0 : fill.Below(capacity + 1));
    scene::Put32(at + 0x18, fill.Below(4));
    for (std::size_t k = 0; k < 8; ++k) {
        scene::Put32(block + 4 * k, SmallValue(fill));
    }
}

void Compare(test::Context& ctx, OnPlayersPerTeamChangedFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kReadControls, 0>().This<kUpdateGameTypeOptions, 0>().This<kUpdateControls, 0>();
    stubs.This<kGetLineCount, 0>().This<kVectorError, 0>();
    dt::Ctl().effect = [](std::uint32_t id, std::uint32_t, const std::uint32_t*, int, std::uint32_t* eax) {
        if (id == kGetLineCount) {
            *eax = g_lines;
        }
        return true;
    };
    scene::ThisSlot(4, 1);
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        s[kThis + kUpdating] = fill.Chance(1, 8) ? static_cast<std::uint8_t>(1 + fill.Below(255)) : 0;
        s[kThis + kTeamFlag] = fill.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(1 + fill.Below(255));
        scene::Put32(kThis + kDefaultA, SmallValue(fill));
        scene::Put32(kThis + kDefaultB, SmallValue(fill));
        PutVector(fill, kThis + kVectorA, kBlockA);
        PutVector(fill, kThis + kVectorB, kBlockB);
        const std::size_t controls[] = {kPlayersPerTeam, kSecondUpDown};
        std::uint32_t elements[2];
        for (int k = 0; k < 2; ++k) {
            const std::size_t table = kVbTables + 8 * k;
            const std::size_t vbptr = kThis + controls[k] + 4;
            scene::Put32(vbptr, scene::SceneAt(table));
            scene::Put32(table + 4, static_cast<std::uint32_t>(kElements + 0x40 * k - vbptr));
            elements[k] = scene::SceneAt(kElements + 0x40 * k);
        }
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t pick = fill.Below(5);
        const std::uint32_t sender = pick < 2 ? elements[0] : pick < 4 ? elements[1] : fill.Next32();
        const std::uint32_t lines = fill.Below(6);
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 5) ? static_cast<int>(fill.Below(3)) : -1;
        g_lines = lines;
        const scene::Result r1 = dt::RunCase(initial, options, -1, [&] {
            return Original_CGameSetupDialog_OnPlayersPerTeamChanged(self, nullptr, sender);
        });
        const scene::Result r2 = dt::RunCase(initial, options, -1, [&] { return ours(self, nullptr, sender); });
        const std::uint32_t mask = s[kThis + kUpdating] != 0 ? 0xffu : 0xffffffffu;
        if (!scene::Same(ctx, r1, r2, mask, "OnPlayersPerTeamChanged", i)) {
            dt::ReportLogDifference(ctx, r1, r2);
            break;
        }
    }
    dt::Ctl().effect = nullptr;
}

// Wrong: with the flag clear, row 0's B keeps max instead of min.
std::uint32_t __fastcall WrongOnPlayersPerTeamChanged(std::uintptr_t self, void* edx, std::uint32_t sender) {
    const std::uint32_t result = CGameSetupDialog_OnPlayersPerTeamChanged(self, edx, sender);
    PtrVector* b = Vector(self, kVectorB);
    if (Byte(self, kUpdating) == 0 && Byte(self, kTeamFlag) == 0 &&
        sender == static_cast<std::uint32_t>(ElementOf(self, kPlayersPerTeam)) && b->length != 0 &&
        b->data != nullptr) {
        b->data[0] += 1;
    }
    return result;
}

}  // namespace

S3RE_TEST(GameSetupPlayersPerTeam_MatchOriginal) {
    Compare(ctx, &CGameSetupDialog_OnPlayersPerTeamChanged, 4000);
}

S3RE_TEST(GameSetupPlayersPerTeam_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongOnPlayersPerTeamChanged, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
