// Destructors of the bigger menu dialogs (Dirk\netdialogs.cpp;
// wip/netdialogs-r16): the compiler's chains of member and base destructors,
// like the smaller dialogs' in menu_dialog_destructors.cpp. "this" is the
// address the virtual base's thunks pass; every member lies below it (the
// offsets below are this - X).
//
// All of them are real C++ classes: the compiler destroys their members and
// bases. The chain ends with the dialog's CGroupControl part: either the
// inlined ~CScreenGroup 0x416da0 (on the part, or 0x80 for a part at address
// 0xb8: the compiler's null check) and ~CControl 0x4180a0, or a call of
// ~CGroupControl 0x41e210. EAX = that last destructor's, used by nobody.
// A dialog with a destructor of its own first restores its vtables: the
// dialog's, its CScreenGroup part's, the element's and its displacement
// correction.
//
// Menus::priv::CCampaignDialog::~CCampaignDialog (0x004797e0; A = 0xaec):
//   the briefing's audio stopped (Menus::StopBriefingAudio 0x4979e0, ECX =
//   [this - 0xa2c]) when the mission [this - 0xa24] is in 0..23, again
//   when it is in 48..71; text buttons (erased) at 0x40 and 0xd4, the
//   element 0x170, text views 0x190 and 0x5e8; the group control at 0xa34.
// Menus::priv::CMapSelectDialog::~CMapSelectDialog (0x004816f0; A =
//   0x269c): the objects at 0x4c and 0x48 deleted (slot 0 with 1) when set;
//   strings erased at 0x5c, 0x70, 0x80; the two String vectors (0x104:
//   WCOrderedVectorBase<String> vtable, then 0x44cf50; 0x120:
//   WCValOrderedVector<String> vtable, then 0x40a280); then the controls
//   in reverse order; ~CTextButton's vbase destructor on 0x25d4,
//   ~CGroupControl on 0x25e4.
// Menus::priv::CGameSetupDialog::~CGameSetupDialog (0x00486950; A =
//   0x32e4): the object at 0x134 deleted when set, then 0 stored; the
//   skip-list dictionary at 0x90 (its vtable, ~string on its +0x7c, the
//   base destructor 0x499290); strings erased at 0xa4, 0xb4, 0xc4; two
//   <int> vectors at 0xe0 and 0xfc (WCValOrderedVector<int> vtable, then
//   0x499630); the controls in reverse order; ~CGroupControl on 0x322c.
// Menus::priv::CMainMenu::~CMainMenu (0x0049a7e0): the controls
//   in reverse order, then the inlined group control at 0x8b4.
// Menus::priv::CNationSelectDialog::~CNationSelectDialog (0x0049ad10): the
//   controls in reverse order, ~CGroupControl on 0xb28.
// Menus::priv::CGameLaunchDialog::~CGameLaunchDialog (0x0049bcf0): the
//   controls in reverse order, then the inlined group control at 0xc44.
// Menus::priv::CConnectionDialog::~CConnectionDialog (0x0047d7a0; A =
//   0x224): nine owned dialogs deleted through their elements (vbptr at +4;
//   kConnectionDialogs order) and six owned objects through their own
//   vtables (kConnectionObjects), each when set; then, holding the shared
//   data's lock (CMenuSharedData::GetLock 0x4672d0 on [this - 0x164], a
//   local Win32::CLock 0x60da00 / ~CLock 0x60da20): unless the net thread
//   is or is asked to go past "session selected" (net state or request >
//   3), the request becomes "idle" (1); then the net thread's event
//   (net_to_event, its handle at +8) is pulsed, the framework's VERIFY
//   inlined (failing: an empty message built from "" 0x7a7868 through
//   string(text) 0x407a50, string(that, 0, -1) 0x4078a0 and assign 0x401d60,
//   Win32::ThrowWin32Error 0x610de0 with "PulseEvent (hHandle)",
//   "Win32\synchronize.ipp", line 289 and GetLastError(); the message
//   erased and freed should it return). Then the session list at 0x24
//   (WCBareVectorBase<CRunningSession> vtable; a block: the containers' hook
//   0x59f200, ~string on +0x50 of each of the `filled` 0x60-byte sessions,
//   operator delete; then the WCExcept vtable), the erased static text at
//   0x134, the element 0x158, the inlined group control at 0x16c.

