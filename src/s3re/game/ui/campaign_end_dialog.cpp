// Menus::priv::CCampaignEndDialog::CCampaignEndDialog (0x00476d60;
// Dirk\netdialogs.cpp, wip/r18-part4). thiscall (a, b, picture,
// mostDerived) ret 0x10; a and b are not read. EAX = this.
//
//   most derived: vbptrs +4 = 0x657bb8, +0x3c = 0x657bb0, the virtual base
//     CScreenElement() 0x415610 at +0x158 (EH state 0);
//   CDialog(rect {0, 0, 800, 600}, background 0, not most derived) 0x427850
//     (state 1);
//   CStaticImage(&rect {0, 0, 800, 600}, g_campaignEndPictures[picture / 8])
//     0x41d7a0 at +0xc0 (signed division; state 2);
//   CButton(rect {0, 0, 800, 600}, toggle 0, most derived 1) 0x41a830 at
//     +0xe4 (state 3): one button over the whole screen;
//   the vtables (+0 0x657bac, +0x38 0x657ba0, the element 0x657b1c) and the
//     vtordisp before the element (displacement - 0x154);
//   +0x128 = 2; SetCancelButton / SetDefaultButton (0x427930 / 0x427920)
//     with the button; the group part's AddChild (0x416f10) with the image,
//     then with the button's element (its vbptr +4, entry [1]; null for a
//     null button, which can't happen).
// Unwinding (funcinfo 0x676ff0): state 3 ~CButton (vbase destructor
// 0x476ef0 on +0xe4), 2 ~CStaticImage (0x41d9b0 on +0xc0), 1 ~CDialog
// (0x42a0a0 on +0xc4), 0 with the base built ~CScreenElement (0x4156b0 on
// +0x158). Ours does the same in a __finally.

#include "game/call.h"
#include "game/tables.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_win32.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/deleting_destructors.cpp
std::uint32_t __fastcall CompleteDestructor_476ef0(std::uintptr_t self, void*);
}  // namespace s3re::msvc6

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

// Our replacements called here (S3RE_CALL, game/call.h).
// ui/controls.cpp
std::uintptr_t __fastcall CButton_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t toggle,
                                            std::uint32_t mostDerived);
// ui/screen_element.cpp
std::uint32_t __fastcall CScreenElement_Destroy(void* self, void*);
void* __fastcall CScreenElement_Construct(void* self, void*);
// ui/ui_control_constructors.cpp
std::uintptr_t __fastcall CDialog_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t background,
                                            std::uint32_t mostDerived);
// ui/ui_control_destructors.cpp
std::uint32_t __fastcall CDialog_Destroy(std::uintptr_t self, void*);
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CDialog_SetCancelButton(std::uintptr_t self, void*, std::uint32_t button);
std::uint32_t __fastcall CDialog_SetDefaultButton(std::uintptr_t self, void*, std::uint32_t button);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenGroup_AddChild(ui::CScreenGroup* self, void*, std::uint32_t child);

namespace {

constexpr std::uintptr_t kElementConstruct = 0x00415610;  // CScreenElement::CScreenElement() (ours)
constexpr std::uintptr_t kElementDestroy = 0x004156b0;    // CScreenElement::~CScreenElement (ours)
constexpr std::uintptr_t kDialogConstruct = 0x00427850;   // CDialog::CDialog (ours)
constexpr std::uintptr_t kDialogDestroy = 0x0042a0a0;     // CDialog::~CDialog (ours)
constexpr std::uintptr_t kImageConstruct = 0x0041d7a0;    // CStaticImage::CStaticImage (ours)
S3RE_CODE_CONSTANT std::uintptr_t kImageDestroy = S3RE_CODE(0x0041d9b0, JmpThunk_41d9b0);      // ~CStaticImage (a jump to ~CScreenElement)
constexpr std::uintptr_t kButtonConstruct = 0x0041a830;   // CButton::CButton (ours)
constexpr std::uintptr_t kButtonDestroy = 0x00476ef0;     // CButton::vbase_destructor (ours)
constexpr std::uintptr_t kSetCancelButton = 0x00427930;   // CDialog::SetCancelButton (ours)
constexpr std::uintptr_t kSetDefaultButton = 0x00427920;  // CDialog::SetDefaultButton (ours)
constexpr std::uintptr_t kGroupAddChild = 0x00416f10;     // CScreenGroup::AddChild (ours)

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kGroupPart = 0x38;
constexpr std::size_t kGroupVbPtr = 0x3c;
constexpr std::size_t kImage = 0xc0;
constexpr std::size_t kDialogEnd = 0xc4;  // ~CDialog's `this`
constexpr std::size_t kButton = 0xe4;
constexpr std::size_t kButtonVbPtr = kButton + 4;
constexpr std::size_t kMode = 0x128;
constexpr std::size_t kElement = 0x158;
constexpr std::int32_t kVtorDispBase = 0x154;
constexpr std::uint32_t kModeValue = 2;  // probably CDialog's result mode
constexpr LONG kScreenWidth = 800;
constexpr LONG kScreenHeight = 600;
constexpr std::int32_t kPictureStep = 8;

std::uint32_t& Field(std::uintptr_t self, std::size_t offset) {
    return *reinterpret_cast<std::uint32_t*>(self + offset);  // raw-ok: the dialog's own fields
}

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);

