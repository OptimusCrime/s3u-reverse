// Menus::priv::CCreditsDialog::CCreditsDialog (0x004923d0;
// Dirk\netdialogs.cpp, wip/r19-part5). thiscall (graphics, mostDerived)
// ret 8. EAX = this.
//
//   most derived: vbptrs +4 = 0x65831c, +0x3c = 0x658314, the virtual base
//     CScreenElement() 0x415610 at +0x1a8 (EH state 0);
//   background = *graphics->GuiImagePointer(0x2001d) (0x5fac70; group 2,
//     frame 29), CDialog(rect {0, 0, 800, 600} (Lobby_ScaleBy4 0x44c450 of
//     {0, 0, 200, 150}), background, not most derived) 0x427850 (state 1);
//   CreditsView() 0x5a3fa0 at +0xc0 (state 2);
//   CButton(rect {0, 0, 800, 600}, toggle 0, most derived 1) 0x41a830 at
//     +0x134 (state 3): one button over the whole screen;
//   the vtables (+0 0x658310, +0x38 0x658304, the element 0x658280) and the
//     vtordisp before the element (displacement - 0x1a4);
//   CreditsView::Init(the element's surface (Dialog::Surface 0x416870))
//     0x5a3fc0; +0x178 = 1; SetDefaultButton / SetCancelButton (0x427920 /
//     0x427930) with the button; the group part's AddChild (0x416f10) with
//     the button's element (its vbptr +0x138, entry [1]; null for a null
//     button, which can't happen). The credits view is not a child.
//   Finally the CD audio plays track 10 (GameConfig::GfxGroup61 0x413be0
//     set) or track 12 (CCDAudio::Play 0x615ea0, from = to).
// Unwinding (funcinfo 0x67a2b8): state 3 ~CButton (vbase destructor
// 0x476ef0 on +0x134), 2 ~CreditsView (0x492590 on +0xc0), 1 ~CDialog
// (0x42a0a0 on +0xc4), 0 with the base built ~CScreenElement (0x4156b0 on
// +0x1a8). Ours does the same in a __finally.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/ui/credits_text.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/member_test_kit.h"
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

namespace s3re::game::credits {
// Our replacements called here (S3RE_CALL, game/call.h).
// ui/credits_layout.cpp
void* __fastcall Credits_CreditsView_Construct(void* self, void*);
// ui/credits_view.cpp
std::uint32_t __fastcall Credits_CreditsView_Init(CreditsView* self, void*, game::framework::CSurface* surface);
}  // namespace s3re::game::credits

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
std::uint32_t __fastcall CGraphicsData_GuiImagePointer(void* self, void*, std::uint32_t out, std::uint32_t id);
// framework/game_config.cpp
std::uint32_t __fastcall GameConfig_GfxGroup61(const GameConfig* self, void*);
// framework/win32_cdaudio.cpp
std::uint32_t __fastcall Win32_CCDAudio_Play(void* self, void*, std::uint32_t from, std::uint32_t to);
// ui/controls.cpp
std::uintptr_t __fastcall CButton_Construct(std::uintptr_t self, void*, RECT rect, std::uint32_t toggle,
                                            std::uint32_t mostDerived);
// ui/menu_dialog_destructors.cpp
std::uint32_t __fastcall CreditsView_Destroy(std::uintptr_t self, void*);
// ui/screen_element.cpp
std::uint32_t __cdecl Dialog_Surface();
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
std::uint32_t __fastcall CScreenGroup_AddChild(std::uintptr_t self, void*, std::uint32_t child);

