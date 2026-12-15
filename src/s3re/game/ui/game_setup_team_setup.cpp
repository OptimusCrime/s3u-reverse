// Menus::priv::CGameSetupDialog::OnTeamSetupSelected (0x00486ea0;
// Dirk\netdialogs.cpp, r20-part4): the dialog's functor for its dropdowns
// (the team setup +0x14c8 among them). thiscall (element, unused) ret 8;
// EAX unused (ours 0).
//
//   a local WCValOrderedVector<String> of capacity 10 (the inlined
//     constructor: operator new(0xa0), capacity 0 when that fails; vtables
//     WCBareVectorBase 0x655454, then WCValOrderedVector 0x655440; EH
//     states 0, 1), never used;
//   unless the dialog is locked (byte +0x3250):
//     ReadControls 0x488ac0;
//     for the team setup's element: +0x31bc = 1 when byte +0x31b7 is set
//       and +0x31b8 is 1, else 0;
//     ApplyTeamSetup 0x48a150, UpdateControls 0x488dc0;
//   the vector destroyed inline (vtable back to 0x655454, state 2 or 3;
//     with a buffer: the empty virtual 0x59f200 called non-virtually, each
//     of its `count` strings ~string 0x401b60, operator delete).
// Unwinding (funcinfo 0x678f78): state 1 ~WCValOrderedVector 0x409d50,
// states 0, 2, 3 ~WCBareVectorBase 0x423a10.

#include "game/call.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "game/ui/dialog_construct_kit.h"
#include "game/ui/dialog_test_kit.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/difftest.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_heap.cpp
void Crt_OperatorDelete();
void* __cdecl Crt_OperatorNew(std::uint32_t size);
// msvc6/string.cpp
void __fastcall String_Destroy(String* self, void*);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/list_iterators.cpp
void __fastcall WCSkipNonTempBase_Destroy(std::uint32_t* self, void*);
// watcom/string_vector.cpp
std::uint32_t __fastcall StringVectorDestructor_409d50(VectorBase* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// ui/game_setup_apply_teams.cpp
std::uint32_t __fastcall CGameSetupDialog_ApplyTeamSetup(std::uintptr_t self, void*);
// ui/game_setup_read_controls.cpp
std::uint32_t __fastcall CGameSetupDialog_ReadControls(std::uintptr_t self, void*);
// ui/game_setup_update_controls.cpp
std::uint32_t __fastcall CGameSetupDialog_UpdateControls(std::uintptr_t self, void*);

namespace {

using namespace ui::dialog;

constexpr std::uintptr_t kReadControls = 0x00488ac0;    // CGameSetupDialog::ReadControls
constexpr std::uintptr_t kApplyTeamSetup = 0x0048a150;  // CGameSetupDialog::ApplyTeamSetup
constexpr std::uintptr_t kUpdateControls = 0x00488dc0;  // CGameSetupDialog::UpdateControls
constexpr std::uintptr_t kVectorNoOp = 0x0059f200;      // an empty virtual (ret), called directly
constexpr std::uintptr_t kStringDestroy = 0x00401b60;   // std::string::~string
constexpr std::uintptr_t kOrderedVectorDestroy = 0x00409d50;  // WCValOrderedVector<String>::~
constexpr std::uintptr_t kBareVectorDestroy = 0x00423a10;     // WCBareVectorBase<String>::~

constexpr std::size_t kTeamSetup = 0x14c8;  // the team setup dropdown, vbptr at +4
constexpr std::size_t kTeamFlag = 0x31b7;
constexpr std::size_t kTeamSetupIndex = 0x31b8;
constexpr std::size_t kTeamMode = 0x31bc;
constexpr std::size_t kLocked = 0x3250;

constexpr std::uint32_t kCapacity = 10;
constexpr std::uint32_t kStringBytes = 16;
constexpr std::uint32_t kGrowBy = 5;

// The inlined WCValOrderedVector<String> (Watcom, 28 bytes).
struct LocalVector {
    std::uint32_t vtable;
    std::uint32_t field4;
    std::uint32_t buffer;
    std::uint32_t capacity;
    std::uint32_t count;
    std::uint32_t field14;
    std::uint32_t growBy;
};

void UnwindVector(LocalVector& vector, int state) {
    if (state == 1) {
        CallThis(S3RE_CALL(kOrderedVectorDestroy, watcom::StringVectorDestructor_409d50), &vector);
    } else if (state >= 0) {
        CallThis(S3RE_CALL(kBareVectorDestroy, watcom::WCSkipNonTempBase_Destroy), &vector);
    }
}

}  // namespace

std::uint32_t __fastcall CGameSetupDialog_OnTeamSetupSelected(std::uintptr_t self, void* edx, std::uint32_t element,
                                                              std::uint32_t unused);
using TeamSetupFn = decltype(&CGameSetupDialog_OnTeamSetupSelected);

S3RE_HOOK(0x00486ea0, CGameSetupDialog_OnTeamSetupSelected, TeamSetupFn,
          Original_CGameSetupDialog_OnTeamSetupSelected, CGameSetupDialog_OnTeamSetupSelected);

// Purpose: A dropdown of the game setup dialog changed: reads the
// controls into the settings, switches the team mode for the team setup
// dropdown, applies the team setup and refreshes the controls (not while
// the dialog is locked).
std::uint32_t __fastcall CGameSetupDialog_OnTeamSetupSelected(std::uintptr_t self, void*, std::uint32_t element,
                                                              std::uint32_t) {
    LocalVector vector{};
    volatile int state = -1;
    __try {
        vector.vtable = vtables::kWCBareVectorBase_String;
        state = 0;
        vector.capacity = kCapacity;
        vector.count = 0;
        vector.buffer = CallCdecl(S3RE_CALL(kOperatorNew, msvc6::Crt_OperatorNew), kCapacity * kStringBytes);
        if (vector.buffer == 0) {
            vector.capacity = 0;
        }
        vector.field14 = 0;
        vector.growBy = kGrowBy;
        vector.vtable = vtables::kWCValOrderedVector_String;
        state = 1;
        int endState = 2;
        if (Byte(self, kLocked) == 0) {
            CallThis(S3RE_CALL(kReadControls, CGameSetupDialog_ReadControls), self);
            if (element == ElementOf(self, kTeamSetup)) {
                Field(self, kTeamMode) = 0;
                if (Byte(self, kTeamFlag) != 0 && Field(self, kTeamSetupIndex) == 1) {
                    Field(self, kTeamMode) = 1;
                }
            }
            CallThis(S3RE_CALL(kApplyTeamSetup, CGameSetupDialog_ApplyTeamSetup), self);
            CallThis(S3RE_CALL(kUpdateControls, CGameSetupDialog_UpdateControls), self);
            endState = 3;
        }
        // 0x486f1b / 0x486fc1: the vector's inlined destructor.
        vector.vtable = vtables::kWCBareVectorBase_String;
        state = endState;
        if (vector.buffer != 0) {
            CallThis(S3RE_CALL(kVectorNoOp, NoOp), &vector);
            for (std::uint32_t i = 0; static_cast<std::int32_t>(i) < static_cast<std::int32_t>(vector.count); ++i) {
                CallThis(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), vector.buffer + i * kStringBytes);
            }
            CallCdecl(S3RE_CALL(kOperatorDelete, msvc6::Crt_OperatorDelete), vector.buffer);
        }
    } __finally {
        if (AbnormalTermination()) {
            UnwindVector(vector, state);
        }
    }
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/dialog_test_kit.h on test/scene.h): the dialog in the
// scene; the three callees recording stubs (one case in four throws);
// the element the team setup's or another; some allocations fail.
// ---------------------------------------------------------------------------

