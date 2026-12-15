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
// OnMessage10 (0x004941c0, CScreenElement slot 12; ECX = the element, +0x150)
//   and OnKeyDown (0x00494210, slot 17): while a video plays (menu state 10;
//   for a key: one other than VK_MENU 0x12, the low byte of the message's
//   second dword), OnVideoFinished and AL = 1; otherwise
//   CScreenElement::vf12 (0x415c80, not virtual) on the CScreen's element
//   with the message, EAX = its. Their else branches are the false starts
//   OnMessage10_tail 0x4941dc / OnKeyDown_tail 0x494235.
// OnMessageBoxResult (0x00495ce0, slot 19): code 1 or 2: RequestStop(code),
//   AL = 1. OnModalDialogResult (0x00495d00, slot 26): code 1, 2 or 11 the
//   same. Otherwise AL = 0.
// OnCreditsResult (0x00496170) / OnCampaignEndResult (0x00496c30): code 1 /
//   2: SetActualScreen(0, 0), AL = 1; else AL = 0.
// OnLoadGameResult (0x004953d0): 1: SetActualScreen(0, 0); 3: +0x144 = the
//   message's value, SetActualScreen(16, 0); 10: StartGameIfCD(g_installedCd
//   & g_cdUnk20) (below); else AL = 0.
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
// CDrawer(window?, graphics, unk9c) (0x00497d50): ret 0xc:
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
//   flag), +0x8c / +0x90 / +0x94 = 0. EAX: Release's.
// RestoreSurfaces (0x00498690, slot 4): CGameDrawer::RestoreSurfaces,
//   SetCursor(+0xa0). EAX: SetCursor's.

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/ui/member_test_kit.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::msvc6::rtti {
struct TypeDescriptor;
}  // namespace s3re::msvc6::rtti

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
// msvc6/crt_rtti.cpp
void* __cdecl Rtti_DynamicCast(void* inptr, std::int32_t vfDelta, const msvc6::rtti::TypeDescriptor* srcType,
                               const msvc6::rtti::TypeDescriptor* targetType, std::int32_t isReference);
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
struct IsvSList;
// watcom/isv_slist.cpp
std::uint32_t __fastcall WCIsvSListBase_ClearAndDestroy(IsvSList* self, void*);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// framework/directx_draw_thread.cpp
std::uint32_t __fastcall DirectX_CGameDrawThread_OnExit(void* self, void*);
// framework/directx_drawer.cpp
std::uint32_t __fastcall DirectX_CGameDrawer_ReleaseSurfaces(framework::CGameDrawer* self, void*, std::uint32_t);
std::uint32_t __fastcall DirectX_CGameDrawer_RestoreSurfaces(framework::CGameDrawer* self, void*);
// framework/directx_drawer_lifetime.cpp
void* __fastcall DirectX_CGameDrawer_Construct(void* self, void*, void* directDraw);
// framework/directx_gamebase.cpp
std::uint32_t __fastcall DirectX_CGameThread_RequestStop(void* self, void*, std::uint32_t result);
// framework/game_config_fields.cpp
std::uint32_t __fastcall GameConfig_Byte58(const GameConfig* self, void*);
std::uint32_t __fastcall GameConfig_Dword94(const GameConfig* self, void*);
std::uint32_t __fastcall GameConfig_FindCDByValue(GameConfig* self, void*, std::int32_t which);
std::uint32_t __fastcall GetMemberDword8C(const void* self, void*);
std::uint32_t __fastcall GetMemberDword90(const void* self, void*);
// framework/win32_synchronize.cpp
std::uint32_t __fastcall Win32_CMessagedThread_PostThreadMessage(void* self, void*, std::uint32_t message,
                                                                 std::uint32_t wParam, std::uint32_t lParam);
// framework/win32_timer.cpp
std::uint32_t __fastcall Win32_CTimer_Stop(game::framework::CTimer* self, void*);
// graphics/directx_surface.cpp
std::uint32_t __fastcall DirectX_CSurface_DDBltFast(framework::CSurface* self, void*, std::uint32_t x, std::uint32_t y, void* src,
                                                    const RECT* srcRect, std::uint32_t flags);
// graphics/gfx_files.cpp
void __fastcall CGraphicsData_Close(gfx::CGraphicsData* self, void*);
// logic/message_queue.cpp
std::uint32_t* __fastcall MessageQueue_Pop(MessageQueue* self, void*);
// ui/drawer_stop_video.cpp
void __fastcall MenuDrawer_StopVideo(std::uintptr_t self, void*);
// ui/game_settings_lifetime.cpp
void __fastcall GameSettings_Reset(GameSettings* self, void*);
// ui/game_settings_load.cpp
std::uint32_t __fastcall GameSettings_IsMultiplayer(GameSettings* self, void*);
// ui/menu_draw_thread_lifetime.cpp
std::uint32_t __fastcall MenusDrawThread_Destroy(std::uintptr_t handlePart, void*);
// ui/menu_drawer_cursor.cpp
std::uint32_t __fastcall MenuDrawer_SetCursor(game::menus::CDrawer* self, void*, std::int32_t cursor);
// ui/menu_thread_members.cpp
std::uint32_t __fastcall MenuDrawThread_ExitMenus(menus::CDrawThread* self, void*, std::uint32_t code);
std::uint32_t __fastcall MenuDrawThread_IsCDPresent(menus::CDrawThread*, void*, std::uint32_t value);
std::uint32_t __fastcall MenuDrawThread_OnVideoFinished(menus::CDrawThread* self, void*);
// ui/menu_thread_screens.cpp
std::uint32_t __fastcall MenuDrawThread_SetActualScreen(menus::CDrawThread* self, void*, std::uint32_t state,
                                                        std::uint32_t screen);
// ui/screen_element.cpp
std::uint32_t __fastcall CScreenElement_Destroy(void* self, void*);
std::uint32_t __fastcall CScreenElement_DrawClipped(ui::CScreenElement* self, void*, std::uint32_t surface, const RECT* clip);
// ui/ui_constant_slots.cpp
void CScreenElement_OnLButtonDown();
// ui/ui_dialog_globals.cpp
std::uint32_t __cdecl Dialog_Shutdown();
// ui/ui_dialog_setters.cpp
std::uint32_t __fastcall CScreen_InitDialogs(std::uintptr_t self, void*, std::uint32_t surface,
                                             std::uint32_t graphicsData);
// ui/ui_group_children.cpp
std::uint32_t __fastcall CScreenGroup_PushModal(ui::CScreenGroup* self, void*, std::uint32_t child);
// ui/ui_screen_queue.cpp
std::uint32_t __fastcall CScreenGroup_PopModal(ui::CScreenGroup* self, void*, std::uint32_t child);