namespace {

constexpr std::uintptr_t kElementConstruct = 0x00415610;   // CScreenElement::CScreenElement() (ours)
constexpr std::uintptr_t kElementDestroy = 0x004156b0;     // CScreenElement::~CScreenElement (ours)
constexpr std::uintptr_t kGuiImagePointer = 0x005fac70;    // CGraphicsData::GuiImagePointer (ours)
constexpr std::uintptr_t kDialogConstruct = 0x00427850;    // CDialog::CDialog (ours)
constexpr std::uintptr_t kDialogDestroy = 0x0042a0a0;      // CDialog::~CDialog (ours)
constexpr std::uintptr_t kViewConstruct = 0x005a3fa0;      // Credits::CreditsView::CreditsView (ours)
constexpr std::uintptr_t kViewDestroy = 0x00492590;        // Credits::CreditsView::~CreditsView (ours)
constexpr std::uintptr_t kViewInit = 0x005a3fc0;           // Credits::CreditsView::Init (ours)
constexpr std::uintptr_t kButtonConstruct = 0x0041a830;    // CButton::CButton (ours)
constexpr std::uintptr_t kButtonDestroy = 0x00476ef0;      // CButton::vbase_destructor (ours)
constexpr std::uintptr_t kSurface = 0x00416870;            // Dialog::Surface (ours)
constexpr std::uintptr_t kSetDefaultButton = 0x00427920;   // CDialog::SetDefaultButton (ours)
constexpr std::uintptr_t kSetCancelButton = 0x00427930;    // CDialog::SetCancelButton (ours)
constexpr std::uintptr_t kGroupAddChild = 0x00416f10;      // CScreenGroup::AddChild (ours)
constexpr std::uintptr_t kGfxGroup61 = 0x00413be0;         // GameConfig::GfxGroup61 (ours)
constexpr std::uintptr_t kCdAudioPlay = 0x00615ea0;        // Win32::CCDAudio::Play (ours)

constexpr std::size_t kElementVbPtr = 0x04;
constexpr std::size_t kGroupPart = 0x38;
constexpr std::size_t kGroupVbPtr = 0x3c;
constexpr std::size_t kView = 0xc0;
constexpr std::size_t kDialogEnd = 0xc4;  // ~CDialog's `this`
constexpr std::size_t kButton = 0x134;
constexpr std::size_t kButtonVbPtr = kButton + 4;
constexpr std::size_t kMode = 0x178;
constexpr std::size_t kElement = 0x1a8;
constexpr std::int32_t kVtorDispBase = 0x1a4;
constexpr std::uint32_t kModeValue = 1;          // probably CDialog's result mode
constexpr std::uint32_t kBackgroundImage = 0x2001d;  // GUI group 2, frame 29
constexpr LONG kScreenWidth = 800;
constexpr LONG kScreenHeight = 600;
constexpr std::uint32_t kTrackWithGroup61 = 10;  // CD track when GFX group 61 is the second table
constexpr std::uint32_t kTrackDefault = 12;

std::uint32_t& Field(std::uintptr_t self, std::size_t offset) {
    return *reinterpret_cast<std::uint32_t*>(self + offset);  // raw-ok: the dialog's own fields
}

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);

template <typename F>
std::uint32_t Call0(F fn, std::uintptr_t self) {
    return reinterpret_cast<Thiscall0>(fn)(self, nullptr);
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
        Call0(S3RE_CALL(kViewDestroy, CreditsView_Destroy), self + kView);
    }
    if (state >= 1) {
        Call0(S3RE_CALL(kDialogDestroy, CDialog_Destroy), self + kDialogEnd);
    }
    if (state >= 0 && builtBase) {
        Call0(S3RE_CALL(kElementDestroy, CScreenElement_Destroy), self + kElement);
    }
}

}  // namespace

std::uintptr_t __fastcall CCreditsDialog_Construct(std::uintptr_t self, void* edx, std::uintptr_t graphics,
                                                   std::uint32_t mostDerived);
using CreditsDialogConstructFn = decltype(&CCreditsDialog_Construct);

S3RE_HOOK(0x004923d0, CCreditsDialog_Construct, CreditsDialogConstructFn, Original_CCreditsDialog_Construct,
          CCreditsDialog_Construct);

