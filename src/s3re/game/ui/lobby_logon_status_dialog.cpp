// Menus::priv::CLogonStatusDialog::CLogonStatusDialog (0x0043a5a0;
// Dirk\LobbyDialogs.cpp, r20-part1). thiscall (graphics, drawThread,
// sharedData, const string* name, const string* password, bool newPlayer,
// bool remember, mostDerived) ret 0x20. EAX = this. Only caller
// CLogonDialog::LogOn 0x43a130 (operator new 0x244). The dialog shown while
// the game logs on to the internet lobby: a status text and a Cancel
// button; it starts the connection itself.
//
//   most derived: vbptrs +4 = 0x656d20, +0x3c = 0x656d18, the virtual base
//     CScreenElement() 0x415610 at +0x224;
//   CDialog(rect, background, not most derived) 0x427850 with the rect
//     ScaleBy4(50, 40, 150, 90) (0x44c450 into a local, passed by value) and
//     the background GuiImagePointer(0x20010) 0x5fac70 of `graphics` (its
//     result written into the mostDerived argument's slot);
//   +0xc0 sharedData (CMenuSharedData*), +0xc4 graphics, +0xc8 drawThread,
//     +0xcc state = 0, +0xd0 = timeGetTime();
//   +0xd4 a WCValSortedVector<String> (WCBareVectorBase(10) 0x428c10, +0x14
//     = 0, +0x18 = 5, vtable 0x656d04);
//   +0xf0 newPlayer, +0xf1 remember (bytes);
//   +0xf4 name: allocator byte = newPlayer's, _Tidy(false) 0x402170,
//     assign(*name, 0, npos) 0x401d60; +0x104 password: the same with the
//     _Tidy inlined;
//   +0x114 a CStaticText 0x41c680 (ScaleBy4(55, 45, 145, 75), text 0x9005f,
//     0x24), +0x158 a CTextButton 0x41b640 (ScaleBy4(120, 79, 145, 85),
//     text 0x90060 "Cancel", 0, 0x20001, 1);
//   two member functors (vtable 0x656cfc): +0x1f0 {this, OnPoll 0x43adb0},
//     +0x208 {this, 0x43ada0 (Close(1))}; the vtables (+0 0x656cf4, +0x38
//     0x656ce8, the element 0x656c64) and the vtordisp before the element
//     (displacement - 0x220); the button's action +0x190 = &functor 0x208,
//     the poll functor +0x160 = &functor 0x1f0;
//   the text's SetFormat(0x10) 0x41ca50; AddChild 0x416f10 of the text and
//     the button's element to the group part +0x38;
//   under the shared data's lock (GetLock 0x4672d0, CLock 0x60da00 /
//     ~CLock 0x60da20, the lock object in the remember argument's slot):
//     sharedData+0x13c = name (inlined assign(x, 0, npos)),
//     ConnectToLobby 0x4676e0, state = 1, +0xd0 = timeGetTime();
//   the text shows text 0x90061 (TextAddress 0x5faaa0 (id, -1);
//     CStaticText::SetText 0x41c810 with a string by value, a copy of the
//     text or empty when there is none).
//
// Difference from the original (docs/todo/known-differences.md): the
// label's allocator byte is the low byte of a stack address, as the SetText
// argument's (never read; ours 0).
//
// Unwinding (funcinfo 0x6342a1, states 0..0xa): the members built so far, the CDialog
// part and, most derived, the element, as the C++ compiler does for ours.

#include "game/call.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/ui/built_dialog_test_kit.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace s3re::watcom {
// watcom/vectors_*.cpp
VectorBase* __fastcall BareVectorConstructor_428c10(VectorBase* self, void*, std::uint32_t capacity);
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

constexpr std::uint32_t kBackground = 0x20010;
constexpr std::uint32_t kServersCapacity = 10;
constexpr std::uint32_t kServersGrow = 5;
constexpr std::uint32_t kStatusText = 0x9005f;  // raw-ok: text id
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kCancelText = 0x90060;  // raw-ok: text id
constexpr std::uint32_t kButtonGfx = 0x20001;
constexpr std::uint32_t kTextFormat = 0x10;
constexpr std::uint32_t kConnectingText = 0x90061;  // raw-ok: text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kStateStart = 0;
constexpr std::uint32_t kStateConnecting = 1;