template <typename F>
void Call0(F fn, std::uintptr_t self) {
    reinterpret_cast<Thiscall0>(fn)(self, nullptr);
}
template <typename F>
void Call1(F fn, std::uintptr_t self, std::uintptr_t a) {
    reinterpret_cast<Thiscall1>(fn)(self, nullptr, static_cast<std::uint32_t>(a));
}

std::int32_t Displacement(std::uintptr_t vbptrAt) {
    return reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(Field(vbptrAt, 0)))[1];
}

void Unwind(std::uintptr_t self, int state, bool builtBase) {
    if (state >= 3) {
        Call0(S3RE_CALL(kButtonDestroy, msvc6::CompleteDestructor_476ef0), self + kButton);
    }
    if (state >= 2) {
        Call0(kImageDestroy, self + kImage);
    }
    if (state >= 1) {
        Call0(S3RE_CALL(kDialogDestroy, CDialog_Destroy), self + kDialogEnd);
    }
    if (state >= 0 && builtBase) {
        Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), self + kElement);
    }
}

}  // namespace

std::uintptr_t __fastcall CCampaignEndDialog_Construct(std::uintptr_t self, void* edx, std::uint32_t a,
                                                       std::uint32_t b, std::int32_t picture,
                                                       std::uint32_t mostDerived);
using CampaignEndConstructFn = decltype(&CCampaignEndDialog_Construct);

S3RE_HOOK(0x00476d60, CCampaignEndDialog_Construct, CampaignEndConstructFn, Original_CCampaignEndDialog_Construct,
          CCampaignEndDialog_Construct);

// Purpose: Builds the screen shown when a campaign is finished: a full-screen
// picture (chosen by `picture` / 8) covered by one invisible button that
// closes the dialog.
std::uintptr_t __fastcall CCampaignEndDialog_Construct(std::uintptr_t self, void*, std::uint32_t, std::uint32_t,
                                                       std::int32_t picture, std::uint32_t mostDerived) {
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            Field(self, kElementVbPtr) = vbtables::kCCampaignEndDialog;
            Field(self, kGroupVbPtr) = vbtables::kCCampaignEndDialog_group;
            Call0(S3RE_CALL(kElementConstruct, CScreenElement_Construct), self + kElement);
            builtBase = true;
            state = 0;
        }
        const RECT screen{0, 0, kScreenWidth, kScreenHeight};
        S3RE_CALL(kDialogConstruct, CDialog_Construct)(self, nullptr, screen, 0, 0);
        state = 1;
        S3RE_CALL(kImageConstruct, CStaticImage_Construct)(
            reinterpret_cast<StaticFrameFields*>(self + kImage), nullptr,
            static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&screen)),
            static_cast<std::uint32_t>(g_campaignEndPictures.get()[picture / kPictureStep]));
        state = 2;
        S3RE_CALL(kButtonConstruct, CButton_Construct)(self + kButton, nullptr, screen, 0, 1);
        state = 3;
        Field(self, 0) = vtables::kCCampaignEndDialog;
        Field(self, kGroupPart) = vtables::kCCampaignEndDialog_group;
        Field(self, kElementVbPtr + static_cast<std::size_t>(Displacement(self + kElementVbPtr))) =
            vtables::kCCampaignEndDialog_element;
        const std::int32_t displacement = Displacement(self + kElementVbPtr);
        Field(self, static_cast<std::size_t>(displacement)) = static_cast<std::uint32_t>(displacement - kVtorDispBase);
        Field(self, kMode) = kModeValue;
        const std::uintptr_t button = self + kButton;
        Call1(S3RE_CALL(kSetCancelButton, CDialog_SetCancelButton), self, button);
        Call1(S3RE_CALL(kSetDefaultButton, CDialog_SetDefaultButton), self, button);
        Call1(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), self + kGroupPart, self + kImage);
        // 0x476ead: the button's element (null for a null button).
        const std::uintptr_t buttonElement =
            button == 0 ? 0 : self + kButtonVbPtr + static_cast<std::size_t>(Displacement(self + kButtonVbPtr));
        Call1(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), self + kGroupPart, buttonElement);
    } __finally {
        if (AbnormalTermination()) {
            Unwind(self, state, builtBase);
        }
    }
    return self;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): every callee a recording stub; the
