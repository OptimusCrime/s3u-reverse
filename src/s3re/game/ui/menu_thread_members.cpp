// Members of the menu thread Menus::CDrawThread and its drawer
// Menus::priv::CDrawer (Dirk\netdialogs.cpp; wip/netdialogs-r15). thiscall,
// `this` the thread (layout in menus_layout.h) unless noted. The result
// handlers get the dialog's result message by value (5 dwords: the result
// code at +0xc, a value at +0x10), return AL = handled (the rest of EAX is
// left over) and pop 0x14.
//
// CDrawThread scalar deleting destructor (0x00493110): ECX = the handle part
//   (+4); (flags) ret 4: ~CDrawThread (0x493140) on the part,
//   ~CScreenElement on +0x150 (the virtual base), operator delete with bit
//   0. EAX = the thread.
// OnExit (0x00493750, Win32::CThread slot 6): the list +0x118 cleared
//   (clearAndDestroy), the timer stopped, the current screen removed from the
//   CScreen (its slot 1 with the screen's element, or 0) and deleted (its
//   element's slot 0 with 1), Dialog::Shutdown on the CScreen's element,
//   DirectX::CGameDrawThread::OnExit, +0xf8 and +0xf4 deleted (slot 0 with
//   1) and cleared, g_campaignMission = +0x144 + 1 (EAX = it).
// CreateDrawer (0x00493800, slot 12): +0x44 = new CDrawer(+0xec, +0xf4,
//   +0xf8) (0xa4 bytes; 0 when operator new fails; the block is freed when
//   the constructor throws). EAX = +0x44.
// OnSkipVideoMessage (0x004941c0, CScreenElement slot 12; ECX = the element, +0x150)
//   and OnKeyDown (0x00494210, slot 17): while a video plays (menu state 10;
//   for a key: one other than VK_MENU 0x12, the low byte of the message's
//   second dword), OnVideoFinished and AL = 1; otherwise
//   CScreenElement::vf12 (0x415c80, not virtual) on the CScreen's element
//   with the message, EAX = its. Their else branches are the false starts
//   OnSkipVideoMessage_tail 0x4941dc / OnKeyDown_tail 0x494235.
// OnMessageBoxResult (0x00495ce0, slot 19): code 1 or 2: RequestStop(code),
//   AL = 1. OnModalDialogResult (0x00495d00, slot 26): code 1, 2 or 11 the
//   same. Otherwise AL = 0.
// OnCreditsResult (0x00496170) / OnCampaignEndResult (0x00496c30): code 1 /
//   2: SetActualScreen(0, 0), AL = 1; else AL = 0.
// OnLoadGameResult (0x004953d0): 1: SetActualScreen(0, 0); 3: +0x144 = the
//   message's value, SetActualScreen(16, 0); 10: StartGameIfCD(g_installedCd
//   & g_installedCdCopy4) (below); else AL = 0.
// OnCampaignSelectResult (0x00495130, state 17): +0x144 = -1 first; 1:
//   SetActualScreen(0, 0); 14..21: +0x144 = the race's first mission (0, 8,
//   16, 24, 32, 40, 48, 60) and SetActualScreen(16, 0); else AL = 0.
// OnCampaignResult (0x00495230) / OnBriefingResult (0x00495300): 1: (the
//   briefing first resets g_gameSettings) the main menu; 2:
//   StartGameIfCD(g_installedCd); else AL = 0.
//   StartGameIfCD: when IsCDPresent: menu state 4 (start the game) and
//   ExitMenus(1).
// OnConnectionResult (0x00495450) / OnLobbyResult (0x00495e40): 1: the main
//   menu; 9: lobby_origin = 2 / 7, new CGameLaunchDialog (state 3); 12:
//   lobby_origin = 2 / 7, new CGameSetupDialog (state 9); else AL = 0.
// OnLogonResult (0x00495d30): 1: the main menu; 2: new CLobbyDialog (state
//   7); 11: menu state 1, ExitMenus(2); else AL = 0.
// OnGameSetupResult (0x00495fb0): 2: new CGameLaunchDialog (state 3) whose
//   flag is !GameSettings::IsMultiplayer (asked only when operator new
//   succeeded); 1: back to where the setup came from (lobby_origin 0: the
//   main menu; 2: new CConnectionDialog (state 2); else new CLobbyDialog
//   (state 7)); else AL = 0.
//   Each "new X" is operator new of X's size and its constructor (the
//   block freed when it throws), followed by SetActualScreen(state, the
//   dialog or 0); the main menu is new CMainMenu(+0xf4, this, 1) in state 0.
// PopEvent (0x00496c50): (dword out[5]) ret 4: five MessageQueue::Pop of
//   the event queue (+0xe8), copied out. EAX = out.
// ExitMenus (0x00496c90): (code) ret 4: once (+0x140): message 0x801 with
//   the code to the application's message thread (PostThreadMessage on
//   g_app + 0xc). EAX: Post's, or AL = the flag.
// RunModalDialog (0x00496cd0): (dialog) ret 4: ++depth (+0x13c),
//   PushModal(current screen + 0x38, the dialog's element or 0), the
//   thread's slot 5 (the message loop), PopModal (the element again),
//   --depth. EAX = slot 5's.
// ShowMessageBox3 (0x00496f20): (a, b, c) ret 0xc: +0x134 = 1, +0x130 =
//   new CMessageBox(+0xf4, a, b, c, 1) (0x114 bytes), shown as in
//   RunModalDialog (without the depth), +0x134 = 0 after the loop, deleted
//   (its element's slot 0 with 1), +0x130 = 0. EAX = slot 5's.
// ShowMessageBox (0x00496d50): (a, b) ret 8: the same with an empty local
//   string as the third argument (its allocator byte is the low byte of b, a
//   leftover of the original's frame), destroyed at the end.
// IsCDPresent (0x00497020): (value) ret 4: GameConfig::FindCDByValue(
//   g_config, value). EAX: its.
// OnVideoFinished (0x00497c40): StopVideo on the drawer (dynamic_cast to
//   Menus::priv::CDrawer), CScreen::InitDialogs(drawer +0x90 (GetMember
//   Dword90), +0xf4), then SetActualScreen(+0x108, a new
//   CNationSelectDialog(+0xf4, this, 2, 1) when +0x108 is 17, else 0), then
//   the CScreen element's slot 7. EAX: slot 7's.
// SetCursor (0x00497d20): (cursor) ret 4: CDrawer::SetCursor on the drawer
//   (dynamic_cast). EAX: its.
//
// Menus::priv::CDrawer:
// CDrawer(window?, graphics, sound) (0x00497d50): ret 0xc:
//   DirectX::CGameDrawer(first), width / height / depth from g_config (+0x8c,
//   +0x90, +0x94 getters), +0x98 / +0x9c the arguments, +0x8c / +0x90 /
//   +0x94 / +0xa0 = 0, the vtable; 640 x 480 when GameConfig::Byte58. EAX =
//   this.
// DrawAndFlip (0x00497e50): (element) ret 4: element->DrawClipped(back,
//   {0, 0, width, height}), then the primary surface's DDBltFast(0, 0, back,
//   the same rect, 0). EAX: DDBltFast's.
// SetDisplayMode (0x00497ed0, slot 10): SendMessageA(window, 0x804, 1, 0).
// ReleaseSurfaces (0x00498640, slot 5): (flag) ret 4: PostMessageA(window,
//   0x803, 0, 0), CGraphicsData::Close(+0x98), CGameDrawer::ReleaseSurfaces(
//   flag), +0x8c / +0x90 / +0x94 = 0. EAX: no result (see
//   graphics/drawer_surfaces.cpp).
// RestoreSurfaces (0x00498690, slot 4): CGameDrawer::RestoreSurfaces,
//   SetCursor(+0xa0). EAX: SetCursor's.