std::uint32_t Now() { return g_importTimeGetTime.get()(); }

}  // namespace

ServerNames::ServerNames() {
    S3RE_CALL(0x00428c10, watcom::BareVectorConstructor_428c10)(static_cast<watcom::VectorBase*>(this), nullptr,
                                                                kServersCapacity);
    length = 0;
    grow = kServersGrow;
    vtable = vtables::kWCValSortedVector_String;
}

CLogonStatusDialog::CLogonStatusDialog(gfx::CGraphicsData* graphicsData, menus::CDrawThread* drawThread,
                                       MenuSharedData* sharedData, const msvc6::String* nameText,
                                       const msvc6::String* passwordText, std::uint8_t newPlayer,
                                       std::uint8_t rememberLogin)
    : CScreenElement((S3RE_ORIGINAL_VBTABLE(static_cast<CScreenGroup*>(this), ui::kVbptrOffset, kCLogonStatusDialog_group),
                      S3RE_ORIGINAL_VBTABLE(this, ui::kVbptrOffset, kCLogonStatusDialog))),
      CDialog(Scaled(50, 40, 150, 90), ui::build::GuiImage(graphicsData, kBackground)),
      shared(sharedData),
      graphics(graphicsData),
      draw_thread(drawThread),
      state(kStateStart),
      state_time(Now()),
      new_player(newPlayer),
      remember(rememberLogin),
      name(nameText, newPlayer),
      password(passwordText, newPlayer),
      status_text(Place{Scaled(55, 45, 145, 75)}, kStatusText, kTextFlags),
      cancel_button(Place{Scaled(120, 79, 145, 85)}, kCancelText, 0, kButtonGfx),
      poll_functor(this, S3RE_CALL(0x0043adb0, ui::CLogonStatusDialog_OnPoll)),
      cancel_functor(this, S3RE_CALL(0x0043ada0, CLogonStatusDialog_OnCancel)) {
    S3RE_PART_FUNCTION("@CLogonStatusDialog_ConstructPart@40");
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCLogonStatusDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCLogonStatusDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCLogonStatusDialog_element);
    cancel_button.click_functor = &cancel_functor;
    cancel_button.timer_functor = &poll_functor;
    status_text.SetFormat(kTextFormat);
    CScreenGroup::AddChild(&status_text);
    CScreenGroup::AddChild(cancel_button.Element());

    // 0x43a828: the log-on name, the connection, state 1 with its time.
    WithSharedLock(shared, [this] {
        shared->player_name.AssignSubstr(&name, 0, msvc6::detail::Npos());
        shared->ConnectToLobby();
        state = kStateConnecting;
        state_time = Now();
    });
    SetLabel(status_text, graphics->TextAddress(kConnectingText, kAnyVariant));
}

}  // namespace s3re::game

namespace s3re::game::ui {

using msvc6::String;

extern "C" CLogonStatusDialog* __fastcall CLogonStatusDialog_ConstructPart(
    CLogonStatusDialog* self, void* edx, gfx::CGraphicsData* graphics, menus::CDrawThread* drawThread, MenuSharedData* sharedData, const String* name,
    const String* password, std::uint32_t newPlayer, std::uint32_t remember, std::uint32_t mostDerived) noexcept(false);

// Purpose: Builds the dialog shown while the game logs on to the internet
// lobby (a status text and Cancel) and starts the connection with the
// player's name.
s3re::game::CLogonStatusDialog* __fastcall CLogonStatusDialog_Construct(
    CLogonStatusDialog* dialog, void*, gfx::CGraphicsData* graphics, menus::CDrawThread* drawThread, MenuSharedData* sharedData, const String* name,
    const String* password, std::uint32_t newPlayer, std::uint32_t remember, std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CLogonStatusDialog_ConstructPart(dialog, nullptr, graphics, drawThread, sharedData, name, password,
                                                newPlayer, remember, mostDerived);
    });
}

S3RE_HOOK(0x0043a5a0, CLogonStatusDialog_Construct, decltype(&CLogonStatusDialog_Construct), Original_CLogonStatusDialog_Construct,
          CLogonStatusDialog_Construct);