namespace {

using menus::CDrawThread;
using menus::CDrawer;
using msvc6::String;

constexpr std::uintptr_t kDrawThreadDestroy = 0x00493140;      // Menus::CDrawThread::~CDrawThread
constexpr std::uintptr_t kScreenElementDestroy = 0x004156b0;   // CScreenElement::~CScreenElement (ours)
constexpr std::uintptr_t kListClearAndDestroy = 0x0060b560;    // WCIsvSListBase::clearAndDestroy (ours)
constexpr std::uintptr_t kTimerStop = 0x0060d3e0;              // Win32::CTimer::Stop (ours)
constexpr std::uintptr_t kDialogShutdown = 0x00416760;         // Dialog::Shutdown (ours)
constexpr std::uintptr_t kGameDrawThreadOnExit = 0x005b6670;   // DirectX::CGameDrawThread::OnExit (ours)
S3RE_CODE_CONSTANT std::uintptr_t kDrawerConstruct = S3RE_CODE(0x00497d50, MenuDrawer_Construct);        // Menus::priv::CDrawer::CDrawer (ours, below)
constexpr std::uintptr_t kVideoFinished = 0x00497c40;          // Menus::CDrawThread::OnVideoFinished (ours, below)
constexpr std::uintptr_t kElementVf12 = 0x00415c80;            // CScreenElement::vf12
constexpr std::uintptr_t kRequestStop = 0x005b64f0;            // DirectX::CGameThread::RequestStop (ours)
constexpr std::uintptr_t kSetActualScreen = 0x00494550;        // Menus::CDrawThread::SetActualScreen
constexpr std::uintptr_t kIsCDPresent = 0x00497020;            // Menus::CDrawThread::IsCDPresent (ours, below)
constexpr std::uintptr_t kExitMenus = 0x00496c90;              // Menus::CDrawThread::ExitMenus (ours, below)
constexpr std::uintptr_t kSettingsReset = 0x00433810;          // GameSettings::Reset (ours)
constexpr std::uintptr_t kIsMultiplayer = 0x004318d0;          // GameSettings::IsMultiplayer (ours)
S3RE_CODE_CONSTANT std::uintptr_t kMainMenuConstruct = S3RE_CODE(0x00474010, CMainMenu_Construct);      // Menus::priv::CMainMenu::CMainMenu
S3RE_CODE_CONSTANT std::uintptr_t kLobbyDialogConstruct = S3RE_CODE(0x0043e800, CLobbyDialog_Construct);   // Menus::priv::CLobbyDialog::CLobbyDialog
S3RE_CODE_CONSTANT std::uintptr_t kConnectionConstruct = S3RE_CODE(0x0047bf20, CConnectionDialog_Construct);    // Menus::priv::CConnectionDialog::CConnectionDialog
S3RE_CODE_CONSTANT std::uintptr_t kGameSetupConstruct = S3RE_CODE(0x00484410, CGameSetupDialog_Construct);     // Menus::priv::CGameSetupDialog::CGameSetupDialog
S3RE_CODE_CONSTANT std::uintptr_t kGameLaunchConstruct = S3RE_CODE(0x0048b8d0, CGameLaunchDialog_Construct);    // Menus::priv::CGameLaunchDialog::CGameLaunchDialog
S3RE_CODE_CONSTANT std::uintptr_t kNationSelectConstruct = S3RE_CODE(0x00476f10, CNationSelectDialog_Construct);  // Menus::priv::CNationSelectDialog::CNationSelectDialog
S3RE_CODE_CONSTANT std::uintptr_t kMessageBoxConstruct = S3RE_CODE(0x004927e0, CMessageBox_Construct);    // Menus::priv::CMessageBox::CMessageBox
constexpr std::uintptr_t kQueuePop = 0x00430980;               // MessageQueue::Pop (ours)
constexpr std::uintptr_t kPostThreadMessage = 0x0060f480;      // Win32::CMessagedThread::PostThreadMessage (ours)
constexpr std::uintptr_t kPushModal = 0x00417920;              // CScreenGroup::PushModal (ours)
constexpr std::uintptr_t kPopModal = 0x00417a30;               // CScreenGroup::PopModal (ours)
constexpr std::uintptr_t kFindCDByValue = 0x004131b0;          // GameConfig::FindCDByValue (ours)
constexpr std::uintptr_t kDynamicCast = 0x0061f9f0;            // __RTDynamicCast (CRT, cdecl)
constexpr std::uintptr_t kStopVideo = 0x00498d60;              // Menus::priv::CDrawer::StopVideo
constexpr std::uintptr_t kDrawerSetCursor = 0x004986b0;        // Menus::priv::CDrawer::SetCursor
constexpr std::uintptr_t kGetMemberDword90 = 0x00412360;       // the folded getter of +0x90 (ours)
constexpr std::uintptr_t kGetMemberDword8C = 0x00412350;       // the folded getter of +0x8c (ours)
constexpr std::uintptr_t kConfigDword94 = 0x00412370;          // GameConfig::Dword94 (ours)
constexpr std::uintptr_t kConfigByte58 = 0x00412290;           // GameConfig::Byte58 (ours)
constexpr std::uintptr_t kInitDialogs = 0x00417f30;            // CScreen::InitDialogs (ours)
constexpr std::uintptr_t kGameDrawerConstruct = 0x005b6c80;    // DirectX::CGameDrawer::CGameDrawer (ours)
constexpr std::uintptr_t kDrawClipped = 0x00415aa0;            // CScreenElement::DrawClipped (ours)
constexpr std::uintptr_t kDDBltFast = 0x005bf130;              // DirectX::CSurface::DDBltFast (ours)
constexpr std::uintptr_t kGraphicsClose = 0x005fa690;          // CGraphicsData::Close (ours)
constexpr std::uintptr_t kGameDrawerRelease = 0x005b7170;      // DirectX::CGameDrawer::ReleaseSurfaces (ours)
constexpr std::uintptr_t kGameDrawerRestore = 0x005b72e0;      // DirectX::CGameDrawer::RestoreSurfaces (ours)

constexpr std::uint32_t kElementPart = 0x150;      // the thread's CScreenElement (virtual base)
constexpr std::uint32_t kHandlePart = 4;           // the thread's handle part (the destructor's `this`)
constexpr std::uint32_t kScreenVbptr = 0x58;       // the CScreen's vbptr
constexpr std::uint32_t kScreenGroupPart = 0x38;   // the group of a screen modal dialogs go to
constexpr std::uint32_t kEventDwords = 5;
constexpr std::uint32_t kMessageExitMenus = 0x801;  // to the application's message thread
constexpr std::uint32_t kAppMessageThread = 0xc;    // g_app's Win32::CMessagedThread part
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
constexpr std::uint32_t kMainMenuBytes = 0x98c;
constexpr std::uint32_t kLobbyDialogBytes = 0x60dc;
constexpr std::uint32_t kConnectionBytes = 0x244;
constexpr std::uint32_t kGameSetupBytes = 0x3304;
constexpr std::uint32_t kGameLaunchBytes = 0xd1c;
constexpr std::uint32_t kNationSelectBytes = 0xc00;
constexpr std::uint32_t kMessageBoxBytes = 0x114;
constexpr std::uint32_t kDrawerBytes = 0xa4;

// The first mission of each race's campaign (OnCampaignSelectResult, codes
// 14..21).
constexpr std::int32_t kFirstMission[8] = {0, 8, 16, 24, 32, 40, 48, 60};

using Member0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Member1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Member2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Member3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);
using Member4 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d);
using Member5 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c, std::uint32_t d, std::uint32_t e);

template <typename T>
T* As(std::uintptr_t self) {
    return reinterpret_cast<T*>(self);
}

template <typename F>
std::uint32_t Call0(F function, std::uintptr_t self) {
    return reinterpret_cast<Member0>(function)(self, nullptr);
}
template <typename F>
std::uint32_t Call1(F function, std::uintptr_t self, std::uint32_t a) {
    return reinterpret_cast<Member1>(function)(self, nullptr, a);
}
template <typename F>
std::uint32_t Call2(F function, std::uintptr_t self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Member2>(function)(self, nullptr, a, b);
}
template <typename F>
std::uint32_t Call3(F function, std::uintptr_t self, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    return reinterpret_cast<Member3>(function)(self, nullptr, a, b, c);
}
template <typename F>
std::uint32_t Call5(F function, std::uintptr_t self, std::uint32_t a, std::uint32_t b, std::uint32_t c, std::uint32_t d,
                    std::uint32_t e) {
    return reinterpret_cast<Member5>(function)(self, nullptr, a, b, c, d, e);
}

std::uint32_t Address(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

CDrawThread* Thread(std::uintptr_t self) {
    return As<CDrawThread>(self);
}

// The CScreenElement virtual base of an object whose vbptr is at +4 (0 for
// no object).
std::uintptr_t ElementOf(std::uint32_t object) {
    if (object == 0) {
        return 0;
    }
    const auto* vbtable = *As<const std::int32_t* const>(object + 4);
    return object + 4 + vbtable[1];
}

// The CSurface virtual base of a surface object (its vbptr at +0).
std::uintptr_t SurfaceOf(std::uint32_t surface) {
    const auto* vbtable = *As<const std::int32_t* const>(surface);
    return surface + vbtable[1];
}

// The thread's CScreen element (its vbptr at +0x58).
std::uintptr_t ScreenElement(std::uintptr_t self) {
    const auto* vbtable = *As<const std::int32_t* const>(self + kScreenVbptr);
    return self + kScreenVbptr + vbtable[1];
}

// Slot `slot` of the object at `object`'s vtable, called with one argument.
std::uint32_t CallSlot1(std::uintptr_t object, int slot, std::uint32_t a) {
    const auto* vtable = *As<const std::uintptr_t* const>(object);
    return reinterpret_cast<Member1>(vtable[slot])(object, nullptr, a);
}
std::uint32_t CallSlot0(std::uintptr_t object, int slot) {
    const auto* vtable = *As<const std::uintptr_t* const>(object);
    return reinterpret_cast<Member0>(vtable[slot])(object, nullptr);
}

// Deletes a dialog through its element's scalar deleting destructor.
void DeleteDialog(std::uint32_t dialog) {
    const std::uintptr_t element = ElementOf(dialog);
    CallSlot1(element, 0, 1);
}

std::uint32_t SetActualScreen(std::uintptr_t self, std::uint32_t state, std::uint32_t screen) {
    return Call2(S3RE_CALL(kSetActualScreen, MenuDrawThread_SetActualScreen), self, state, screen);
}

// operator new + a constructor; the block is freed when the constructor
// throws (the original's unwind action), 0 when operator new fails.
struct Construction {
    std::uintptr_t constructor;
    std::uint32_t count;
    std::uint32_t args[5];
};

std::uint32_t RunConstructor(std::uint32_t block, const Construction& c) {
    switch (c.count) {
    case 3:
        return reinterpret_cast<Member3>(c.constructor)(block, nullptr, c.args[0], c.args[1], c.args[2]);
    case 4:
        return reinterpret_cast<Member4>(c.constructor)(block, nullptr, c.args[0], c.args[1], c.args[2], c.args[3]);
    default:
        return reinterpret_cast<Member5>(c.constructor)(block, nullptr, c.args[0], c.args[1], c.args[2], c.args[3],
                                                        c.args[4]);
    }
}

std::uint32_t NewObject(std::uint32_t size, const Construction& c) {
    const std::uint32_t block = Address(msvc6::GameOperatorNew(size));
    if (block == 0) {
        return 0;
    }
    std::uint32_t object = 0;
    __try {
        object = RunConstructor(block, c);
    } __finally {
        if (AbnormalTermination()) {
            msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(block)));
        }
    }
    return object;
}