#include "game/ui/controls_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/call.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "watcom/vector_base.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "msvc6/virtual_base.h"
#include "msvc6/game_heap.h"
#include "watcom/error_hook.h"
#include "watcom/dictionary_lifetime.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/win32_throwers.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);
// ui/briefing_audio.cpp
void __fastcall Menus_StopBriefingAudio(menus::CDrawThread*, void*);

using namespace ui;

namespace {

constexpr std::uintptr_t kStopBriefingAudio = 0x004979e0;    // Menus::StopBriefingAudio
constexpr std::uintptr_t kGetLock = 0x004672d0;              // CMenuSharedData::GetLock (ours)
constexpr std::uintptr_t kLockConstruct = 0x0060da00;        // Win32::CLock::CLock (ours)
constexpr std::uintptr_t kLockDestroy = 0x0060da20;          // Win32::CLock::~CLock (ours)
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;      // Win32::ThrowWin32Error (ours)
constexpr std::uintptr_t kContainerHook = 0x0059f200;        // the containers' exception hook (`ret`)

constexpr std::int32_t kFirstCampaignMissions = 24;  // missions 0..23 and 48..71 have briefing audio
constexpr std::int32_t kSecondCampaignStart = 48;

}  // namespace

CCampaignDialog::~CCampaignDialog() noexcept(false) {
    S3RE_PART_FUNCTION(CCampaignDialog_DestroyPart, 4);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCCampaignDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCCampaignDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCCampaignDialog_element);
    if (mission >= 0 && mission < kFirstCampaignMissions) {
        S3RE_CALL(kStopBriefingAudio, Menus_StopBriefingAudio)(draw_thread, nullptr);
    }
    if (mission >= kSecondCampaignStart && mission < kSecondCampaignStart + kFirstCampaignMissions) {
        S3RE_CALL(kStopBriefingAudio, Menus_StopBriefingAudio)(draw_thread, nullptr);
    }
}

S3RE_DESTROY_PART(ui::ElementThis<CCampaignDialog>, CCampaignDialog_DestroyPart);

// Purpose: Destroys the campaign selection dialog: stops the briefing's
// audio, then its buttons and text views.
void __fastcall CCampaignDialog_Destroy(ui::ElementThis<CCampaignDialog>* self, void*) {
    CCampaignDialog_DestroyPart(self);
}

CMapSelectDialog::~CMapSelectDialog() noexcept(false) {
    S3RE_PART_FUNCTION(CMapSelectDialog_DestroyPart, 4);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCMapSelectDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCMapSelectDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCMapSelectDialog_element);
    delete map_file;
    delete map2654;
}

S3RE_DESTROY_PART(ui::ElementThis<CMapSelectDialog>, CMapSelectDialog_DestroyPart);

// Purpose: Destroys the map selection dialog: its map files, texts, name
// lists and controls.
void __fastcall CMapSelectDialog_Destroy(ui::ElementThis<CMapSelectDialog>* self, void*) {
    CMapSelectDialog_DestroyPart(self);
}

CGameSetupDialog::~CGameSetupDialog() noexcept(false) {
    S3RE_PART_FUNCTION(CGameSetupDialog_DestroyPart, 4);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCGameSetupDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCGameSetupDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCGameSetupDialog_element);
    delete map_file;
    map_file = nullptr;
}

S3RE_DESTROY_PART(ui::ElementThis<CGameSetupDialog>, CGameSetupDialog_DestroyPart);

// Purpose: Destroys the game setup dialog: its map file, the map's team
// setups, texts and lists, then its controls.
void __fastcall CGameSetupDialog_Destroy(ui::ElementThis<CGameSetupDialog>* self, void*) {
    CGameSetupDialog_DestroyPart(self);
}

CMainMenu::~CMainMenu() noexcept(false) {
    S3RE_PART_FUNCTION(CMainMenu_DestroyPart, 4);
}

S3RE_DESTROY_PART(ui::ElementThis<CMainMenu>, CMainMenu_DestroyPart);

// Purpose: Destroys the main menu's buttons and texts.
void __fastcall CMainMenu_Destroy(ui::ElementThis<CMainMenu>* self, void*) {
    CMainMenu_DestroyPart(self);
}

CNationSelectDialog::~CNationSelectDialog() noexcept(false) {
    S3RE_PART_FUNCTION(CNationSelectDialog_DestroyPart, 4);
}