// Purpose: Builds the credits screen: a full-screen background with the
// scrolling credits view, one invisible button over the whole screen that
// closes it, and starts the credits music on the CD audio.
std::uintptr_t __fastcall CCreditsDialog_Construct(std::uintptr_t self, void*, std::uintptr_t graphics,
                                                   std::uint32_t mostDerived) {
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            Field(self, kElementVbPtr) = vbtables::kCCreditsDialog;
            Field(self, kGroupVbPtr) = vbtables::kCCreditsDialog_group;
            Call0(S3RE_CALL(kElementConstruct, CScreenElement_Construct), self + kElement);
            builtBase = true;
            state = 0;
        }
        std::uint32_t background = 0;
        const std::uint32_t* image = reinterpret_cast<const std::uint32_t*>(
            static_cast<std::uintptr_t>(S3RE_CALL(kGuiImagePointer, CGraphicsData_GuiImagePointer)(
                reinterpret_cast<void*>(graphics), nullptr,
                static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(&background)), kBackgroundImage)));
        const RECT screen{0, 0, kScreenWidth, kScreenHeight};
        S3RE_CALL(kDialogConstruct, CDialog_Construct)(self, nullptr, screen, *image, 0);
        state = 1;
        Call0(S3RE_CALL(kViewConstruct, game::credits::Credits_CreditsView_Construct), self + kView);
        state = 2;
        S3RE_CALL(kButtonConstruct, CButton_Construct)(self + kButton, nullptr, screen, 0, 1);
        state = 3;
        Field(self, 0) = vtables::kCCreditsDialog;
        Field(self, kGroupPart) = vtables::kCCreditsDialog_group;
        Field(self, kElementVbPtr + static_cast<std::size_t>(Displacement(self + kElementVbPtr))) =
            vtables::kCCreditsDialog_element;
        const std::int32_t displacement = Displacement(self + kElementVbPtr);
        Field(self, static_cast<std::size_t>(displacement)) = static_cast<std::uint32_t>(displacement - kVtorDispBase);
        const std::uintptr_t surface =
            Call0(S3RE_CALL(kSurface, Dialog_Surface),
                  self + kElementVbPtr + static_cast<std::size_t>(Displacement(self + kElementVbPtr)));
        Call1(S3RE_CALL(kViewInit, game::credits::Credits_CreditsView_Init), self + kView, surface);
        Field(self, kMode) = kModeValue;
        const std::uintptr_t button = self + kButton;
        Call1(S3RE_CALL(kSetDefaultButton, CDialog_SetDefaultButton), self, button);
        Call1(S3RE_CALL(kSetCancelButton, CDialog_SetCancelButton), self, button);
        // 0x492536: the button's element (null for a null button).
        const std::uintptr_t buttonElement =
            button == 0 ? 0 : self + kButtonVbPtr + static_cast<std::size_t>(Displacement(self + kButtonVbPtr));
        Call1(S3RE_CALL(kGroupAddChild, CScreenGroup_AddChild), self + kGroupPart, buttonElement);
        // 0x492556: the credits music.
        const bool group61 = (Call0(S3RE_CALL(kGfxGroup61, GameConfig_GfxGroup61), g_config.address()) & 0xff) != 0;
        const std::uint32_t track = group61 ? kTrackWithGroup61 : kTrackDefault;
        S3RE_CALL(kCdAudioPlay, Win32_CCDAudio_Play)(reinterpret_cast<void*>(g_cdAudio.address()), nullptr, track,
                                                     track);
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
constexpr std::size_t kGraphics = 0x3000;  // the graphics object (only passed on)

int g_calls = 0;
int g_throwAt = -1;

std::uint32_t Effect(const kit::Call& call, const std::uint32_t*) {
    if (g_calls++ == g_throwAt) {
        S3RE_CALL(kThrowOutOfMemory, Win32_ThrowOutOfMemory)("x", "y", 1);
    }
    return (call.callee * 2654435761u) ^ call.self;
}