std::uint32_t SelfArg(std::uintptr_t self) {
    return static_cast<std::uint32_t>(self);
}

// The main menu (state 0).
void ShowMainMenu(std::uintptr_t self) {
    const std::uint32_t menu =
        NewObject(kMainMenuBytes, {kMainMenuConstruct, 3, {Thread(self)->resources, SelfArg(self), 1}});
    SetActualScreen(self, kStateMainMenu, menu);
}

// A dialog taking (resources, thread, +0xf0, flag, 1).
void ShowSetupDialog(std::uintptr_t self, std::uintptr_t constructor, std::uint32_t size, std::uint32_t state,
                     std::uint32_t flag) {
    CDrawThread* const thread = Thread(self);
    const std::uint32_t dialog =
        NewObject(size, {constructor, 5, {thread->resources, SelfArg(self), thread->unk0f0, flag, 1}});
    SetActualScreen(self, state, dialog);
}

// A dialog taking (resources, thread, +0xf0, 1).
void ShowFourArgumentDialog(std::uintptr_t self, std::uintptr_t constructor, std::uint32_t size,
                            std::uint32_t state) {
    CDrawThread* const thread = Thread(self);
    const std::uint32_t dialog =
        NewObject(size, {constructor, 4, {thread->resources, SelfArg(self), thread->unk0f0, 1}});
    SetActualScreen(self, state, dialog);
}