// element's vbtable either the class's own (most derived) or one in the
// buffer, the button's vbptr one in the buffer. One case in three makes the
// n-th recorded call throw a game exception (Win32::ThrowOutOfMemory, real):
// the unwind actions are compared through the destructor stubs' calls.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uintptr_t kThrowOutOfMemory = 0x00610960;

int g_calls = 0;
int g_throwAt = -1;

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    if (g_calls++ == g_throwAt) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)("x", "y", 1);
    }
    return (call.callee * 2654435761u) ^ call.self;
}

std::uint32_t __fastcall DialogStub(std::uint32_t self, void*, RECT rect, std::uint32_t background,
                                    std::uint32_t mostDerived) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     background, mostDerived};
    return kit::Record(kDialogConstruct, self, values, 6, false);
}
std::uint32_t __fastcall ImageStub(std::uint32_t self, void*, const RECT* rect, std::uint32_t image) {
    const std::uint32_t values[5] = {static_cast<std::uint32_t>(rect->left), static_cast<std::uint32_t>(rect->top),
                                     static_cast<std::uint32_t>(rect->right),
                                     static_cast<std::uint32_t>(rect->bottom), image};
    return kit::Record(kImageConstruct, self, values, 5, false);
}
std::uint32_t __fastcall ButtonStub(std::uint32_t self, void*, RECT rect, std::uint32_t toggle,
                                    std::uint32_t mostDerived) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     toggle, mostDerived};
    return kit::Record(kButtonConstruct, self, values, 6, false);
}

template <typename Fn>
std::uint32_t Catching(Fn fn) {
    test::CaughtException caught;
    __try {
        fn();
    } __except (test::CatchGameException(GetExceptionInformation(), &caught)) {
        return 0xdead;
    }
    return 0;
}

void Setup(test::Rng& r, std::uint8_t* b) {
    if (r.Chance(1, 2)) {
        kit::Put(b, kThis + kElementVbPtr, vbtables::kCCampaignEndDialog);
    } else {
        kit::VbPtr(b, kThis + kElementVbPtr, static_cast<std::int32_t>(kElement - kElementVbPtr), 2);
    }
    kit::FakeObject(b, kThis + kElement);
    kit::VbPtr(b, kThis + kButtonVbPtr, 0x40, 3);
}

struct Args {
    std::uint32_t a, b, most;
    std::int32_t picture;
    int throwAt;
};
Args Draw(test::Rng& r) {
    Args args{};
    args.a = r.Next32();
    args.b = r.Next32();
    args.picture = r.Range(-7, 63);
    args.most = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
    args.throwAt = r.Chance(1, 3) ? static_cast<int>(r.Below(9)) : -1;
    return args;
}

void CompareAll(test::Context& ctx, CampaignEndConstructFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kElementConstruct, 0>()
        .This<kElementDestroy, 0>()
        .This<kDialogDestroy, 0>()
        .This<kImageDestroy, 0>()
        .This<kButtonDestroy, 0>()
        .This<kSetCancelButton, 1>()
        .This<kSetDefaultButton, 1>()
        .This<kGroupAddChild, 1>();
    test::ScopedJump dialog(kDialogConstruct, reinterpret_cast<const void*>(&DialogStub));
    test::ScopedJump image(kImageConstruct, reinterpret_cast<const void*>(&ImageStub));
    test::ScopedJump button(kButtonConstruct, reinterpret_cast<const void*>(&ButtonStub));
    kit::Compare(
        ctx, "CCampaignEndDialog", cases, Setup,
        [](std::uintptr_t base, test::Rng& r) {
            const Args args = Draw(r);
            g_calls = 0;
            g_throwAt = args.throwAt;
            std::uintptr_t eax = 0;
            const std::uint32_t threw = Catching([&] {
                eax = Original_CCampaignEndDialog_Construct(base + kThis, nullptr, args.a, args.b, args.picture,
                                                            args.most);
            });
            return threw != 0 ? threw : static_cast<std::uint32_t>(eax);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const Args args = Draw(r);
            g_calls = 0;
            g_throwAt = args.throwAt;
            std::uintptr_t eax = 0;
            const std::uint32_t threw =
                Catching([&] { eax = ours(base + kThis, nullptr, args.a, args.b, args.picture, args.most); });
            return threw != 0 ? threw : static_cast<std::uint32_t>(eax);
        },
        0xffffffffu, &Effect);
}

// Wrong: the mode (+0x128) not 2.
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                         std::int32_t picture, std::uint32_t mostDerived) {
    const std::uintptr_t result = CCampaignEndDialog_Construct(self, edx, a, b, picture, mostDerived);
    Field(self, kMode) = 3;
    return result;
}

}  // namespace

S3RE_TEST(CampaignEndDialog_MatchOriginal) {
    CompareAll(ctx, &CCampaignEndDialog_Construct, 400);
}

S3RE_TEST(CampaignEndDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