#include "system/windowing.h"
#include "watcom/isv_slist.h"
#include "game/ui/new_screen.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "game/framework/app_thread.h"
#include "hooks.h"
#include "msvc6/dynamic_cast.h"
#include "msvc6/game_heap.h"
#include "game/framework/game_new.h"
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_rtti.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
struct IsvSList;
// watcom/isv_slist.cpp
}  // namespace s3re::watcom

namespace s3re::game {
void __fastcall DirectX_CGameDrawThread_OnExit(framework::CGameDrawThread* self, void* edx);  // framework/directx_draw_thread.cpp

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/directx_draw_thread.cpp
// framework/directx_drawer.cpp
// framework/directx_drawer_lifetime.cpp
void __fastcall DirectX_CGameDrawer_ReleaseSurfaces(framework::CGameDrawer* self, void*, std::uint32_t unused);
std::uint32_t __fastcall DirectX_CGameDrawer_RestoreSurfaces(framework::CGameDrawer* self, void*);
// framework/directx_gamebase.cpp
// framework/game_config_fields.cpp
// framework/win32_synchronize.cpp
std::uint32_t __fastcall Win32_CMessagedThread_PostThreadMessage(s3re::game::framework::CMessagedThread* self, void*, std::uint32_t message,
                                                                 std::uintptr_t wParam, std::uintptr_t lParam);
// framework/win32_timer.cpp
std::uint32_t __fastcall Win32_CTimer_Stop(game::framework::CTimer* self, void*);
// graphics/directx_surface.cpp
std::uint32_t __fastcall DirectX_CSimpleSurface_DDBltFast(framework::CSimpleSurface* self, void*, std::uint32_t x, std::uint32_t y, s3re::game::framework::CSimpleSurface* src,
                                                    const PixelRect* srcRect, std::uint32_t flags);
// graphics/gfx_files.cpp
void __fastcall CGraphicsData_Close(gfx::CGraphicsData* self, void*);
// logic/message_queue.cpp
std::uint32_t* __fastcall MessageQueue_Pop(MessageQueue* self, void*);
// ui/drawer_stop_video.cpp
// ui/game_settings_lifetime.cpp
// ui/game_settings_load.cpp
// ui/menu_draw_thread_lifetime.cpp
void __fastcall MenusDrawThread_Destroy(s3re::game::framework::CWin32Handle* handlePart, void*);
// ui/menu_drawer_cursor.cpp
// ui/menu_thread_members.cpp
void __fastcall MenuDrawThread_ExitMenus(menus::CDrawThread* self, void*, std::uint32_t code);
std::uint32_t __fastcall MenuDrawThread_IsCDPresent(menus::CDrawThread*, void*, std::uint32_t value);
std::uint32_t __fastcall MenuDrawThread_OnVideoFinished(menus::CDrawThread* self, void*);
// ui/menu_thread_screens.cpp
// ui/screen_element.cpp
// ui/ui_constant_slots.cpp
std::uint32_t __fastcall CScreenElement_OnLButtonDown(ui::CScreenElement* self, void* edx, ui::Message message);
// ui/ui_dialog_globals.cpp
std::uint32_t __fastcall Dialog_Shutdown(ui::CScreenElement* element, void*);
// ui/ui_dialog_setters.cpp
void* __fastcall CScreen_InitDialogs(s3re::game::ui::CScreen* self, void*, s3re::game::framework::CSurface* surface,
                                             gfx::CGraphicsData* graphicsData);
// ui/ui_group_children.cpp
// ui/ui_screen_queue.cpp

namespace {

using menus::CDrawThread;
using menus::CDrawer;
using msvc6::String;

constexpr std::uintptr_t kDrawThreadDestroy = 0x00493140;      // Menus::CDrawThread::~CDrawThread
constexpr std::uintptr_t kListClearAndDestroy = 0x0060b560;    // WCIsvSListBase::clearAndDestroy (ours)
constexpr std::uintptr_t kTimerStop = 0x0060d3e0;              // Win32::CTimer::Stop (ours)
constexpr std::uintptr_t kDialogShutdown = 0x00416760;         // Dialog::Shutdown (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDrawerConstruct = S3RE_CODE(0x00497d50, MenuDrawer_Construct);        // Menus::priv::CDrawer::CDrawer (ours, below)
constexpr std::uintptr_t kElementVf12 = 0x00415c80;            // CScreenElement::vf12
constexpr std::uintptr_t kQueuePop = 0x00430980;               // MessageQueue::Pop (ours)
constexpr std::uintptr_t kPostThreadMessage = 0x0060f480;      // Win32::CMessagedThread::PostThreadMessage (ours)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;            // __RTDynamicCast (CRT, cdecl)
constexpr std::uintptr_t kStopVideo = 0x00498d60;              // Menus::priv::CDrawer::StopVideo
constexpr std::uintptr_t kDrawerSetCursor = 0x004986b0;        // Menus::priv::CDrawer::SetCursor
constexpr std::uintptr_t kGetMemberDword90 = 0x00412360;       // the folded getter of +0x90 (ours)
constexpr std::uintptr_t kGetMemberDword8C = 0x00412350;       // the folded getter of +0x8c (ours)
constexpr std::uintptr_t kInitDialogs = 0x00417f30;            // CScreen::InitDialogs (ours)
constexpr std::uintptr_t kGameDrawerRestore = 0x005b72e0;      // DirectX::CGameDrawer::RestoreSurfaces (ours)
constexpr std::uintptr_t kGameDrawerRelease = 0x005b7170;      // DirectX::CGameDrawer::ReleaseSurfaces (ours)
constexpr std::uintptr_t kDDBltFast = 0x005bf130;              // DirectX::CSurface::DDBltFast (ours)

constexpr std::uint32_t kElementPart = 0x150;      // the thread's CScreenElement (virtual base)
constexpr std::uint32_t kHandlePart = 4;           // the thread's handle part (the destructor's `this`)
constexpr std::uint32_t kEventDwords = 5;
constexpr std::uint32_t kMessageExitMenus = 0x801;  // to the application's message thread
constexpr std::uint32_t kMessageReleaseSurfaces = 0x803;
constexpr std::uint32_t kMessageSetDisplayMode = 0x804;
constexpr std::uint32_t kKeyMenu = 0x12;            // VK_MENU (Alt) does not end a video
constexpr std::int32_t kMenuWidthFixed = 640;
constexpr std::int32_t kMenuHeightFixed = 480;
constexpr std::uint32_t kNoMission = 0xffffffffu;

// Menu states (+0x104) and screens (SetActualScreen's first argument).
enum MenuState : std::uint32_t {
    kStateMainMenu = 0,
    kStateQuit = 1,
    kStateConnection = 2,
    kStateGameLaunch = 3,
    kStateStartGame = 4,
    kStateLobby = 7,
    kStateGameSetup = 9,
    kStateVideo = 10,
    kStateCampaign = 16,
    kStateNationSelect = 17,
};

// Result codes of the dialogs (message +0xc).
constexpr std::uint32_t kResultBack = 1;
constexpr std::uint32_t kResultNext = 2;
constexpr std::uint32_t kResultLoad = 3;
constexpr std::uint32_t kResultLaunch = 9;
constexpr std::uint32_t kResultStartMission = 10;
constexpr std::uint32_t kResultQuit = 11;
constexpr std::uint32_t kResultSetup = 12;
constexpr std::uint32_t kResultFirstRace = 14;   // OnCampaignSelectResult: 14..21 the races' campaigns

constexpr std::uint32_t kOriginNone = 0;
constexpr std::uint32_t kOriginConnection = 2;
constexpr std::uint32_t kOriginLobby = 7;

// Dialog sizes (operator new).
constexpr std::uint32_t kDrawerBytes = sizeof(menus::CDrawer);  // 0xa4

// The first mission of each race's campaign (OnCampaignSelectResult, codes
// 14..21).
constexpr std::int32_t kFirstMission[8] = {0, 8, 16, 24, 32, 40, 48, 60};

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using Member5 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d, std::uint32_t e);

// Deletes a dialog through its element's scalar deleting destructor.
void DeleteDialog(ui::CDialog* dialog) { delete dialog->Element(); }

// The main menu (state 0).
void ShowMainMenu(CDrawThread* self) {
    CMainMenu* const menu =
        NewScreen<CMainMenu>(self->graphics, self);
    self->SetActualScreen(kStateMainMenu, menu);
}

// A dialog over the shared data with a flag (the game setup and launch).
template <typename Dialog>
void ShowSetupDialog(CDrawThread* self, std::uint32_t state, std::uint32_t flag) {
    self->SetActualScreen(state,
                          NewScreen<Dialog>(self->graphics, self, self->shared, flag));
}

// A dialog over the shared data (the connection and lobby dialogs).
template <typename Dialog>
void ShowSessionDialog(CDrawThread* self, std::uint32_t state) {
    self->SetActualScreen(state, NewScreen<Dialog>(self->graphics, self, self->shared));
}

// Starts the chosen game when its CD is in the drive.
void StartGameIfCD(CDrawThread* self, std::uint32_t cd) {
    if (static_cast<std::uint8_t>(self->IsCDPresent(cd)) != 0) {
        self->menuState = kStateStartGame;
        self->ExitMenus(1);
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// Menus::CDrawThread: lifetime
// ---------------------------------------------------------------------------

// Purpose: Deletes the menu thread (called through its handle part).
s3re::game::menus::CDrawThread* __fastcall MenuDrawThread_ScalarDeletingDestructor(s3re::game::framework::CWin32Handle* part, void*, std::uint32_t flags) {
    CDrawThread* const thread = framework::ObjectOfHandle<CDrawThread>(part);
    S3RE_CALL(kDrawThreadDestroy, MenusDrawThread_Destroy)(thread, nullptr);
    ui::CompleteElement(*thread).Destroy();
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(thread);
    }
    return thread;
}

// Purpose: The menu thread's cleanup when it ends: closes the current screen
// and the menu resources, and remembers the chosen campaign mission.
void __fastcall MenuDrawThread_OnExit(menus::CDrawThread* self, void*) {
    self->waits.ClearAndDestroy();
    S3RE_CALL(kTimerStop, Win32_CTimer_Stop)(self->timer, nullptr);
    self->RemoveChild(ui::ElementOrNull(self->current_screen));
    if (self->current_screen != nullptr) {
        DeleteDialog(self->current_screen);
    }
    S3RE_CALL(kDialogShutdown, Dialog_Shutdown)(self->Element(), nullptr);
    S3RE_CALL(0x005b6670, DirectX_CGameDrawThread_OnExit)(self, nullptr);
    if (self->sound != nullptr) {
        framework::DestructorOf(self->sound).DeletingDestructor(1);
    }
    gfx::CGraphicsData* const graphics = self->graphics;
    self->sound = nullptr;
    if (graphics != nullptr) {
        framework::DestructorOf(graphics).DeletingDestructor(1);
    }
    const std::int32_t mission = self->unk144 + 1;
    self->graphics = nullptr;
    g_campaignMission = mission;
}

// Purpose: Creates the menus' drawer.
framework::CGameDrawer* __fastcall MenuDrawThread_CreateDrawer(menus::CDrawThread* self, void*) {
    menus::CDrawer* const block = framework::AllocateObject<menus::CDrawer>(kDrawerBytes);
    menus::CDrawer* drawer = nullptr;
    if (block != nullptr) {
        S3RE_TRY {
            drawer = S3RE_CALL(kDrawerConstruct, MenuDrawer_Construct)(block, nullptr, self->direct_draw,
                                                                       self->graphics, self->sound);
        } S3RE_FINALLY {
            if (S3RE_UNWINDING) {
                msvc6::GameOperatorDelete(block);
            }
        } S3RE_END;
    }
    self->drawer = drawer;
    return drawer;
}

// ---------------------------------------------------------------------------
// Messages and results
// ---------------------------------------------------------------------------

// Purpose: Ends a playing video on message 0x10 (probably a mouse click);
// other messages go to the screen.
std::uint32_t __fastcall MenuDrawThread_OnSkipVideoMessage(ui::ElementThis<menus::CDrawThread>* element, void*,
                                                    ui::Message message) {
    CDrawThread* const self = ui::ObjectFromElement(element);
    if (self->menuState == kStateVideo) {
        return (self->OnVideoFinished() & 0xffffff00u) |
               1;  // AL = 1, the rest left over
    }
    return S3RE_CALL(kElementVf12, CScreenElement_OnLButtonDown)(self->Element(), nullptr, message);
}

// (One function in the original, for both slots.)
std::uint32_t menus::CDrawThread::OnLButtonDown(ui::Message message) { return OnSkipVideoMessage(message); }
std::uint32_t menus::CDrawThread::OnMessage20(ui::Message message) { return OnSkipVideoMessage(message); }

// Purpose: Ends a playing video on a key press (not Alt); other keys go to
// the screen.
std::uint32_t __fastcall MenuDrawThread_OnKeyDown(ui::ElementThis<menus::CDrawThread>* element, void*,
                                                  ui::Message message) {
    CDrawThread* const self = ui::ObjectFromElement(element);
    if (message.key != kKeyMenu && self->menuState == kStateVideo) {
        return (self->OnVideoFinished() & 0xffffff00u) | 1;
    }
    return S3RE_CALL(kElementVf12, CScreenElement_OnLButtonDown)(self->Element(), nullptr, message);
}

// Purpose: A message box closed: its buttons 1 and 2 end the thread with
// that result.
std::uint32_t __fastcall MenuDrawThread_OnMessageBoxResult(menus::CDrawThread* self, void*, std::uint32_t,
                                                           std::uint32_t, std::uint32_t, std::uint32_t code,
                                                           std::uint32_t) {
    if (code < 1 || code > 2) {
        return 0;
    }
    self->RequestStop(code);
    return 1;
}

// Purpose: A modal dialog closed: results 1, 2 and 11 end the thread with
// that result.
std::uint32_t __fastcall MenuDrawThread_OnModalDialogResult(menus::CDrawThread* self, void*, std::uint32_t,
                                                            std::uint32_t, std::uint32_t, std::uint32_t code,
                                                            std::uint32_t) {
    if (code < 1 || (code > 2 && code != kResultQuit)) {
        return 0;
    }
    self->RequestStop(code);
    return 1;
}

// Purpose: The credits closed: back to the main screen.
std::uint32_t __fastcall MenuDrawThread_OnCreditsResult(menus::CDrawThread* self, void*, std::uint32_t, std::uint32_t,
                                                        std::uint32_t, std::uint32_t code, std::uint32_t) {
    if (code != kResultBack) {
        return 0;
    }
    self->SetActualScreen(kStateMainMenu, 0);
    return 1;
}

// Purpose: The end-of-campaign screen closed: back to the main screen.
std::uint32_t __fastcall MenuDrawThread_OnCampaignEndResult(menus::CDrawThread* self, void*, std::uint32_t,
                                                            std::uint32_t, std::uint32_t, std::uint32_t code,
                                                            std::uint32_t) {
    if (code != kResultNext) {
        return 0;
    }
    self->SetActualScreen(kStateMainMenu, 0);
    return 1;
}

// Purpose: The load-game dialog closed: back, open a campaign, or start the
// chosen game.
std::uint32_t __fastcall MenuDrawThread_OnLoadGameResult(menus::CDrawThread* self, void*, std::uint32_t, std::uint32_t,
                                                         std::uint32_t, std::uint32_t code, std::uint32_t value) {
    switch (code) {
    case kResultBack:
        self->SetActualScreen(kStateMainMenu, 0);
        return 1;
    case kResultLoad:
        self->unk144 = static_cast<std::int32_t>(value);
        self->SetActualScreen(kStateCampaign, 0);
        return 1;
    case kResultStartMission:
        StartGameIfCD(self, static_cast<std::uint32_t>(g_installedCd & g_installedCdCopy4));
        return 1;
    default:
        return 0;
    }
}

// Purpose: The race chosen for a campaign (or back to the main screen).
std::uint32_t __fastcall MenuDrawThread_OnCampaignSelectResult(menus::CDrawThread* self, void*, std::uint32_t,
                                                               std::uint32_t, std::uint32_t, std::uint32_t code,
                                                               std::uint32_t) {
    self->unk144 = -1;
    if (code == kResultBack) {
        self->unk144 = -1;
        self->SetActualScreen(kStateMainMenu, 0);
    } else if (code >= kResultFirstRace && code < kResultFirstRace + 8) {
        self->unk144 = kFirstMission[code - kResultFirstRace];
    } else {
        return 0;
    }
    if (static_cast<std::uint32_t>(self->unk144) != kNoMission) {
        self->SetActualScreen(kStateCampaign, 0);
    }
    return 1;
}

// Purpose: The campaign screen closed: the main menu, or start the mission.
std::uint32_t __fastcall MenuDrawThread_OnCampaignResult(menus::CDrawThread* self, void*, std::uint32_t, std::uint32_t,
                                                         std::uint32_t, std::uint32_t code, std::uint32_t) {
    if (code == kResultBack) {
        ShowMainMenu(self);
        return 1;
    }
    if (code == kResultNext) {
        StartGameIfCD(self, static_cast<std::uint32_t>(g_installedCd));
        return 1;
    }
    return 0;
}

// Purpose: The mission briefing closed: the main menu (settings reset), or
// start the mission.
std::uint32_t __fastcall MenuDrawThread_OnBriefingResult(menus::CDrawThread* self, void*, std::uint32_t, std::uint32_t,
                                                         std::uint32_t, std::uint32_t code, std::uint32_t) {
    if (code == kResultBack) {
        g_gameSettings.get().Reset();
        ShowMainMenu(self);
        return 1;
    }
    if (code == kResultNext) {
        StartGameIfCD(self, static_cast<std::uint32_t>(g_installedCd));
        return 1;
    }
    return 0;
}

namespace {

// OnConnectionResult / OnLobbyResult.
std::uint32_t OnSessionChosen(CDrawThread* self, std::uint32_t code, std::uint32_t origin) {
    switch (code) {
    case kResultBack:
        ShowMainMenu(self);
        return 1;
    case kResultSetup:
        self->lobby_origin = origin;
        ShowSetupDialog<CGameSetupDialog>(self, kStateGameSetup, 0);
        return 1;
    case kResultLaunch:
        self->lobby_origin = origin;
        ShowSetupDialog<CGameLaunchDialog>(self, kStateGameLaunch, 0);
        return 1;
    default:
        return 0;
    }
}

}  // namespace

// Purpose: The connection dialog closed: the main menu, a new game's setup or
// the launch screen of a joined game.
std::uint32_t __fastcall MenuDrawThread_OnConnectionResult(menus::CDrawThread* self, void*, std::uint32_t,
                                                           std::uint32_t, std::uint32_t, std::uint32_t code,
                                                           std::uint32_t) {
    return OnSessionChosen(self, code, kOriginConnection);
}

// Purpose: The lobby closed: the same choices as the connection dialog.
std::uint32_t __fastcall MenuDrawThread_OnLobbyResult(menus::CDrawThread* self, void*, std::uint32_t, std::uint32_t,
                                                      std::uint32_t, std::uint32_t code, std::uint32_t) {
    return OnSessionChosen(self, code, kOriginLobby);
}

// Purpose: The lobby logon closed: the main menu, the lobby, or quit.
std::uint32_t __fastcall MenuDrawThread_OnLogonResult(menus::CDrawThread* self, void*, std::uint32_t, std::uint32_t,
                                                      std::uint32_t, std::uint32_t code, std::uint32_t) {
    switch (code) {
    case kResultBack:
        ShowMainMenu(self);
        return 1;
    case kResultNext:
        ShowSessionDialog<CLobbyDialog>(self, kStateLobby);
        return 1;
    case kResultQuit:
        self->menuState = kStateQuit;
        self->ExitMenus(2);
        return 1;
    default:
        return 0;
    }
}

// Purpose: The game setup closed: the launch screen, or back to where the
// setup was opened from.
std::uint32_t __fastcall MenuDrawThread_OnGameSetupResult(menus::CDrawThread* self, void*, std::uint32_t,
                                                          std::uint32_t, std::uint32_t, std::uint32_t code,
                                                          std::uint32_t) {
    if (code == kResultNext) {
        // operator new first; IsMultiplayer is asked only for the constructor.
        void* const block = msvc6::GameOperatorNew(sizeof(ui::WithElement<CGameLaunchDialog>));
        CGameLaunchDialog* dialog = nullptr;
        if (block != nullptr) {
            // sete al: the upper bytes of the flag argument are IsMultiplayer's.
            const std::uint32_t multiplayer = g_gameSettings.get().IsMultiplayer();
            const std::uint32_t single = (multiplayer & 0xffffff00u) | ((multiplayer & 0xff) == 0 ? 1u : 0u);
            dialog = ConstructScreen<CGameLaunchDialog>(block, self->graphics, self, self->shared, single);
        }
        self->SetActualScreen(kStateGameLaunch, dialog);
        return 1;
    }
    if (code != kResultBack) {
        return 0;
    }
    if (self->lobby_origin == kOriginNone) {
        ShowMainMenu(self);
    } else if (self->lobby_origin == kOriginConnection) {
        ShowSessionDialog<CConnectionDialog>(self, kStateConnection);
    } else {
        ShowSessionDialog<CLobbyDialog>(self, kStateLobby);
    }
    return 1;
}

// ---------------------------------------------------------------------------
// Events, modal dialogs, message boxes
// ---------------------------------------------------------------------------

// Purpose: Takes the next menu event (5 dwords) from the event queue.
ui::Message* __fastcall MenuDrawThread_PopEvent(menus::CDrawThread* self, void*, ui::Message* out) {
    std::uint32_t event[kEventDwords];
    for (std::uint32_t& dword : event) {
        dword = *S3RE_CALL(kQueuePop, MessageQueue_Pop)(self->event_queue, nullptr);
    }
    std::memcpy(out, event, sizeof(event));
    return out;
}

// Purpose: Tells the application (once) that the menus are done, with the
// way they ended.
void __fastcall MenuDrawThread_ExitMenus(menus::CDrawThread* self, void*, std::uint32_t code) {
    if (self->exiting != 0) {
        return;
    }
    framework::AppMessagedThread()->Post(kMessageExitMenus, code, 0);
    self->exiting = 1;
}

// Purpose: Shows a dialog modally: runs the thread's message loop until it
// closes.
std::uint32_t __fastcall MenuDrawThread_RunModalDialog(menus::CDrawThread* self, void*, s3re::game::ui::CDialog* dialog) {
    ++self->modal_depth;
    self->current_screen->PushModal(ui::ElementOrNull(dialog));
    const std::uint32_t result = self->Main();
    self->current_screen->PopModal(ui::ElementOrNull(dialog));
    --self->modal_depth;
    return result;
}

namespace {

// ShowMessageBox / ShowMessageBox3 after the box was made.
std::uint32_t RunMessageBox(CDrawThread* self, CMessageBox* box) {
    self->message_box = box;
    self->current_screen->PushModal(ui::ElementOrNull(box));
    const std::uint32_t result = self->Main();
    self->unk134 = 0;
    self->current_screen->PopModal(ui::ElementOrNull(self->message_box));
    if (self->message_box != nullptr) {
        DeleteDialog(self->message_box);
    }
    self->message_box = nullptr;
    return result;
}

}  // namespace

// Purpose: Shows a message box with two texts and waits for it.
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox3(menus::CDrawThread* self, void*, const msvc6::String* a,
                                                        msvc6::String* b, std::uint32_t c) {
    self->unk134 = 1;
    CMessageBox* const box =
        NewScreen<CMessageBox>(self->graphics, a, b, c);
    return RunMessageBox(self, box);
}

// Purpose: Shows a message box with one text and waits for it.
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(menus::CDrawThread* self, void*, const msvc6::String* a,
                                                       std::uint32_t c) {
    String empty;
    empty.allocator = static_cast<std::uint8_t>(c);  // a leftover of the original's frame
    empty.ptr = nullptr;
    empty.len = 0;
    empty.res = 0;
    self->unk134 = 1;
    CMessageBox* const box =
        NewScreen<CMessageBox>(self->graphics, a, &empty, c);
    const std::uint32_t result = RunMessageBox(self, box);
    // The string's destructor, inlined: erase(0, npos), then drop its buffer.
    msvc6::detail::Erase(&empty, 0, msvc6::detail::Npos());
    if (empty.ptr != nullptr) {
        msvc6::detail::Release(empty.ptr);
    }
    return result;
}

// Purpose: Whether the CD with the given value is in a drive.
std::uint32_t __fastcall MenuDrawThread_IsCDPresent(menus::CDrawThread*, void*, std::uint32_t value) {
    return g_config.get().FindCDByValue(value);
}

namespace {

menus::CDrawer* MenuDrawer(CDrawThread* self) {
    return msvc6::DynamicCast<menus::CDrawer>(self->drawer, type_descriptor::kCGameDrawer,
                                              type_descriptor::kMenusCDrawer);
}

}  // namespace

// Purpose: After an intro video: stops it, sets up the dialogs again and
// shows the screen the video was started from.
std::uint32_t __fastcall MenuDrawThread_OnVideoFinished(menus::CDrawThread* self, void*) {
    MenuDrawer(self)->StopVideo();
    gfx::CGraphicsData* const graphics = self->graphics;
    framework::CSurface* const surface = static_cast<menus::CDrawer*>(self->drawer)->GetBackSurface();
    self->InitDialogs(surface, graphics);
    CNationSelectDialog* dialog = nullptr;
    if (self->unk108 == kStateNationSelect) {
        dialog = NewScreen<CNationSelectDialog>(self->graphics, self, 2u);
    }
    self->SetActualScreen(self->unk108, dialog);
    return self->Element()->Invalidate();
}

// Purpose: Sets the menus' mouse cursor.
std::uint32_t __fastcall MenuDrawThread_SetCursor(menus::CDrawThread* self, void*, std::uint32_t cursor) {
    return MenuDrawer(self)->SetCursor(cursor);
}

// ---------------------------------------------------------------------------
// Menus::priv::CDrawer
// ---------------------------------------------------------------------------

// Purpose: Constructor of the menus' drawer: the menu resolution from the
// configuration (640 x 480 when the config asks for it).
s3re::game::menus::CDrawer* __fastcall MenuDrawer_Construct(s3re::game::menus::CDrawer* self, void*, const s3re::game::framework::CDirectDraw* a, s3re::game::gfx::CGraphicsData* graphics,
                                              s3re::game::sound::CSoundData* c) {
    return ::new (self) CDrawer(a, graphics, c);
}

CDrawer::CDrawer(const framework::CDirectDraw* other, gfx::CGraphicsData* menuGraphics, sound::CSoundData* menuSound)
    : CGameDrawer(other) {
    const GameConfig* const config = &g_config.get();
    width = static_cast<std::int32_t>(g_config.get().GetDisplayWidth());
    height = static_cast<std::int32_t>(g_config.get().GetDisplayHeight());
    depth = config->ColorBits();
    graphics = menuGraphics;
    primary = nullptr;
    back = nullptr;
    mouse_surface = nullptr;
    sound = menuSound;
    cursor = 0;
    S3RE_ORIGINAL_VTABLE(this, kMenusCDrawer);
    if (static_cast<std::uint8_t>(config->Byte58()) != 0) {
        width = kMenuWidthFixed;
        height = kMenuHeightFixed;
    }
}

// Purpose: Draws a screen element into the back surface and copies it to
// the primary surface.
std::uint32_t __fastcall MenuDrawer_DrawAndFlip(s3re::game::menus::CDrawer* self, void*, s3re::game::ui::CScreenElement* element) {
    CDrawer* const drawer = self;
    PixelRect clip{0, 0, drawer->width, drawer->height};
    PixelRect source{0, 0, drawer->width, drawer->height};
    element->DrawClipped(drawer->back, &clip);
    framework::CSurface* const primary = drawer->primary;
    return primary->DDBltFast(0, 0, drawer->back, &source, 0);
}

// Purpose: Asks the window to change the display mode (message 0x804).
std::uint32_t __fastcall MenuDrawer_SetDisplayMode(s3re::game::menus::CDrawer* self, void*) {
    return self->CDrawer::SetConfiguredDisplayMode();
}

std::uint32_t CDrawer::SetConfiguredDisplayMode() {
    return static_cast<std::uint32_t>(SendToWindow(window, kMessageSetDisplayMode, 1, 0));
}

// Purpose: Releases the menus' surfaces and graphics.
void __fastcall MenuDrawer_ReleaseSurfaces(menus::CDrawer* drawer, void*, std::uint32_t flag) {
    drawer->CDrawer::ReleaseSurfaces(flag);
}

void CDrawer::ReleaseSurfaces(std::uint32_t keepGraphics) {
    PostToWindow(window, kMessageReleaseSurfaces, 0, 0);
    graphics->Close();
    S3RE_CALL(kGameDrawerRelease, DirectX_CGameDrawer_ReleaseSurfaces)(this, nullptr, keepGraphics);
    primary = nullptr;
    back = nullptr;
    mouse_surface = nullptr;
}

// Purpose: Restores the menus' surfaces and the cursor.
std::uint32_t __fastcall MenuDrawer_RestoreSurfaces(menus::CDrawer* drawer, void*) {
    return drawer->CDrawer::RestoreSurfaces();
}

std::uint32_t CDrawer::RestoreSurfaces() {
    S3RE_CALL(kGameDrawerRestore, DirectX_CGameDrawer_RestoreSurfaces)(this, nullptr);
    return SetCursor(cursor);
}

using MessageFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t, std::uint32_t,
                                             std::uint32_t, std::uint32_t, std::uint32_t);

S3RE_HOOK(0x00493110, MenuDrawThread_ScalarDeletingDestructor, decltype(&MenuDrawThread_ScalarDeletingDestructor),
          Original_MenuDrawThread_ScalarDeletingDestructor, MenuDrawThread_ScalarDeletingDestructor);
S3RE_HOOK(0x00493750, MenuDrawThread_OnExit,decltype(&MenuDrawThread_OnExit), Original_MenuDrawThread_OnExit, MenuDrawThread_OnExit);
S3RE_HOOK(0x00493800, MenuDrawThread_CreateDrawer, decltype(&MenuDrawThread_CreateDrawer), Original_MenuDrawThread_CreateDrawer,
          MenuDrawThread_CreateDrawer);
S3RE_HOOK(0x004941c0, MenuDrawThread_OnSkipVideoMessage, decltype(&MenuDrawThread_OnSkipVideoMessage), Original_MenuDrawThread_OnSkipVideoMessage,
          MenuDrawThread_OnSkipVideoMessage);
S3RE_HOOK(0x00494210, MenuDrawThread_OnKeyDown, decltype(&MenuDrawThread_OnKeyDown), Original_MenuDrawThread_OnKeyDown,
          MenuDrawThread_OnKeyDown);
S3RE_HOOK(0x00495ce0, MenuDrawThread_OnMessageBoxResult, decltype(&MenuDrawThread_OnMessageBoxResult), Original_MenuDrawThread_OnMessageBoxResult,
          MenuDrawThread_OnMessageBoxResult);
S3RE_HOOK(0x00495d00, MenuDrawThread_OnModalDialogResult, decltype(&MenuDrawThread_OnModalDialogResult), Original_MenuDrawThread_OnModalDialogResult,
          MenuDrawThread_OnModalDialogResult);
S3RE_HOOK(0x00496170, MenuDrawThread_OnCreditsResult, decltype(&MenuDrawThread_OnCreditsResult), Original_MenuDrawThread_OnCreditsResult,
          MenuDrawThread_OnCreditsResult);
S3RE_HOOK(0x00496c30, MenuDrawThread_OnCampaignEndResult, decltype(&MenuDrawThread_OnCampaignEndResult), Original_MenuDrawThread_OnCampaignEndResult,
          MenuDrawThread_OnCampaignEndResult);
S3RE_HOOK(0x004953d0, MenuDrawThread_OnLoadGameResult, decltype(&MenuDrawThread_OnLoadGameResult), Original_MenuDrawThread_OnLoadGameResult,
          MenuDrawThread_OnLoadGameResult);
S3RE_HOOK(0x00495130, MenuDrawThread_OnCampaignSelectResult, decltype(&MenuDrawThread_OnCampaignSelectResult),
          Original_MenuDrawThread_OnCampaignSelectResult, MenuDrawThread_OnCampaignSelectResult);
S3RE_HOOK(0x00495230, MenuDrawThread_OnCampaignResult, decltype(&MenuDrawThread_OnCampaignResult), Original_MenuDrawThread_OnCampaignResult,
          MenuDrawThread_OnCampaignResult);
S3RE_HOOK(0x00495300, MenuDrawThread_OnBriefingResult, decltype(&MenuDrawThread_OnBriefingResult), Original_MenuDrawThread_OnBriefingResult,
          MenuDrawThread_OnBriefingResult);
S3RE_HOOK(0x00495450, MenuDrawThread_OnConnectionResult, decltype(&MenuDrawThread_OnConnectionResult), Original_MenuDrawThread_OnConnectionResult,
          MenuDrawThread_OnConnectionResult);
S3RE_HOOK(0x00495e40, MenuDrawThread_OnLobbyResult, decltype(&MenuDrawThread_OnLobbyResult), Original_MenuDrawThread_OnLobbyResult,
          MenuDrawThread_OnLobbyResult);
S3RE_HOOK(0x00495d30, MenuDrawThread_OnLogonResult, decltype(&MenuDrawThread_OnLogonResult), Original_MenuDrawThread_OnLogonResult,
          MenuDrawThread_OnLogonResult);
S3RE_HOOK(0x00495fb0, MenuDrawThread_OnGameSetupResult, decltype(&MenuDrawThread_OnGameSetupResult), Original_MenuDrawThread_OnGameSetupResult,
          MenuDrawThread_OnGameSetupResult);
S3RE_HOOK(0x00496c50, MenuDrawThread_PopEvent, decltype(&MenuDrawThread_PopEvent), Original_MenuDrawThread_PopEvent, MenuDrawThread_PopEvent);
S3RE_HOOK(0x00496c90, MenuDrawThread_ExitMenus,decltype(&MenuDrawThread_ExitMenus), Original_MenuDrawThread_ExitMenus,
          MenuDrawThread_ExitMenus);
S3RE_HOOK(0x00496cd0, MenuDrawThread_RunModalDialog, decltype(&MenuDrawThread_RunModalDialog), Original_MenuDrawThread_RunModalDialog,
          MenuDrawThread_RunModalDialog);
S3RE_HOOK(0x00496f20, MenuDrawThread_ShowMessageBox3, decltype(&MenuDrawThread_ShowMessageBox3), Original_MenuDrawThread_ShowMessageBox3,
          MenuDrawThread_ShowMessageBox3);
S3RE_HOOK(0x00496d50, MenuDrawThread_ShowMessageBox, decltype(&MenuDrawThread_ShowMessageBox), Original_MenuDrawThread_ShowMessageBox,
          MenuDrawThread_ShowMessageBox);
S3RE_HOOK(0x00497020, MenuDrawThread_IsCDPresent, decltype(&MenuDrawThread_IsCDPresent), Original_MenuDrawThread_IsCDPresent,
          MenuDrawThread_IsCDPresent);
S3RE_HOOK(0x00497c40, MenuDrawThread_OnVideoFinished, decltype(&MenuDrawThread_OnVideoFinished), Original_MenuDrawThread_OnVideoFinished,
          MenuDrawThread_OnVideoFinished);
S3RE_HOOK(0x00497d20, MenuDrawThread_SetCursor, decltype(&MenuDrawThread_SetCursor), Original_MenuDrawThread_SetCursor,
          MenuDrawThread_SetCursor);
S3RE_HOOK(0x00497d50, MenuDrawer_Construct, decltype(&MenuDrawer_Construct), Original_MenuDrawer_Construct, MenuDrawer_Construct);
S3RE_HOOK(0x00497e50, MenuDrawer_DrawAndFlip, decltype(&MenuDrawer_DrawAndFlip), Original_MenuDrawer_DrawAndFlip, MenuDrawer_DrawAndFlip);
S3RE_HOOK(0x00497ed0, MenuDrawer_SetDisplayMode, decltype(&MenuDrawer_SetDisplayMode), Original_MenuDrawer_SetDisplayMode,
          MenuDrawer_SetDisplayMode);
S3RE_HOOK(0x00498640, MenuDrawer_ReleaseSurfaces, decltype(&MenuDrawer_ReleaseSurfaces), Original_MenuDrawer_ReleaseSurfaces,
          MenuDrawer_ReleaseSurfaces);
S3RE_HOOK(0x00498690, MenuDrawer_RestoreSurfaces, decltype(&MenuDrawer_RestoreSurfaces), Original_MenuDrawer_RestoreSurfaces,
          MenuDrawer_RestoreSurfaces);

}  // namespace s3re::game
