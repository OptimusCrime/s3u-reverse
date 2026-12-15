#pragma once

// Layouts of the menu classes (Menus::*; Menus::CDrawThread::Update is in
// Dirk\netdialogs.cpp), named after their RTTI classes. Only the fields our code uses are named;
// unkXXX = unknown.

#include "game/class_types.h"
#include "game/ui/screen_element_layout.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::menus {

#pragma pack(push, 1)

// Menus::CDrawThread, the menu thread (RTTI: bases DirectX::CGameDrawThread
// -> DirectX::CGameThread -> Win32::CThread ... at +0, CScreen at +0x54, and
// CScreen's virtual base CScreenElement at +0x150, where the vtable
// 0x6583d8 is stored). Update 0x493880 runs the menu state machine.
struct CDrawThread {
    std::uint32_t vtable;        // +0x000 0x658474 (Win32::CThread's slots: 4 OnStart, 5 Main, 6 OnExit, ...)
    std::uint32_t handle_vtable;  // +0x004 0x658468 (the CWin32Handle part; the destructor's `this`)
    std::uint8_t unk008[0x29 - 8];
    std::uint8_t wait_while_inactive;  // +0x029 CGameThread: while the app is inactive, Main waits instead of
                                       //        stepping; 1 from the constructor (--stay-active clears it)
    std::uint8_t unk02a[0x44 - 0x2a];
    std::uint32_t drawer;        // +0x044 the Menus::priv::CDrawer (CreateDrawer; a DirectX::CGameDrawer)
    std::uint8_t unk048[0x54 - 0x48];
    std::uint8_t screen[0x94];   // +0x054 the CScreen part (vtable 0x65845c, vbptr +0x58; its virtual base
                                 //        CScreenElement at +0x150)
    std::uint32_t event_queue;   // +0x0e8 the MessageQueue of menu events (PopEvent; constructor argument 1)
    std::uint32_t unk0ec;        // +0x0ec constructor argument 2 (passed to the CDrawer)
    std::uint32_t unk0f0;        // +0x0f0 constructor argument 3 (passed to most dialogs)
    std::uint32_t resources;     // +0x0f4 0 at first; passed to every dialog and the CDrawer (deleted by OnExit)
    std::uint32_t unk0f8;        // +0x0f8 deleted by OnExit and the destructor
    std::uint32_t timer;         // +0x0fc a Win32::CTimer (made by the constructor)
    std::uint32_t current_screen;  // +0x100 the screen being shown (its +0x38: the group modal dialogs go to)
    std::uint32_t menuState;     // +0x104 0x14: start the startup map, 4: start the game
    std::uint32_t unk108;        // +0x108 the state the video started from (0x11: the nation selection)
    std::uint32_t lobby_origin;  // +0x10c 2: the dialogs were opened from the connection dialog, 7: the lobby
    std::uint8_t unk110;         // +0x110 constructor argument 4 (set: start in state 3)
    std::uint8_t unk111[3];
    std::uint8_t lists[0x130 - 0x114];  // +0x114 a Win32::CObject with a WCIsvSList at +0x118
    std::uint32_t message_box;   // +0x130 the CMessageBox being shown (ShowMessageBox)
    std::uint8_t unk134;         // +0x134 1 while a message box is shown; 0 when vf13 is about to start the
                                 //        startup map (checked by our hook)
    std::uint8_t unk135[0x13c - 0x135];
    std::int32_t modal_depth;    // +0x13c RunModalDialog's nesting
    std::uint8_t exiting;        // +0x140 ExitMenus posted its message
    std::uint8_t unk141[3];
    std::int32_t unk144;         // +0x144 set to -1 when a loaded game starts; the campaign mission chosen
    std::uint8_t unk148;         // +0x148
    std::uint8_t unk149[0x150 - 0x149];
    ui::CScreenElement element;  // +0x150 the CScreen's virtual base

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t CreateDrawer();
    std::uint32_t ExitMenus(std::uint32_t code);
    std::uint32_t IsCDPresent(std::uint32_t value);
    std::uint32_t OnBriefingResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnCampaignEndResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnCampaignResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnCampaignSelectResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnConnectionResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnCreditsResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnExit();
    std::uint32_t OnGameLaunchResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnGameSetupResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnKeyDown(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4);
    std::uint32_t OnLoadGameResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t value);
    std::uint32_t OnLobbyResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnLogonResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnMainMenuResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnMessage10(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4);
    std::uint32_t OnMessageBoxResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnModalDialogResult(std::uint32_t arg2, std::uint32_t arg3, std::uint32_t arg4, std::uint32_t code, std::uint32_t arg6);
    std::uint32_t OnResultMessage(std::uint32_t m0, std::uint32_t m1, std::uint32_t m2, std::uint32_t m3, std::uint32_t m4);
    std::uint32_t OnStart();
    std::uint32_t OnVideoFinished();
    std::uint32_t PopEvent(std::uint32_t out);
    std::uint32_t RunModalDialog(std::uint32_t dialog);
    std::uint32_t ScalarDeletingDestructor(std::uint32_t flags);
    std::uint32_t SetActualScreen(std::uint32_t state, std::uint32_t screen);
    std::uint32_t SetCursor(std::uint32_t cursor);
    std::uint32_t ShowMessageBox(std::uint32_t a, std::uint32_t c);
    std::uint32_t ShowMessageBox3(std::uint32_t a, std::uint32_t b, std::uint32_t c);
    // </generated methods>
};
static_assert(offsetof(CDrawThread, drawer) == 0x44);
static_assert(offsetof(CDrawThread, screen) == 0x54);
static_assert(offsetof(CDrawThread, event_queue) == 0xe8);
static_assert(offsetof(CDrawThread, resources) == 0xf4);
static_assert(offsetof(CDrawThread, current_screen) == 0x100);
static_assert(offsetof(CDrawThread, menuState) == 0x104);
static_assert(offsetof(CDrawThread, lobby_origin) == 0x10c);
static_assert(offsetof(CDrawThread, lists) == 0x114);
static_assert(offsetof(CDrawThread, message_box) == 0x130);
static_assert(offsetof(CDrawThread, unk134) == 0x134);
static_assert(offsetof(CDrawThread, modal_depth) == 0x13c);
static_assert(offsetof(CDrawThread, unk144) == 0x144);
static_assert(offsetof(CDrawThread, element) == 0x150);