S3RE_DESTROY_PART(ui::ElementThis<CNationSelectDialog>, CNationSelectDialog_DestroyPart);

// Purpose: Destroys the nation (race) selection dialog's buttons and texts.
void __fastcall CNationSelectDialog_Destroy(ui::ElementThis<CNationSelectDialog>* self, void*) {
    CNationSelectDialog_DestroyPart(self);
}

CGameLaunchDialog::~CGameLaunchDialog() noexcept(false) {
    S3RE_PART_FUNCTION(CGameLaunchDialog_DestroyPart, 4);
}

S3RE_DESTROY_PART(ui::ElementThis<CGameLaunchDialog>, CGameLaunchDialog_DestroyPart);

// Purpose: Destroys the multiplayer game launch dialog's texts, buttons and
// player list.
void __fastcall CGameLaunchDialog_Destroy(ui::ElementThis<CGameLaunchDialog>* self, void*) {
    CGameLaunchDialog_DestroyPart(self);
}

namespace {

// Under the shared data's lock: a dialog closed before joining or hosting
// sends the net thread back to idle, then wakes it.
void ReleaseNetThread(MenuSharedData& shared) {
    const GameLock lock(shared.GetLock());
    if (shared.net_state <= static_cast<std::int32_t>(MenuNetState::kSessionSelected) &&
        shared.requested_state <= static_cast<std::int32_t>(MenuNetState::kSessionSelected)) {
        shared.requested_state = static_cast<std::int32_t>(MenuNetState::kIdle);
    }
    shared.net_to_event->Pulse();
}

}  // namespace

CConnectionDialog::~CConnectionDialog() noexcept(false) {
    S3RE_PART_FUNCTION(CConnectionDialog_DestroyPart, 4);
    S3RE_ORIGINAL_VTABLE(static_cast<CScreenGroup*>(this), kCConnectionDialog_group);
    S3RE_ORIGINAL_VTABLE(this, kCConnectionDialog);
    S3RE_ORIGINAL_VTABLE(Element(), kCConnectionDialog_element);
    delete address_edit;
    delete name_edit;
    delete provider_list;
    delete search_button;
    delete game_list;
    delete player_list;
    delete new_game_button;
    delete join_button;
    delete cancel_button;
    for (int k = 3; k >= 0; --k) {
        delete captions[k];
    }
    delete address_label;
    delete status_text;
    ReleaseNetThread(*shared);
}

S3RE_DESTROY_PART(ui::ElementThis<CConnectionDialog>, CConnectionDialog_DestroyPart);

// Purpose: Destroys the network connection dialog: its controls, sends the
// net thread back to idle unless a game is being joined or hosted, then
// frees the session list and its texts.
void __fastcall CConnectionDialog_Destroy(ui::ElementThis<CConnectionDialog>* self, void*) {
    CConnectionDialog_DestroyPart(self);
}

S3RE_HOOK(0x0047d7a0, CConnectionDialog_Destroy, decltype(&CConnectionDialog_Destroy), Original_CConnectionDialog_Destroy, CConnectionDialog_Destroy);
S3RE_HOOK(0x004797e0, CCampaignDialog_Destroy, decltype(&CCampaignDialog_Destroy), Original_CCampaignDialog_Destroy, CCampaignDialog_Destroy);
S3RE_HOOK(0x004816f0, CMapSelectDialog_Destroy, decltype(&CMapSelectDialog_Destroy), Original_CMapSelectDialog_Destroy, CMapSelectDialog_Destroy);
S3RE_HOOK(0x00486950, CGameSetupDialog_Destroy, decltype(&CGameSetupDialog_Destroy), Original_CGameSetupDialog_Destroy, CGameSetupDialog_Destroy);
S3RE_HOOK(0x0049a7e0, CMainMenu_Destroy, decltype(&CMainMenu_Destroy), Original_CMainMenu_Destroy, CMainMenu_Destroy);
S3RE_HOOK(0x0049ad10, CNationSelectDialog_Destroy, decltype(&CNationSelectDialog_Destroy), Original_CNationSelectDialog_Destroy,
          CNationSelectDialog_Destroy);
S3RE_HOOK(0x0049bcf0, CGameLaunchDialog_Destroy, decltype(&CGameLaunchDialog_Destroy), Original_CGameLaunchDialog_Destroy,
          CGameLaunchDialog_Destroy);

}  // namespace s3re::game