namespace {

namespace scene = test::scene;
namespace dt = ui::dialogtest;

constexpr std::size_t kThis = 0x100;
constexpr std::size_t kVbTable = 0x3e00;

void Compare(test::Context& ctx, TeamSetupFn ours, int cases) {
    dt::Stubs stubs;
    stubs.This<kReadControls, 0>().This<kApplyTeamSetup, 0>().This<kUpdateControls, 0>();
    static std::uint8_t initial[scene::kSceneBytes];
    for (int i = 0; i < cases; ++i) {
        test::Rng fill(ctx.rng().Next64());
        std::uint8_t* s = scene::Current().scene;
        fill.Fill(s, scene::kSceneBytes);
        dt::SceneVbPtr(kThis + kTeamSetup + 4, kVbTable, 0x40);
        s[kThis + kLocked] = fill.Chance(3, 4) ? 0 : 1;
        s[kThis + kTeamFlag] = fill.Chance(1, 3) ? 0 : static_cast<std::uint8_t>(fill.Next32());
        scene::Put32(kThis + kTeamSetupIndex, fill.Below(3));
        std::memcpy(initial, s, sizeof(initial));
        const std::uint32_t self = scene::SceneAt(kThis);
        const std::uint32_t element =
            fill.Chance(2, 3) ? scene::SceneAt(kThis + kTeamSetup + 4 + 0x40) : scene::SceneAt(fill.Below(0x3000));
        const std::uint32_t unused = fill.Next32();
        const int throwAt = fill.Chance(1, 4) ? static_cast<int>(fill.Below(3)) : -1;
        scene::RunOptions options;
        options.seed = fill.Next64();
        options.failAllocation = fill.Chance(1, 8) ? 0 : -1;
        const scene::Result a = dt::RunCase(initial, options, throwAt, [&] {
            return Original_CGameSetupDialog_OnTeamSetupSelected(self, nullptr, element, unused);
        });
        const scene::Result b =
            dt::RunCase(initial, options, throwAt, [&] { return ours(self, nullptr, element, unused); });
        if (!scene::Same(ctx, a, b, 0, "OnTeamSetupSelected", i)) {
            dt::ReportLogDifference(ctx, a, b);
            break;
        }
    }
}

// Wrong: the team mode ignores the setup index.
std::uint32_t __fastcall WrongTeamSetup(std::uintptr_t self, void* edx, std::uint32_t element, std::uint32_t unused) {
    const std::uint32_t result = CGameSetupDialog_OnTeamSetupSelected(self, edx, element, unused);
    if (Byte(self, kLocked) == 0 && element == ElementOf(self, kTeamSetup) && Byte(self, kTeamFlag) != 0) {
        Field(self, kTeamMode) = 1;
    }
    return result;
}

}  // namespace

S3RE_TEST(GameSetupTeamSetup_MatchOriginal) {
    Compare(ctx, &CGameSetupDialog_OnTeamSetupSelected, 2000);
}

S3RE_TEST(GameSetupTeamSetup_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongTeamSetup, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
