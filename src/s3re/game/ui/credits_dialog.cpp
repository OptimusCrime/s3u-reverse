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

#include "game/framework/win32_cdaudio_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/controls_layout.h"
#include "game/ui/ui_control_fields.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/dialog_destruction.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/ui/credits_text.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/screen_element_layout.h"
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
s3re::game::credits::CreditsView* __fastcall Credits_CreditsView_Construct(s3re::game::credits::CreditsView* self, void*);
// ui/credits_view.cpp
std::uint32_t __fastcall Credits_CreditsView_Init(CreditsView* self, void*, game::framework::CSurface* surface);
}  // namespace s3re::game::credits

namespace s3re::game {
// Our replacement called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // framework/win32_errors.cpp

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/framework_small.cpp
// framework/game_config.cpp
// framework/win32_cdaudio.cpp
std::uint32_t __fastcall Win32_CCDAudio_Play(s3re::game::framework::CCDAudio* self, void*, std::uint32_t from, std::uint32_t to);
// ui/controls.cpp
// ui/menu_dialog_destructors.cpp
std::uint32_t __fastcall CreditsView_Destroy(s3re::game::credits::CreditsView* self, void*);
// ui/screen_element.cpp
framework::CSurface* __cdecl Dialog_Surface();
// ui/ui_control_constructors.cpp
// ui/ui_control_destructors.cpp
std::uint32_t __fastcall CDialog_Destroy(std::uintptr_t self, void*);
// ui/ui_dialog_setters.cpp
// ui/ui_group_children.cpp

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
constexpr std::size_t kButton = offsetof(CCreditsDialog, close_button);
constexpr std::size_t kButtonVbPtr = kButton + 4;
constexpr std::size_t kElement = sizeof(CCreditsDialog) + 4;  // behind the vtordisp
constexpr std::uint32_t kModeValue = 1;          // probably CDialog's result mode
constexpr std::uint32_t kBackgroundImage = 0x2001d;  // GUI group 2, frame 29
constexpr LONG kScreenWidth = 800;
constexpr LONG kScreenHeight = 600;
constexpr std::uint32_t kTrackWithGroup61 = 10;  // CD track when GFX group 61 is the second table
constexpr std::uint32_t kTrackDefault = 12;

namespace build = ui::build;
using build::Address;
using ui::CScreenElement;
using ui::StoreOwnVtables;

void Unwind(CCreditsDialog* dialog, int state, bool builtBase) {
    if (state >= 3) {
        ui::DestroyComplete(dialog->close_button);
    }
    if (state >= 2) {
        S3RE_CALL(kViewDestroy, CreditsView_Destroy)(reinterpret_cast<credits::CreditsView*>(&dialog->view), nullptr);
    }
    if (state >= 1) {
        dialog->ui::CDialog::Destroy();
    }
    if (state >= 0 && builtBase) {
        dialog->Element()->Destroy();
    }
}

}  // namespace

s3re::game::CCreditsDialog* __fastcall CCreditsDialog_Construct(s3re::game::CCreditsDialog* self, void* edx, gfx::CGraphicsData* graphics,
                                                   std::uint32_t mostDerived);
using CreditsDialogConstructFn = decltype(&CCreditsDialog_Construct);

S3RE_HOOK(0x004923d0, CCreditsDialog_Construct, decltype(&CCreditsDialog_Construct), Original_CCreditsDialog_Construct,
          CCreditsDialog_Construct);

// Purpose: Builds the credits screen: a full-screen background with the
// scrolling credits view, one invisible button over the whole screen that
// closes it, and starts the credits music on the CD audio.
s3re::game::CCreditsDialog* __fastcall CCreditsDialog_Construct(CCreditsDialog* dialog, void*, gfx::CGraphicsData* graphics,
                                                   std::uint32_t mostDerived) {
    volatile int state = -1;
    volatile bool builtBase = false;
    __try {
        if (mostDerived != 0) {
            build::StartMostDerived(dialog, vbtables::kCCreditsDialog, vbtables::kCCreditsDialog_group);
            builtBase = true;
            state = 0;
        }
        const std::uint32_t background =
            build::GuiImage(graphics, kBackgroundImage);
        const RECT screen{0, 0, kScreenWidth, kScreenHeight};
        dialog->CDialog::Construct(screen, background, 0);
        state = 1;
        S3RE_CALL(kViewConstruct, game::credits::Credits_CreditsView_Construct)(
            reinterpret_cast<s3re::game::credits::CreditsView*>(&dialog->view), nullptr);
        state = 2;
        dialog->close_button.Construct(screen, 0, 1);
        state = 3;
        StoreOwnVtables(dialog, vtables::kCCreditsDialog, vtables::kCCreditsDialog_group,
                        vtables::kCCreditsDialog_element);
        S3RE_CALL(kViewInit, game::credits::Credits_CreditsView_Init)(
            reinterpret_cast<credits::CreditsView*>(&dialog->view), nullptr,
            S3RE_CALL(kSurface, Dialog_Surface)());
        dialog->close_button.command_id = kModeValue;
        dialog->SetDefaultButton(Address(&dialog->close_button));
        dialog->SetCancelButton(Address(&dialog->close_button));
        dialog->AddChild(dialog->close_button.Element());
        // 0x492556: the credits music.
        const bool group61 = (g_config.get().GfxGroup61() & 0xff) != 0;
        const std::uint32_t track = group61 ? kTrackWithGroup61 : kTrackDefault;
        S3RE_CALL(kCdAudioPlay, Win32_CCDAudio_Play)(&g_cdAudio.get(), nullptr, track,
                                                     track);
    } __finally {
        if (AbnormalTermination()) {
            Unwind(dialog, state, builtBase);
        }
    }
    return dialog;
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
        .Cdecl<kSurface, 0>()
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
                eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(Original_CCreditsDialog_Construct(reinterpret_cast<s3re::game::CCreditsDialog*>(base + kThis), nullptr, reinterpret_cast<s3re::game::gfx::CGraphicsData*>(base + kGraphics), args.most)));
            });
            return threw != 0 ? threw : static_cast<std::uint32_t>(eax);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            const Args args = Draw(r);
            g_calls = 0;
            g_throwAt = args.throwAt;
            std::uintptr_t eax = 0;
            const std::uint32_t threw =
                Catching([&] { eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(ours(reinterpret_cast<s3re::game::CCreditsDialog*>(base + kThis), nullptr, reinterpret_cast<s3re::game::gfx::CGraphicsData*>(base + kGraphics), args.most))); });
            return threw != 0 ? threw : static_cast<std::uint32_t>(eax);
        },
        0xffffffffu, &Effect);
}

// Wrong: the mode (+0x178) not 1.
std::uintptr_t __fastcall WrongConstruct(CCreditsDialog* self, void* edx, gfx::CGraphicsData* graphics,
                                         std::uint32_t mostDerived) {
    const std::uintptr_t result = reinterpret_cast<std::uintptr_t>(CCreditsDialog_Construct(self, edx, graphics, mostDerived));
    reinterpret_cast<CCreditsDialog*>(self)->close_button.command_id = 2;
    return result;
}

}  // namespace

S3RE_TEST(CCreditsDialog_MatchOriginal) {
    CompareAll(ctx, &CCreditsDialog_Construct, 400);
}

S3RE_TEST(CCreditsDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, test::AnyFunction(&WrongConstruct), 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