#if S3RE_WITH_TESTS
namespace {

namespace kit = ui::kit;

constexpr std::size_t kGraphics = 0x0100;  // the graphics data and the thread (only passed on)
constexpr std::size_t kName = 0x0140;      // the strings' texts are in kit::MakeString's slots
constexpr std::size_t kPassword = 0x0150;
constexpr std::size_t kShared = 0x0800;    // the shared data

// The lock is a local variable of the constructor: its address is not recorded.
std::uint32_t __fastcall LockStub(std::uint32_t self, void*, std::uint32_t section) {
    kit::Record(0x0060da00, 0, &section, 1, false);
    return self;
}
std::uint32_t __fastcall UnlockStub(std::uint32_t, void*) { return kit::Record(0x0060da20, 0, nullptr, 0); }

void Compare(test::Context& ctx, decltype(&CLogonStatusDialog_Construct) ours, int cases) {
    kit::Stubs stubs;
    stubs.This<0x004672d0, 0>()  // CMenuSharedData::GetLock
        .This<0x004676e0, 0>();  // CMenuSharedData::ConnectToLobby
    const test::ScopedJump lock(0x0060da00, reinterpret_cast<const void*>(&LockStub));
    const test::ScopedJump unlock(0x0060da20, reinterpret_cast<const void*>(&UnlockStub));
    const auto with = [](decltype(&CLogonStatusDialog_Construct) fn) {
        return [fn](CLogonStatusDialog* dialog, test::Rng& r, std::uint32_t mostDerived) {
            const std::uintptr_t base = kit::Current().base;
            auto* const buffer = reinterpret_cast<std::uint8_t*>(base);
            kit::MakeString(r, buffer, *reinterpret_cast<String*>(base + kName), 0);
            kit::MakeString(r, buffer, *reinterpret_cast<String*>(base + kPassword), 1);
            auto* shared = reinterpret_cast<MenuSharedData*>(base + kShared);
            kit::MakeString(r, buffer, shared->player_name, 2);
            if (r.Chance(1, 8)) {  // its name is the dialog's own copy (the assignment to itself)
                shared = reinterpret_cast<MenuSharedData*>(reinterpret_cast<std::uintptr_t>(&dialog->name) -
                                                           offsetof(MenuSharedData, player_name));
            }
            // The password: sometimes the name's string itself.
            const std::uintptr_t password = base + (r.Chance(1, 8) ? kName : kPassword);
            const std::uint32_t newPlayer = r.Next32();
            const std::uint32_t remember = r.Next32();
            return fn(dialog, nullptr, reinterpret_cast<gfx::CGraphicsData*>(base + kGraphics),
                      reinterpret_cast<menus::CDrawThread*>(base + kGraphics + 0x10), shared,
                      reinterpret_cast<const String*>(base + kName), reinterpret_cast<const String*>(password),
                      newPlayer, remember, mostDerived);
        };
    };
    kit::CompareDialogConstructors<CLogonStatusDialog>(
        ctx, "CLogonStatusDialog", cases, 35, vbtables::kCLogonStatusDialog, vbtables::kCLogonStatusDialog_group,
        with(Original_CLogonStatusDialog_Construct), with(ours),
        [](CLogonStatusDialog* dialog) { dialog->status_text.text.allocator = 0; });  // a stack byte, see above
}

// Wrong: the remember flag lands in the newPlayer byte too.
CLogonStatusDialog* __fastcall WrongConstruct(
    CLogonStatusDialog* self, void* edx, gfx::CGraphicsData* graphics, menus::CDrawThread* drawThread, MenuSharedData* sharedData, const String* name,
    const String* password, std::uint32_t newPlayer, std::uint32_t remember, std::uint32_t mostDerived) {
    CLogonStatusDialog* const result = CLogonStatusDialog_Construct(self, edx, graphics, drawThread, sharedData, name,
                                                                    password, newPlayer, remember, mostDerived);
    self->new_player = static_cast<std::uint8_t>(remember);
    return result;
}

}  // namespace

S3RE_TEST(LobbyLogonStatusDialog_MatchOriginal) {
    kit::g_dialogsThrown = 0;
    Compare(ctx, &CLogonStatusDialog_Construct, 1000);
    S3RE_EXPECT(kit::g_dialogsThrown > 100);
}

S3RE_TEST(LobbyLogonStatusDialog_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongConstruct, 100);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game::ui