std::uint32_t __fastcall GuiImageStub(std::uint32_t self, void*, std::uint32_t out, std::uint32_t id) {
    const std::uint32_t values[2] = {out, id};
    *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(out)) =
        kit::Record(kGuiImagePointer, self, values, 2, false);
    return out;
}
std::uint32_t __fastcall DialogStub(std::uint32_t self, void*, RECT rect, std::uint32_t background,
                                    std::uint32_t mostDerived) {
    const std::uint32_t values[6] = {static_cast<std::uint32_t>(rect.left), static_cast<std::uint32_t>(rect.top),
                                     static_cast<std::uint32_t>(rect.right), static_cast<std::uint32_t>(rect.bottom),
                                     background, mostDerived};
    return kit::Record(kDialogConstruct, self, values, 6, false);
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
        kit::Put(b, kThis + kElementVbPtr, vbtables::kCCreditsDialog);
    } else {
        kit::VbPtr(b, kThis + kElementVbPtr, static_cast<std::int32_t>(kElement - kElementVbPtr), 2);
    }
    kit::FakeObject(b, kThis + kElement);
    kit::VbPtr(b, kThis + kButtonVbPtr, 0x40, 3);
}

struct Args {
    std::uint32_t most;
    int throwAt;
};
Args Draw(test::Rng& r) {
    Args args{};
    args.most = r.Chance(1, 4) ? 0 : 1 + r.Below(0x300);
    args.throwAt = r.Chance(1, 3) ? static_cast<int>(r.Below(14)) : -1;
    return args;
}

void CompareAll(test::Context& ctx, CreditsDialogConstructFn ours, int cases) {
    kit::Stubs stubs;
    stubs.This<kElementConstruct, 0>()
        .This<kElementDestroy, 0>()
        .This<kDialogDestroy, 0>()
        .This<kViewConstruct, 0>()
        .This<kViewDestroy, 0>()
        .This<kButtonDestroy, 0>()
        .This<kSurface, 0>()
        .This<kViewInit, 1>()
        .This<kSetDefaultButton, 1>()
        .This<kSetCancelButton, 1>()
        .This<kGroupAddChild, 1>()
        .This<kGfxGroup61, 0>()
        .This<kCdAudioPlay, 2>();
    test::ScopedJump image(kGuiImagePointer, reinterpret_cast<const void*>(&GuiImageStub));
    test::ScopedJump dialog(kDialogConstruct, reinterpret_cast<const void*>(&DialogStub));
    test::ScopedJump button(kButtonConstruct, reinterpret_cast<const void*>(&ButtonStub));
    kit::Compare(
        ctx, "CCreditsDialog", cases, Setup,
        [](std::uintptr_t base, test::Rng& r) {
            const Args args = Draw(r);
            g_calls = 0;
            g_throwAt = args.throwAt;
            std::uintptr_t eax = 0;
            const std::uint32_t threw = Catching([&] {
                eax = Original_CCreditsDialog_Construct(base + kThis, nullptr, base + kGraphics, args.most);
            });
            return threw != 0 ? threw : static_cast<std::uint32_t>(eax);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const Args args = Draw(r);
            g_calls = 0;
            g_throwAt = args.throwAt;
            std::uintptr_t eax = 0;
            const std::uint32_t threw =
                Catching([&] { eax = ours(base + kThis, nullptr, base + kGraphics, args.most); });
            return threw != 0 ? threw : static_cast<std::uint32_t>(eax);
        },
        0xffffffffu, &Effect);
}

// Wrong: the mode (+0x178) not 1.
std::uintptr_t __fastcall WrongConstruct(std::uintptr_t self, void* edx, std::uintptr_t graphics,
                                         std::uint32_t mostDerived) {
    const std::uintptr_t result = CCreditsDialog_Construct(self, edx, graphics, mostDerived);
    Field(self, kMode) = 2;
    return result;
}

}  // namespace

S3RE_TEST(CreditsDialog_MatchOriginal) {
    CompareAll(ctx, &CCreditsDialog_Construct, 400);
}

S3RE_TEST(CreditsDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
