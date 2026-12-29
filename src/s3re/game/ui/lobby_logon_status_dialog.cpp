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
// Difference from the original (docs/known_differences.md): the
// label's allocator byte is the low byte of a stack address, as the SetText
// argument's (never read; ours 0).
//
// Unwinding (funcinfo 0x6342a1, states 0..0xa): the members built so far, the CDialog
// part and, most derived, the element, as the C++ compiler does for ours.

#include "game/call.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/menu_shared_lock.h"
#include "game/ui/control_building.h"
#include "game/ui/controls_layout.h"
#include "game/ui/dialog_builder.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "system/clock.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kBackground = 0x20010;
constexpr std::uint32_t kStatusText = 0x9005f;  // raw-ok: text id
constexpr std::uint32_t kTextFlags = 0x24;
constexpr std::uint32_t kCancelText = 0x90060;  // raw-ok: text id
constexpr std::uint32_t kButtonGfx = 0x20001;
constexpr std::uint32_t kTextFormat = 0x10;
constexpr std::uint32_t kConnectingText = 0x90061;  // raw-ok: text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::uint32_t kStateStart = 0;
constexpr std::uint32_t kStateConnecting = 1;

std::uint32_t Now() { return Milliseconds(); }

}  // namespace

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
    S3RE_PART_FUNCTION(CLogonStatusDialog_ConstructPart, 40);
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

S3RE_CONSTRUCT_PART(CLogonStatusDialog, CLogonStatusDialog_ConstructPart, gfx::CGraphicsData* graphics,
                    menus::CDrawThread* drawThread, MenuSharedData* sharedData, const String* name,
                    const String* password, std::uint8_t newPlayer, std::uint8_t remember,
                    std::uint32_t mostDerived);

// Purpose: Builds the dialog shown while the game logs on to the internet
// lobby (a status text and Cancel) and starts the connection with the
// player's name.
s3re::game::CLogonStatusDialog* __fastcall CLogonStatusDialog_Construct(
    CLogonStatusDialog* dialog, void*, gfx::CGraphicsData* graphics, menus::CDrawThread* drawThread, MenuSharedData* sharedData, const String* name,
    const String* password, std::uint32_t newPlayer, std::uint32_t remember, std::uint32_t mostDerived) {
    return ConstructKeepingGroupWords(dialog, mostDerived, KeptWords::kGroupVtable, [&] {
        return CLogonStatusDialog_ConstructPart(dialog, S3RE_PART_EDX(nullptr) graphics, drawThread, sharedData, name, password,
                                                static_cast<std::uint8_t>(newPlayer), static_cast<std::uint8_t>(remember), mostDerived);
    });
}

S3RE_HOOK(0x0043a5a0, CLogonStatusDialog_Construct, decltype(&CLogonStatusDialog_Construct), Original_CLogonStatusDialog_Construct,
          CLogonStatusDialog_Construct);

}  // namespace s3re::game::ui