// Menus::priv::CDrawer (vtable 0x6584f8; 0xa4 bytes, made by
// CDrawThread::CreateDrawer): the menus' DirectX::CGameDrawer.
struct CDrawer {
    std::uint32_t vtable;        // +0x00
    std::uint8_t unk004[0xc - 4];
    std::uint32_t window;        // +0x0c the HWND (CGameDrawer)
    std::uint8_t unk010[0x80 - 0x10];
    std::int32_t width;          // +0x80 the menu resolution (the config's, or 640 x 480)
    std::int32_t height;         // +0x84
    std::uint32_t depth;         // +0x88 the config's colour depth (GameConfig::Dword94)
    std::uint32_t primary;       // +0x8c the primary surface (its CSurface through its vbptr)
    std::uint32_t back;          // +0x90 the surface the menus are drawn into
    std::uint32_t mouse_surface; // +0x94 the Dirk::CMouseSurface of the software cursor (0: Windows draws it)
    gfx::CGraphicsData* graphics;  // +0x98 (constructor argument 2; closed by ReleaseSurfaces)
    std::uint32_t unk9c;         // +0x9c constructor argument 3
    std::int32_t cursor;         // +0xa0 the current mouse cursor (RestoreSurfaces sets it again)
};
static_assert(offsetof(CDrawer, window) == 0x0c);
static_assert(offsetof(CDrawer, width) == 0x80);
static_assert(offsetof(CDrawer, graphics) == 0x98);
static_assert(sizeof(CDrawer) == 0xa4);

#pragma pack(pop)

}  // namespace s3re::game::menus
#include "game/ui/menu_draw_thread_methods.h"