// Starts the chosen game when its CD is in the drive.
void StartGameIfCD(std::uintptr_t self, std::uint32_t cd) {
    if (static_cast<std::uint8_t>(Call1(S3RE_CALL(kIsCDPresent, MenuDrawThread_IsCDPresent), self, cd)) != 0) {
        Thread(self)->menuState = kStateStartGame;
        Call1(S3RE_CALL(kExitMenus, MenuDrawThread_ExitMenus), self, 1);
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// Menus::CDrawThread: lifetime
// ---------------------------------------------------------------------------

// Purpose: Deletes the menu thread (called through its handle part).
std::uint32_t __fastcall MenuDrawThread_ScalarDeletingDestructor(std::uintptr_t part, void*, std::uint32_t flags) {
    const std::uintptr_t thread = part - kHandlePart;
    Call0(S3RE_CALL(kDrawThreadDestroy, MenusDrawThread_Destroy), thread + kHandlePart);
    Call0(S3RE_CALL(kScreenElementDestroy, CScreenElement_Destroy), thread + kElementPart);
    if ((flags & 1) != 0) {
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(thread));
    }
    return static_cast<std::uint32_t>(thread);
}

// Purpose: The menu thread's cleanup when it ends: closes the current screen
// and the menu resources, and remembers the chosen campaign mission.
std::uint32_t __fastcall MenuDrawThread_OnExit(menus::CDrawThread* self, void*) {
    CDrawThread* const thread = Thread(reinterpret_cast<std::uintptr_t>(self));
    Call0(S3RE_CALL(kListClearAndDestroy, watcom::WCIsvSListBase_ClearAndDestroy), Address(thread->lists) + 4);
    Call0(S3RE_CALL(kTimerStop, Win32_CTimer_Stop), thread->timer);
    CallSlot1(Address(thread->screen), 1, static_cast<std::uint32_t>(ElementOf(thread->current_screen)));
    if (thread->current_screen != 0) {
        DeleteDialog(thread->current_screen);
    }
    Call0(S3RE_CALL(kDialogShutdown, Dialog_Shutdown), ScreenElement(reinterpret_cast<std::uintptr_t>(self)));
    Call0(S3RE_CALL(kGameDrawThreadOnExit, DirectX_CGameDrawThread_OnExit), reinterpret_cast<std::uintptr_t>(self));
    if (thread->unk0f8 != 0) {
        CallSlot1(thread->unk0f8, 0, 1);
    }
    const std::uint32_t resources = thread->resources;
    thread->unk0f8 = 0;
    if (resources != 0) {
        CallSlot1(resources, 0, 1);
    }
    const std::int32_t mission = thread->unk144 + 1;
    thread->resources = 0;
    g_campaignMission = mission;
    return static_cast<std::uint32_t>(mission);
}

// Purpose: Creates the menus' drawer.
std::uint32_t __fastcall MenuDrawThread_CreateDrawer(menus::CDrawThread* self, void*) {
    CDrawThread* const thread = Thread(reinterpret_cast<std::uintptr_t>(self));
    const std::uint32_t drawer =
        NewObject(kDrawerBytes, {kDrawerConstruct, 3, {thread->unk0ec, thread->resources, thread->unk0f8}});
    thread->drawer = drawer;
    return drawer;
}

// ---------------------------------------------------------------------------
// Messages and results
// ---------------------------------------------------------------------------

// Purpose: Ends a playing video on message 0x10 (probably a mouse click);
// other messages go to the screen.
std::uint32_t __fastcall MenuDrawThread_OnMessage10(std::uintptr_t element, void*, std::uint32_t m0,
                                                    std::uint32_t m1, std::uint32_t m2, std::uint32_t m3,
                                                    std::uint32_t m4) {
    const std::uintptr_t self = element - kElementPart;
    if (Thread(self)->menuState == kStateVideo) {
        return (Call0(S3RE_CALL(kVideoFinished, MenuDrawThread_OnVideoFinished), self) & 0xffffff00u) |
               1;  // AL = 1, the rest left over
    }
    return Call5(S3RE_CALL(kElementVf12, CScreenElement_OnLButtonDown), ScreenElement(self), m0, m1, m2, m3, m4);
}

// Purpose: Ends a playing video on a key press (not Alt); other keys go to
// the screen.
std::uint32_t __fastcall MenuDrawThread_OnKeyDown(std::uintptr_t element, void*, std::uint32_t m0, std::uint32_t m1,
                                                  std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) {
    const std::uintptr_t self = element - kElementPart;
    if (static_cast<std::uint8_t>(m1) != kKeyMenu && Thread(self)->menuState == kStateVideo) {
        return (Call0(S3RE_CALL(kVideoFinished, MenuDrawThread_OnVideoFinished), self) & 0xffffff00u) | 1;
    }
    return Call5(S3RE_CALL(kElementVf12, CScreenElement_OnLButtonDown), ScreenElement(self), m0, m1, m2, m3, m4);
}

// Purpose: A message box closed: its buttons 1 and 2 end the thread with
// that result.
std::uint32_t __fastcall MenuDrawThread_OnMessageBoxResult(menus::CDrawThread* self, void*, std::uint32_t,
                                                           std::uint32_t, std::uint32_t, std::uint32_t code,
                                                           std::uint32_t) {
    if (code < 1 || code > 2) {
        return 0;
    }
    Call1(S3RE_CALL(kRequestStop, DirectX_CGameThread_RequestStop), reinterpret_cast<std::uintptr_t>(self), code);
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
    Call1(S3RE_CALL(kRequestStop, DirectX_CGameThread_RequestStop), reinterpret_cast<std::uintptr_t>(self), code);
    return 1;
}

// Purpose: The credits closed: back to the main screen.
std::uint32_t __fastcall MenuDrawThread_OnCreditsResult(menus::CDrawThread* self, void*, std::uint32_t, std::uint32_t,
                                                        std::uint32_t, std::uint32_t code, std::uint32_t) {
    if (code != kResultBack) {
        return 0;
    }
    SetActualScreen(reinterpret_cast<std::uintptr_t>(self), kStateMainMenu, 0);
    return 1;
}

// Purpose: The end-of-campaign screen closed: back to the main screen.
std::uint32_t __fastcall MenuDrawThread_OnCampaignEndResult(menus::CDrawThread* self, void*, std::uint32_t,
                                                            std::uint32_t, std::uint32_t, std::uint32_t code,
                                                            std::uint32_t) {
    if (code != kResultNext) {
        return 0;
    }
    SetActualScreen(reinterpret_cast<std::uintptr_t>(self), kStateMainMenu, 0);
    return 1;
}

// Purpose: The load-game dialog closed: back, open a campaign, or start the
// chosen game.
std::uint32_t __fastcall MenuDrawThread_OnLoadGameResult(menus::CDrawThread* self, void*, std::uint32_t, std::uint32_t,
                                                         std::uint32_t, std::uint32_t code, std::uint32_t value) {
    switch (code) {
    case kResultBack:
        SetActualScreen(reinterpret_cast<std::uintptr_t>(self), kStateMainMenu, 0);
        return 1;
    case kResultLoad:
        Thread(reinterpret_cast<std::uintptr_t>(self))->unk144 = static_cast<std::int32_t>(value);
        SetActualScreen(reinterpret_cast<std::uintptr_t>(self), kStateCampaign, 0);
        return 1;
    case kResultStartMission:
        StartGameIfCD(reinterpret_cast<std::uintptr_t>(self), static_cast<std::uint32_t>(g_installedCd & g_cdUnk20));
        return 1;
    default:
        return 0;
    }
}

// Purpose: The race chosen for a campaign (or back to the main screen).
std::uint32_t __fastcall MenuDrawThread_OnCampaignSelectResult(menus::CDrawThread* self, void*, std::uint32_t,
                                                               std::uint32_t, std::uint32_t, std::uint32_t code,
                                                               std::uint32_t) {
    CDrawThread* const thread = Thread(reinterpret_cast<std::uintptr_t>(self));
    thread->unk144 = -1;
    if (code == kResultBack) {
        thread->unk144 = -1;
        SetActualScreen(reinterpret_cast<std::uintptr_t>(self), kStateMainMenu, 0);
    } else if (code >= kResultFirstRace && code < kResultFirstRace + 8) {
        thread->unk144 = kFirstMission[code - kResultFirstRace];
    } else {
        return 0;
    }
    if (static_cast<std::uint32_t>(thread->unk144) != kNoMission) {
        SetActualScreen(reinterpret_cast<std::uintptr_t>(self), kStateCampaign, 0);
    }
    return 1;
}

// Purpose: The campaign screen closed: the main menu, or start the mission.
std::uint32_t __fastcall MenuDrawThread_OnCampaignResult(menus::CDrawThread* self, void*, std::uint32_t, std::uint32_t,
                                                         std::uint32_t, std::uint32_t code, std::uint32_t) {
    if (code == kResultBack) {
        ShowMainMenu(reinterpret_cast<std::uintptr_t>(self));
        return 1;
    }
    if (code == kResultNext) {
        StartGameIfCD(reinterpret_cast<std::uintptr_t>(self), static_cast<std::uint32_t>(g_installedCd));
        return 1;
    }
    return 0;
}

// Purpose: The mission briefing closed: the main menu (settings reset), or
// start the mission.
std::uint32_t __fastcall MenuDrawThread_OnBriefingResult(menus::CDrawThread* self, void*, std::uint32_t, std::uint32_t,
                                                         std::uint32_t, std::uint32_t code, std::uint32_t) {
    if (code == kResultBack) {
        Call0(S3RE_CALL(kSettingsReset, GameSettings_Reset), g_gameSettings.address());
        ShowMainMenu(reinterpret_cast<std::uintptr_t>(self));
        return 1;
    }
    if (code == kResultNext) {
        StartGameIfCD(reinterpret_cast<std::uintptr_t>(self), static_cast<std::uint32_t>(g_installedCd));
        return 1;
    }
    return 0;
}

namespace {

// OnConnectionResult / OnLobbyResult.
std::uint32_t OnSessionChosen(std::uintptr_t self, std::uint32_t code, std::uint32_t origin) {
    switch (code) {
    case kResultBack:
        ShowMainMenu(self);
        return 1;
    case kResultSetup:
        Thread(self)->lobby_origin = origin;
        ShowSetupDialog(self, kGameSetupConstruct, kGameSetupBytes, kStateGameSetup, 0);
        return 1;
    case kResultLaunch:
        Thread(self)->lobby_origin = origin;
        ShowSetupDialog(self, kGameLaunchConstruct, kGameLaunchBytes, kStateGameLaunch, 0);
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
    return OnSessionChosen(reinterpret_cast<std::uintptr_t>(self), code, kOriginConnection);
}

// Purpose: The lobby closed: the same choices as the connection dialog.
std::uint32_t __fastcall MenuDrawThread_OnLobbyResult(menus::CDrawThread* self, void*, std::uint32_t, std::uint32_t,
                                                      std::uint32_t, std::uint32_t code, std::uint32_t) {
    return OnSessionChosen(reinterpret_cast<std::uintptr_t>(self), code, kOriginLobby);
}

// Purpose: The lobby logon closed: the main menu, the lobby, or quit.
std::uint32_t __fastcall MenuDrawThread_OnLogonResult(menus::CDrawThread* self, void*, std::uint32_t, std::uint32_t,
                                                      std::uint32_t, std::uint32_t code, std::uint32_t) {
    switch (code) {
    case kResultBack:
        ShowMainMenu(reinterpret_cast<std::uintptr_t>(self));
        return 1;
    case kResultNext:
        ShowFourArgumentDialog(reinterpret_cast<std::uintptr_t>(self), kLobbyDialogConstruct, kLobbyDialogBytes, kStateLobby);
        return 1;
    case kResultQuit:
        Thread(reinterpret_cast<std::uintptr_t>(self))->menuState = kStateQuit;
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
    CDrawThread* const thread = Thread(reinterpret_cast<std::uintptr_t>(self));
    if (code == kResultNext) {
        // operator new first; IsMultiplayer is asked only for the constructor.
        const std::uint32_t block = Address(msvc6::GameOperatorNew(kGameLaunchBytes));
        std::uint32_t dialog = 0;
        if (block != 0) {
            // sete al: the upper bytes of the flag argument are IsMultiplayer's.
            const std::uint32_t multiplayer =
                Call0(S3RE_CALL(kIsMultiplayer, GameSettings_IsMultiplayer), g_gameSettings.address());
            const std::uint32_t single = (multiplayer & 0xffffff00u) | ((multiplayer & 0xff) == 0 ? 1u : 0u);
            const Construction c{kGameLaunchConstruct, 5, {thread->resources, SelfArg(reinterpret_cast<std::uintptr_t>(self)), thread->unk0f0, single, 1}};
            __try {
                dialog = RunConstructor(block, c);
            } __finally {
                if (AbnormalTermination()) {
                    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(block)));
                }
            }
        }
        SetActualScreen(reinterpret_cast<std::uintptr_t>(self), kStateGameLaunch, dialog);
        return 1;
    }
    if (code != kResultBack) {
        return 0;
    }
    if (thread->lobby_origin == kOriginNone) {
        ShowMainMenu(reinterpret_cast<std::uintptr_t>(self));
    } else if (thread->lobby_origin == kOriginConnection) {
        ShowFourArgumentDialog(reinterpret_cast<std::uintptr_t>(self), kConnectionConstruct, kConnectionBytes, kStateConnection);
    } else {
        ShowFourArgumentDialog(reinterpret_cast<std::uintptr_t>(self), kLobbyDialogConstruct, kLobbyDialogBytes, kStateLobby);
    }
    return 1;
}

// ---------------------------------------------------------------------------
// Events, modal dialogs, message boxes
// ---------------------------------------------------------------------------

// Purpose: Takes the next menu event (5 dwords) from the event queue.
std::uint32_t __fastcall MenuDrawThread_PopEvent(menus::CDrawThread* self, void*, std::uint32_t out) {
    std::uint32_t event[kEventDwords];
    for (std::uint32_t& dword : event) {
        dword = *As<std::uint32_t>(Call0(S3RE_CALL(kQueuePop, MessageQueue_Pop), Thread(reinterpret_cast<std::uintptr_t>(self))->event_queue));
    }
    std::memcpy(As<std::uint32_t>(out), event, sizeof(event));
    return out;
}

// Purpose: Tells the application (once) that the menus are done, with the
// way they ended.
std::uint32_t __fastcall MenuDrawThread_ExitMenus(menus::CDrawThread* self, void*, std::uint32_t code) {
    CDrawThread* const thread = Thread(reinterpret_cast<std::uintptr_t>(self));
    if (thread->exiting != 0) {
        return thread->exiting;
    }
    const std::uint32_t result =
        Call3(S3RE_CALL(kPostThreadMessage, Win32_CMessagedThread_PostThreadMessage),
              reinterpret_cast<std::uintptr_t>(g_app.get()) + kAppMessageThread, kMessageExitMenus, code, 0);
    thread->exiting = 1;
    return result;
}

// Purpose: Shows a dialog modally: runs the thread's message loop until it
// closes.
std::uint32_t __fastcall MenuDrawThread_RunModalDialog(menus::CDrawThread* self, void*, std::uint32_t dialog) {
    CDrawThread* const thread = Thread(reinterpret_cast<std::uintptr_t>(self));
    ++thread->modal_depth;
    Call1(S3RE_CALL(kPushModal, CScreenGroup_PushModal), thread->current_screen + kScreenGroupPart,
          static_cast<std::uint32_t>(ElementOf(dialog)));
    const std::uint32_t result = CallSlot0(reinterpret_cast<std::uintptr_t>(self), 5);
    Call1(S3RE_CALL(kPopModal, CScreenGroup_PopModal), thread->current_screen + kScreenGroupPart,
          static_cast<std::uint32_t>(ElementOf(dialog)));
    --thread->modal_depth;
    return result;
}

namespace {

// ShowMessageBox / ShowMessageBox3 after the box was made.
std::uint32_t RunMessageBox(std::uintptr_t self, std::uint32_t box) {
    CDrawThread* const thread = Thread(self);
    thread->message_box = box;
    Call1(S3RE_CALL(kPushModal, CScreenGroup_PushModal), thread->current_screen + kScreenGroupPart,
          static_cast<std::uint32_t>(ElementOf(box)));
    const std::uint32_t result = CallSlot0(self, 5);
    thread->unk134 = 0;
    Call1(S3RE_CALL(kPopModal, CScreenGroup_PopModal), thread->current_screen + kScreenGroupPart,
          static_cast<std::uint32_t>(ElementOf(thread->message_box)));
    if (thread->message_box != 0) {
        DeleteDialog(thread->message_box);
    }
    thread->message_box = 0;
    return result;
}

}  // namespace

// Purpose: Shows a message box with two texts and waits for it.
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox3(menus::CDrawThread* self, void*, std::uint32_t a,
                                                        std::uint32_t b, std::uint32_t c) {
    CDrawThread* const thread = Thread(reinterpret_cast<std::uintptr_t>(self));
    thread->unk134 = 1;
    const std::uint32_t box =
        NewObject(kMessageBoxBytes, {kMessageBoxConstruct, 5, {thread->resources, a, b, c, 1}});
    return RunMessageBox(reinterpret_cast<std::uintptr_t>(self), box);
}

// Purpose: Shows a message box with one text and waits for it.
std::uint32_t __fastcall MenuDrawThread_ShowMessageBox(menus::CDrawThread* self, void*, std::uint32_t a,
                                                       std::uint32_t c) {
    CDrawThread* const thread = Thread(reinterpret_cast<std::uintptr_t>(self));
    String empty;
    empty.allocator = static_cast<std::uint8_t>(c);  // a leftover of the original's frame
    empty.ptr = nullptr;
    empty.len = 0;
    empty.res = 0;
    thread->unk134 = 1;
    const std::uint32_t box =
        NewObject(kMessageBoxBytes, {kMessageBoxConstruct, 5, {thread->resources, a, Address(&empty), c, 1}});
    const std::uint32_t result = RunMessageBox(reinterpret_cast<std::uintptr_t>(self), box);
    // The string's destructor, inlined: erase(0, npos), then drop its buffer.
    msvc6::detail::Erase(&empty, 0, msvc6::detail::Npos());
    if (empty.ptr != nullptr) {
        msvc6::detail::Release(empty.ptr);
    }
    return result;
}

// Purpose: Whether the CD with the given value is in a drive.
std::uint32_t __fastcall MenuDrawThread_IsCDPresent(menus::CDrawThread*, void*, std::uint32_t value) {
    return Call1(S3RE_CALL(kFindCDByValue, GameConfig_FindCDByValue), g_config.address(), value);
}

namespace {

std::uintptr_t MenuDrawer(std::uintptr_t self) {
    return reinterpret_cast<std::uint32_t>(S3RE_CALL(kDynamicCast, msvc6::Rtti_DynamicCast)(
        reinterpret_cast<void*>(Thread(self)->drawer), 0,
        reinterpret_cast<const msvc6::rtti::TypeDescriptor*>(type_descriptor::kCGameDrawer),
        reinterpret_cast<const msvc6::rtti::TypeDescriptor*>(type_descriptor::kMenusCDrawer), 0));
}

}  // namespace

// Purpose: After an intro video: stops it, sets up the dialogs again and
// shows the screen the video was started from.
std::uint32_t __fastcall MenuDrawThread_OnVideoFinished(menus::CDrawThread* self, void*) {
    CDrawThread* const thread = Thread(reinterpret_cast<std::uintptr_t>(self));
    Call0(S3RE_CALL(kStopVideo, MenuDrawer_StopVideo), MenuDrawer(reinterpret_cast<std::uintptr_t>(self)));
    const std::uint32_t resources = thread->resources;
    const std::uint32_t surface = Call0(S3RE_CALL(kGetMemberDword90, GetMemberDword90), thread->drawer);
    Call2(S3RE_CALL(kInitDialogs, CScreen_InitDialogs), Address(thread->screen), surface, resources);
    std::uint32_t dialog = 0;
    if (thread->unk108 == kStateNationSelect) {
        dialog = NewObject(kNationSelectBytes, {kNationSelectConstruct, 4, {thread->resources, SelfArg(reinterpret_cast<std::uintptr_t>(self)), 2, 1}});
    }
    SetActualScreen(reinterpret_cast<std::uintptr_t>(self), thread->unk108, dialog);
    return CallSlot0(ScreenElement(reinterpret_cast<std::uintptr_t>(self)), 7);
}

// Purpose: Sets the menus' mouse cursor.
std::uint32_t __fastcall MenuDrawThread_SetCursor(menus::CDrawThread* self, void*, std::uint32_t cursor) {
    return Call1(S3RE_CALL(kDrawerSetCursor, MenuDrawer_SetCursor), MenuDrawer(reinterpret_cast<std::uintptr_t>(self)), cursor);
}

// ---------------------------------------------------------------------------
// Menus::priv::CDrawer
// ---------------------------------------------------------------------------

// Purpose: Constructor of the menus' drawer: the menu resolution from the
// configuration (640 x 480 when the config asks for it).
std::uint32_t __fastcall MenuDrawer_Construct(std::uintptr_t self, void*, std::uint32_t a, std::uint32_t graphics,
                                              std::uint32_t c) {
    Call1(S3RE_CALL(kGameDrawerConstruct, DirectX_CGameDrawer_Construct), self, a);
    CDrawer* const drawer = As<CDrawer>(self);
    const std::uintptr_t config = g_config.address();
    drawer->width = static_cast<std::int32_t>(Call0(S3RE_CALL(kGetMemberDword8C, GetMemberDword8C), config));
    drawer->height = static_cast<std::int32_t>(Call0(S3RE_CALL(kGetMemberDword90, GetMemberDword90), config));
    drawer->depth = Call0(S3RE_CALL(kConfigDword94, GameConfig_Dword94), config);
    drawer->graphics = reinterpret_cast<gfx::CGraphicsData*>(static_cast<std::uintptr_t>(graphics));
    drawer->primary = 0;
    drawer->back = 0;
    drawer->mouse_surface = 0;
    drawer->unk9c = c;
    drawer->cursor = 0;
    drawer->vtable = vtables::kMenusCDrawer;
    if (static_cast<std::uint8_t>(Call0(S3RE_CALL(kConfigByte58, GameConfig_Byte58), config)) != 0) {
        drawer->width = kMenuWidthFixed;
        drawer->height = kMenuHeightFixed;
    }
    return static_cast<std::uint32_t>(self);
}

// Purpose: Draws a screen element into the back surface and copies it to
// the primary surface.
std::uint32_t __fastcall MenuDrawer_DrawAndFlip(std::uintptr_t self, void*, std::uint32_t element) {
    CDrawer* const drawer = As<CDrawer>(self);
    RECT clip{0, 0, drawer->width, drawer->height};
    RECT source{0, 0, drawer->width, drawer->height};
    Call2(S3RE_CALL(kDrawClipped, CScreenElement_DrawClipped), element, drawer->back, Address(&clip));
    const std::uintptr_t primary = SurfaceOf(drawer->primary);
    return Call5(S3RE_CALL(kDDBltFast, DirectX_CSurface_DDBltFast), primary, 0, 0, drawer->back, Address(&source), 0);
}

// Purpose: Asks the window to change the display mode (message 0x804).
std::uint32_t __fastcall MenuDrawer_SetDisplayMode(std::uintptr_t self, void*) {
    return static_cast<std::uint32_t>(
        g_importSendMessageA.get()(reinterpret_cast<void*>(static_cast<std::uintptr_t>(As<CDrawer>(self)->window)),
                                   kMessageSetDisplayMode, 1, 0));
}

// Purpose: Releases the menus' surfaces and graphics.
std::uint32_t __fastcall MenuDrawer_ReleaseSurfaces(std::uintptr_t self, void*, std::uint32_t flag) {
    CDrawer* const drawer = As<CDrawer>(self);
    g_importPostMessageA.get()(reinterpret_cast<void*>(static_cast<std::uintptr_t>(drawer->window)),
                               kMessageReleaseSurfaces, 0, 0);
    drawer->graphics->Close();
    const std::uint32_t result = Call1(S3RE_CALL(kGameDrawerRelease, DirectX_CGameDrawer_ReleaseSurfaces), self, flag);
    drawer->primary = 0;
    drawer->back = 0;
    drawer->mouse_surface = 0;
    return result;
}

// Purpose: Restores the menus' surfaces and the cursor.
std::uint32_t __fastcall MenuDrawer_RestoreSurfaces(std::uintptr_t self, void*) {
    Call0(S3RE_CALL(kGameDrawerRestore, DirectX_CGameDrawer_RestoreSurfaces), self);
    return Call1(S3RE_CALL(kDrawerSetCursor, MenuDrawer_SetCursor), self,
                 static_cast<std::uint32_t>(As<CDrawer>(self)->cursor));
}

using MessageFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t, std::uint32_t,
                                             std::uint32_t, std::uint32_t, std::uint32_t);

S3RE_HOOK(0x00493110, MenuDrawThread_ScalarDeletingDestructor, Member1,
          Original_MenuDrawThread_ScalarDeletingDestructor, MenuDrawThread_ScalarDeletingDestructor);
S3RE_HOOK(0x00493750, MenuDrawThread_OnExit, decltype(&MenuDrawThread_OnExit), Original_MenuDrawThread_OnExit, MenuDrawThread_OnExit);
S3RE_HOOK(0x00493800, MenuDrawThread_CreateDrawer, decltype(&MenuDrawThread_CreateDrawer), Original_MenuDrawThread_CreateDrawer,
          MenuDrawThread_CreateDrawer);
S3RE_HOOK(0x004941c0, MenuDrawThread_OnMessage10, MessageFn, Original_MenuDrawThread_OnMessage10,
          MenuDrawThread_OnMessage10);
S3RE_HOOK(0x00494210, MenuDrawThread_OnKeyDown, MessageFn, Original_MenuDrawThread_OnKeyDown,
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
S3RE_HOOK(0x00496c90, MenuDrawThread_ExitMenus, decltype(&MenuDrawThread_ExitMenus), Original_MenuDrawThread_ExitMenus,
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
S3RE_HOOK(0x00497d50, MenuDrawer_Construct, Member3, Original_MenuDrawer_Construct, MenuDrawer_Construct);
S3RE_HOOK(0x00497e50, MenuDrawer_DrawAndFlip, Member1, Original_MenuDrawer_DrawAndFlip, MenuDrawer_DrawAndFlip);
S3RE_HOOK(0x00497ed0, MenuDrawer_SetDisplayMode, Member0, Original_MenuDrawer_SetDisplayMode,
          MenuDrawer_SetDisplayMode);
S3RE_HOOK(0x00498640, MenuDrawer_ReleaseSurfaces, Member1, Original_MenuDrawer_ReleaseSurfaces,
          MenuDrawer_ReleaseSurfaces);
S3RE_HOOK(0x00498690, MenuDrawer_RestoreSurfaces, Member0, Original_MenuDrawer_RestoreSurfaces,
          MenuDrawer_RestoreSurfaces);


#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the thread at kThis in a random buffer
// (its vtable and the CScreen's fake, the CScreen's vbptr +0x58 leading to
// the element at +0x150; the current screen, the dialogs the stubbed
// constructors return and the drawer's surface are objects in the buffer
// with vbptrs); every callee a recording stub, the window messages through
// patched import slots. Compared: AL (the handlers) or EAX, the calls, the
// whole buffer.
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kScreen = 0x2400;   // the current screen (vbptr at +4)
constexpr std::size_t kDialog = 0x2600;   // what the dialog constructors return (vbptr at +4)
constexpr std::size_t kEvents = 0x2800;   // MessageQueue::Pop's dwords
constexpr std::size_t kOut = 0x2900;      // PopEvent's output
constexpr std::size_t kSurface = 0x2a00;  // the drawer's primary surface (vbptr at +0)
constexpr std::size_t kElement = 0x2c00;  // an element argument
constexpr std::size_t kFlags = 0x2e00;    // the stubs' choices (operator new fails, CD present, ...)

std::uint32_t Ptr(std::uintptr_t base, std::size_t offset) {
    return static_cast<std::uint32_t>(base + offset);
}

void Setup(test::Rng& r, std::uint8_t* b) {
    kit::FakeObject(b, kThis);
    kit::FakeObject(b, kThis + 0x54);
    kit::VbPtr(b, kThis + kScreenVbptr, static_cast<std::int32_t>(kElementPart - kScreenVbptr), 0);
    kit::VbPtr(b, kScreen + 4, 0x100, 1);
    kit::VbPtr(b, kDialog + 4, 0x80, 2);
    kit::VbPtr(b, kSurface, 0x40, 3);
    if (r.Chance(1, 4)) {
        kit::Put(b, kThis + 0x100, 0);
    } else {
        kit::Link(b, kThis + 0x100, kScreen);
    }
    kit::Put(b, kThis + 0xf8, 0);
    kit::Put(b, kThis + 0xf4, 0);
    if (r.Chance(2, 3)) {
        kit::Link(b, kThis + 0xf8, 0x2200);
        kit::FakeObject(b, 0x2200);
    }
    if (r.Chance(2, 3)) {
        kit::Link(b, kThis + 0xf4, 0x2300);
        kit::FakeObject(b, 0x2300);
    }
    const std::uint32_t states[] = {0, 2, 3, 7, 9, 10, 10, 16, 17, 17};
    kit::Put(b, kThis + 0x104, states[r.Below(10)]);
    kit::Put(b, kThis + 0x108, states[r.Below(10)]);
    kit::Put(b, kThis + 0x10c, r.Below(4) * 2 + (r.Chance(1, 4) ? 1 : 0));
    b[kThis + 0x140] = r.Chance(1, 2) ? 0 : static_cast<std::uint8_t>(r.Range(1, 255));
    kit::Put(b, kThis + 0x144, r.Chance(1, 4) ? 0xffffffffu : r.Below(70));
    if (r.Chance(1, 3)) {
        kit::Put(b, kThis + 0x130, 0);
    } else {
        kit::Link(b, kThis + 0x130, kDialog);
    }
    kit::Link(b, kThis + 0x8c, kSurface);  // the CDrawer members' primary surface
    b[kFlags] = static_cast<std::uint8_t>(r.Next32());
}

std::uint32_t Flag(int bit) {
    return (*reinterpret_cast<const std::uint8_t*>(kit::Current().base + kFlags) >> bit) & 1;
}

std::uint32_t MenuEffect(const kit::Call& call, const std::uint32_t*) {
    const std::uintptr_t base = kit::Current().base;
    const std::uint32_t hash = call.callee * 2654435761u + call.args[0] * 31 + call.args[1];
    switch (call.callee) {
    case msvc6::kOperatorNew:
        return Flag(0) != 0 && Flag(1) != 0 ? 0 : Ptr(base, kDialog);
    case kMainMenuConstruct:
    case kLobbyDialogConstruct:
    case kConnectionConstruct:
    case kGameSetupConstruct:
    case kGameLaunchConstruct:
    case kNationSelectConstruct:
    case kMessageBoxConstruct:
    case kDrawerConstruct:
        return Ptr(base, kDialog);
    case kIsCDPresent:
    case kFindCDByValue:
        return (hash & 0xffffff00u) | Flag(2);
    case kIsMultiplayer:
    case kConfigByte58:
        return (hash & 0xffffff00u) | Flag(3);
    case kQueuePop:
        return Ptr(base, kEvents + 4 * (kit::Current().log->size() % 8));
    case kDynamicCast:
        return Ptr(base, kElement);
    case kit::kVirtualId + 4 * 5:  // the modal loop: sees the modal depth
        return hash ^ *reinterpret_cast<const std::uint32_t*>(base + kThis + 0x13c);
    default:
        return hash ^ (hash >> 13);
    }
}

struct Functions {
    Member0 onExit = reinterpret_cast<Member0>(&MenuDrawThread_OnExit);
    MessageFn onKeyDown = &MenuDrawThread_OnKeyDown;
    MessageFn modalResult = reinterpret_cast<MessageFn>(&MenuDrawThread_OnModalDialogResult);
    MessageFn campaignSelect = reinterpret_cast<MessageFn>(&MenuDrawThread_OnCampaignSelectResult);
    MessageFn connection = reinterpret_cast<MessageFn>(&MenuDrawThread_OnConnectionResult);
    MessageFn gameSetup = reinterpret_cast<MessageFn>(&MenuDrawThread_OnGameSetupResult);
    Member1 runModal = reinterpret_cast<Member1>(&MenuDrawThread_RunModalDialog);
    Member2 messageBox = reinterpret_cast<Member2>(&MenuDrawThread_ShowMessageBox);
    Member1 drawAndFlip = &MenuDrawer_DrawAndFlip;
    Member3 drawer = &MenuDrawer_Construct;
};

template <typename Fn, typename CallFn>
void Pair(test::Context& ctx, const char* name, int cases, Fn original, Fn ours, CallFn call,
          std::uint32_t mask = 0xffffffffu) {
    kit::Compare(
        ctx, name, cases, Setup, [&](std::uintptr_t base, test::Rng& r) { return call(original, base, r); },
        [&](std::uintptr_t base, test::Rng& r) { return call(ours, base, r); }, mask, &MenuEffect);
}

// The handlers: a message with result codes 0..22 (mostly the handled ones).
std::uint32_t CallHandler(MessageFn fn, std::uintptr_t base, test::Rng& r, std::size_t part) {
    const std::uint32_t codes[] = {0, 1, 1, 2, 2, 3, 9, 10, 11, 12, 14, 17, 21, 22, 5};
    const std::uint32_t code = r.Chance(1, 8) ? r.Next32() : codes[r.Below(15)];
    const std::uint32_t m0 = r.Next32(), m1 = r.Next32(), m2 = r.Next32(), m4 = r.Next32();
    return fn(base + kThis + part, nullptr, m0, m1, m2, code, m4);
}

// The import slots of SendMessageA / PostMessageA, recorded for the test.
struct WindowMessages {
    WindowMessages() {
        const void* send = reinterpret_cast<const void*>(&kit::StdStub<g_importSendMessageA.original(), 0, 1, 2, 3>);
        const void* post = reinterpret_cast<const void*>(&kit::StdStub<g_importPostMessageA.original(), 0, 1, 2, 3>);
        test::PatchBytes(g_importSendMessageA.address(), &send, 4);
        test::PatchBytes(g_importPostMessageA.address(), &post, 4);
    }
    ~WindowMessages() {
        test::UnpatchBytes(g_importPostMessageA.address());
        test::UnpatchBytes(g_importSendMessageA.address());
    }
    WindowMessages(const WindowMessages&) = delete;
    WindowMessages& operator=(const WindowMessages&) = delete;
};

void CompareAll(test::Context& ctx, const Functions& f, int cases) {
    kit::Stubs stubs;
    stubs.This<kDrawThreadDestroy, 0>()
        .This<kScreenElementDestroy, 0>()
        .Cdecl<msvc6::kOperatorDelete, 1>()
        .Cdecl<msvc6::kOperatorNew, 1>()
        .This<kListClearAndDestroy, 0>()
        .This<kTimerStop, 0>()
        .This<kDialogShutdown, 0>()
        .This<kGameDrawThreadOnExit, 0>()
        .This<kDrawerConstruct, 3>()
        .This<kVideoFinished, 0>()
        .This<kElementVf12, 5>()
        .This<kRequestStop, 1>()
        .This<kSetActualScreen, 2>()
        .This<kIsCDPresent, 1>()
        .This<kExitMenus, 1>()
        .This<kSettingsReset, 0>()
        .This<kIsMultiplayer, 0>()
        .This<kMainMenuConstruct, 3>()
        .This<kLobbyDialogConstruct, 4>()
        .This<kConnectionConstruct, 4>()
        .This<kGameSetupConstruct, 5>()
        .This<kGameLaunchConstruct, 5>()
        .This<kNationSelectConstruct, 4>()
        .This<kMessageBoxConstruct, 5>()
        .This<kQueuePop, 0>()
        .This<kPostThreadMessage, 3>()
        .This<kPushModal, 1>()
        .This<kPopModal, 1>()
        .This<kFindCDByValue, 1>()
        .Cdecl<kDynamicCast, 5>()
        .This<kStopVideo, 0>()
        .This<kDrawerSetCursor, 1>()
        .This<kGetMemberDword90, 0>()
        .This<kGetMemberDword8C, 0>()
        .This<kConfigDword94, 0>()
        .This<kConfigByte58, 0>()
        .This<kInitDialogs, 2>()
        .This<kGameDrawerConstruct, 1>()
        .This<kDrawClipped, 2>()
        .This<kDDBltFast, 5>()
        .This<kGraphicsClose, 0>()
        .This<kGameDrawerRelease, 1>()
        .This<kGameDrawerRestore, 0>();
    WindowMessages messages;
    const auto m0 = [](Member0 fn, std::uintptr_t base, test::Rng&) { return fn(base + kThis, nullptr); };
    const auto m1 = [](Member1 fn, std::uintptr_t base, test::Rng& r) { return fn(base + kThis, nullptr, r.Next32()); };
    const auto handler = [](MessageFn fn, std::uintptr_t base, test::Rng& r) { return CallHandler(fn, base, r, 0); };
    const auto onElement = [](MessageFn fn, std::uintptr_t base, test::Rng& r) {
        return CallHandler(fn, base, r, kElementPart);
    };
    const auto key = [](MessageFn fn, std::uintptr_t base, test::Rng& r) {
        const std::uint32_t m1 = r.Chance(1, 3) ? kKeyMenu | (r.Next32() & 0xffffff00u) : r.Next32();
        const std::uint32_t m0 = r.Next32(), m2 = r.Next32(), m3 = r.Next32(), m4 = r.Next32();
        return fn(base + kThis + kElementPart, nullptr, m0, m1, m2, m3, m4);
    };
    Pair(ctx, "CDrawThread deleting", cases, Original_MenuDrawThread_ScalarDeletingDestructor,
         Member1{&MenuDrawThread_ScalarDeletingDestructor}, [](Member1 fn, std::uintptr_t base, test::Rng& r) {
             return fn(base + kThis + kHandlePart, nullptr, r.Below(4));
         });
    // OnExit: also the campaign mission it stores (a global; restored).
    const std::int32_t savedMission = g_campaignMission;
    Pair(ctx, "OnExit", cases, reinterpret_cast<Member0>(Original_MenuDrawThread_OnExit), f.onExit,
         [](Member0 fn, std::uintptr_t base, test::Rng&) {
             const std::uint32_t eax = fn(base + kThis, nullptr);
             return eax ^ (static_cast<std::uint32_t>(g_campaignMission) * 131);
         });
    g_campaignMission = savedMission;
    Pair(ctx, "CreateDrawer", cases, reinterpret_cast<Member0>(Original_MenuDrawThread_CreateDrawer), reinterpret_cast<Member0>(&MenuDrawThread_CreateDrawer), m0);
    // AL: the rest of EAX is OnVideoFinished's (the stub's) or vf12's.
    Pair(ctx, "OnMessage10", cases, Original_MenuDrawThread_OnMessage10, MessageFn{&MenuDrawThread_OnMessage10},
         onElement);
    Pair(ctx, "OnKeyDown", cases, Original_MenuDrawThread_OnKeyDown, f.onKeyDown, key);
    Pair(ctx, "OnMessageBoxResult", cases, reinterpret_cast<MessageFn>(Original_MenuDrawThread_OnMessageBoxResult),
         reinterpret_cast<MessageFn>(&MenuDrawThread_OnMessageBoxResult), handler, 0xff);
    Pair(ctx, "OnModalDialogResult", cases, reinterpret_cast<MessageFn>(Original_MenuDrawThread_OnModalDialogResult), f.modalResult, handler,
         0xff);
    Pair(ctx, "OnCreditsResult", cases, reinterpret_cast<MessageFn>(Original_MenuDrawThread_OnCreditsResult),
         reinterpret_cast<MessageFn>(&MenuDrawThread_OnCreditsResult), handler, 0xff);
    Pair(ctx, "OnCampaignEndResult", cases, reinterpret_cast<MessageFn>(Original_MenuDrawThread_OnCampaignEndResult),
         reinterpret_cast<MessageFn>(&MenuDrawThread_OnCampaignEndResult), handler, 0xff);
    Pair(ctx, "OnLoadGameResult", cases, reinterpret_cast<MessageFn>(Original_MenuDrawThread_OnLoadGameResult),
         reinterpret_cast<MessageFn>(&MenuDrawThread_OnLoadGameResult), handler, 0xff);
    Pair(ctx, "OnCampaignSelectResult", cases, reinterpret_cast<MessageFn>(Original_MenuDrawThread_OnCampaignSelectResult), f.campaignSelect,
         handler, 0xff);
    Pair(ctx, "OnCampaignResult", cases, reinterpret_cast<MessageFn>(Original_MenuDrawThread_OnCampaignResult),
         reinterpret_cast<MessageFn>(&MenuDrawThread_OnCampaignResult), handler, 0xff);
    Pair(ctx, "OnBriefingResult", cases, reinterpret_cast<MessageFn>(Original_MenuDrawThread_OnBriefingResult),
         reinterpret_cast<MessageFn>(&MenuDrawThread_OnBriefingResult), handler, 0xff);
    Pair(ctx, "OnConnectionResult", cases, reinterpret_cast<MessageFn>(Original_MenuDrawThread_OnConnectionResult), f.connection, handler, 0xff);
    Pair(ctx, "OnLobbyResult", cases, reinterpret_cast<MessageFn>(Original_MenuDrawThread_OnLobbyResult), reinterpret_cast<MessageFn>(&MenuDrawThread_OnLobbyResult),
         handler, 0xff);
    Pair(ctx, "OnLogonResult", cases, reinterpret_cast<MessageFn>(Original_MenuDrawThread_OnLogonResult), reinterpret_cast<MessageFn>(&MenuDrawThread_OnLogonResult),
         handler, 0xff);
    Pair(ctx, "OnGameSetupResult", cases, reinterpret_cast<MessageFn>(Original_MenuDrawThread_OnGameSetupResult), f.gameSetup, handler, 0xff);
    Pair(ctx, "PopEvent", cases, reinterpret_cast<Member1>(Original_MenuDrawThread_PopEvent), reinterpret_cast<Member1>(&MenuDrawThread_PopEvent),
         [](Member1 fn, std::uintptr_t base, test::Rng&) { return fn(test::AnyPointer(base + kThis), nullptr, Ptr(base, kOut)); });
    Pair(ctx, "ExitMenus", cases, reinterpret_cast<Member1>(Original_MenuDrawThread_ExitMenus), reinterpret_cast<Member1>(&MenuDrawThread_ExitMenus), m1, 0xff);
    const auto dialogArg = [](Member1 fn, std::uintptr_t base, test::Rng& r) {
        return fn(base + kThis, nullptr, r.Chance(1, 4) ? 0 : Ptr(base, kDialog));
    };
    Pair(ctx, "RunModalDialog", cases, reinterpret_cast<Member1>(Original_MenuDrawThread_RunModalDialog), f.runModal, dialogArg);
    Pair(ctx, "ShowMessageBox3", cases, reinterpret_cast<Member3>(Original_MenuDrawThread_ShowMessageBox3),
         reinterpret_cast<Member3>(&MenuDrawThread_ShowMessageBox3), [](Member3 fn, std::uintptr_t base, test::Rng& r) {
             const std::uint32_t a = r.Next32(), b = r.Next32(), c = r.Next32();
             return fn(base + kThis, nullptr, a, b, c);
         });
    // The local string's address differs between the runs: the stub records
    // it as a stack pointer (its first 16 bytes by contents).
    Pair(ctx, "ShowMessageBox", cases, reinterpret_cast<Member2>(Original_MenuDrawThread_ShowMessageBox), f.messageBox,
         [](Member2 fn, std::uintptr_t base, test::Rng& r) {
             const std::uint32_t a = r.Next32(), c = r.Next32();
             return fn(base + kThis, nullptr, a, c);
         });
    Pair(ctx, "IsCDPresent", cases, reinterpret_cast<Member1>(Original_MenuDrawThread_IsCDPresent), reinterpret_cast<Member1>(&MenuDrawThread_IsCDPresent), m1);
    Pair(ctx, "OnVideoFinished", cases, reinterpret_cast<Member0>(Original_MenuDrawThread_OnVideoFinished),
         reinterpret_cast<Member0>(&MenuDrawThread_OnVideoFinished), m0);
    Pair(ctx, "SetCursor", cases, reinterpret_cast<Member1>(Original_MenuDrawThread_SetCursor), reinterpret_cast<Member1>(&MenuDrawThread_SetCursor), m1);
    Pair(ctx, "CDrawer()", cases, Original_MenuDrawer_Construct, f.drawer,
         [](Member3 fn, std::uintptr_t base, test::Rng& r) {
             const std::uint32_t a = r.Next32(), b = r.Next32(), c = r.Next32();
             return fn(base + kThis, nullptr, a, b, c);
         });
    Pair(ctx, "CDrawer::DrawAndFlip", cases, Original_MenuDrawer_DrawAndFlip, f.drawAndFlip,
         [](Member1 fn, std::uintptr_t base, test::Rng&) { return fn(base + kThis, nullptr, Ptr(base, kElement)); });
    Pair(ctx, "CDrawer::SetDisplayMode", cases, Original_MenuDrawer_SetDisplayMode,
         Member0{&MenuDrawer_SetDisplayMode}, m0);
    Pair(ctx, "CDrawer::ReleaseSurfaces", cases, Original_MenuDrawer_ReleaseSurfaces,
         Member1{&MenuDrawer_ReleaseSurfaces}, m1);
    Pair(ctx, "CDrawer::RestoreSurfaces", cases, Original_MenuDrawer_RestoreSurfaces,
         Member0{&MenuDrawer_RestoreSurfaces}, m0);
}

// Deliberately wrong versions for the self-check.
std::uint32_t __fastcall WrongOnExit(std::uintptr_t self, void* edx) {
    const std::int32_t mission = Thread(self)->unk144;
    const std::uint32_t result = MenuDrawThread_OnExit(reinterpret_cast<menus::CDrawThread*>(self), edx);
    g_campaignMission = mission;  // without the + 1
    return result;
}
std::uint32_t __fastcall WrongOnKeyDown(std::uintptr_t element, void* edx, std::uint32_t m0, std::uint32_t m1,
                                        std::uint32_t m2, std::uint32_t m3, std::uint32_t m4) {
    return MenuDrawThread_OnMessage10(element, edx, m0, m1, m2, m3, m4);  // Alt ends the video too
}
std::uint32_t __fastcall WrongModalResult(std::uintptr_t self, void*, std::uint32_t, std::uint32_t, std::uint32_t,
                                          std::uint32_t code, std::uint32_t) {
    if (code < 1 || code > 2) {
        return 0;
    }
    Call1(kRequestStop, self, code);
    return 1;
}
std::uint32_t __fastcall WrongCampaignSelect(std::uintptr_t self, void* edx, std::uint32_t m0, std::uint32_t m1,
                                             std::uint32_t m2, std::uint32_t code, std::uint32_t m4) {
    return MenuDrawThread_OnCampaignSelectResult(reinterpret_cast<menus::CDrawThread*>(self), edx, m0, m1, m2, code == 21 ? 20 : code, m4);
}
std::uint32_t __fastcall WrongConnection(std::uintptr_t self, void*, std::uint32_t, std::uint32_t, std::uint32_t,
                                         std::uint32_t code, std::uint32_t) {
    return OnSessionChosen(self, code, kOriginLobby);
}
std::uint32_t __fastcall WrongGameSetup(std::uintptr_t self, void* edx, std::uint32_t m0, std::uint32_t m1,
                                        std::uint32_t m2, std::uint32_t code, std::uint32_t m4) {
    if (code == kResultBack && Thread(self)->lobby_origin == kOriginConnection) {
        ShowFourArgumentDialog(self, kLobbyDialogConstruct, kLobbyDialogBytes, kStateLobby);
        return 1;
    }
    return MenuDrawThread_OnGameSetupResult(reinterpret_cast<menus::CDrawThread*>(self), edx, m0, m1, m2, code, m4);
}
std::uint32_t __fastcall WrongRunModal(std::uintptr_t self, void*, std::uint32_t dialog) {
    CDrawThread* const thread = Thread(self);
    Call1(kPushModal, thread->current_screen + kScreenGroupPart, static_cast<std::uint32_t>(ElementOf(dialog)));
    const std::uint32_t result = CallSlot0(self, 5);
    Call1(kPopModal, thread->current_screen + kScreenGroupPart, static_cast<std::uint32_t>(ElementOf(dialog)));
    return result;
}
std::uint32_t __fastcall WrongMessageBox(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t c) {
    return MenuDrawThread_ShowMessageBox3(reinterpret_cast<menus::CDrawThread*>(self), edx, a, 0, c);
}
std::uint32_t __fastcall WrongDrawAndFlip(std::uintptr_t self, void*, std::uint32_t element) {
    CDrawer* const drawer = As<CDrawer>(self);
    RECT clip{0, 0, drawer->width, drawer->height};
    Call2(kDrawClipped, element, drawer->back, Address(&clip));
    return Call5(kDDBltFast, SurfaceOf(drawer->primary), 0, 0, drawer->back, Address(&clip), 1);
}
std::uint32_t __fastcall WrongDrawer(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t graphics,
                                     std::uint32_t c) {
    MenuDrawer_Construct(self, edx, a, graphics, c);
    As<CDrawer>(self)->unk9c = graphics;
    return static_cast<std::uint32_t>(self);
}

}  // namespace

S3RE_TEST(MenuThreadMembers_MatchOriginal) {
    CompareAll(ctx, Functions{}, 150);
}

S3RE_TEST(MenuThreadMembers_ComparisonDetectsWrongImplementation) {
    for (int k = 0; k < 10; ++k) {
        Functions wrong;
        switch (k) {
        case 0: wrong.onExit = &WrongOnExit; break;
        case 1: wrong.onKeyDown = &WrongOnKeyDown; break;
        case 2: wrong.modalResult = &WrongModalResult; break;
        case 3: wrong.campaignSelect = &WrongCampaignSelect; break;
        case 4: wrong.connection = &WrongConnection; break;
        case 5: wrong.gameSetup = &WrongGameSetup; break;
        case 6: wrong.runModal = &WrongRunModal; break;
        case 7: wrong.messageBox = &WrongMessageBox; break;
        case 8: wrong.drawAndFlip = &WrongDrawAndFlip; break;
        default: wrong.drawer = &WrongDrawer; break;
        }
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareAll(probe, wrong, 100);
        if (probe.failures() == 0) {
            ctx.Fail(__FILE__, __LINE__, "  wrong version %d not detected", k);
        }
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
