#pragma once

// The fields of CConsoleThread (the application object on WinMain's stack;
// vtable 0x6553fc; Dirk\Console.cpp) that our members use; the rest
// unknown. Members in console_thread_small.cpp and
// console_thread_members.cpp. The names in quotes are the variable names
// vf04 0x404b60 passes to Win32::ThrowOutOfMemory when a block can't be
// allocated.

#include "game/class_types.h"
#include "game/framework/thread_layout.h"
#include "game/framework/directx_game_app_layout.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game { struct CSiedlerMainWindowFields; }

namespace s3re::game {
struct CLogicThread;
struct MenuSharedData;
}
namespace s3re::game::framework {
struct CGameThread;
}
namespace s3re::game::lobby {
struct LobbyClient;
}

namespace s3re::game {

// CConsoleThread, the game's application: a DirectX::CGameAppDraw (+0x08 the
// instance, +0x14 the command line, +0x3c its main window).
#pragma warning(push)
#pragma warning(disable : 4250)  // (a part's functions inherited "by dominance", as meant)
struct ConsoleThreadFields : framework::CGameAppDraw {
    ConsoleThreadFields(void* instance, const char* programCommandLine, std::uint32_t show);  // 0x4043d0
    virtual ~ConsoleThreadFields() noexcept(false);     // 0x40a860; slot 0: 0x40a820
    std::uint32_t Initialize() override;                // own slot 4: 0x404b60 (EnterState)
    std::uint32_t Shutdown() override;                  // own slot 5: 0x405380 (LeaveState)
    framework::CWindow* CreateMainWindow(std::uint8_t* owns) override;  // own slot 6: 0x405b00
    framework::CGameDrawThread* GetDrawThread() override;               // own slot 7: 0x405b10
    void OnStart() override;                            // slot 4: 0x40b3f0
    std::uint32_t Main() override;                      // slot 5: 0x404860
    void OnExit() override;                             // slot 6: 0x404b10
    std::uint32_t OnThreadMessage(std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) override;  // slot 2: 0x405c20

    std::uint32_t game_state;     // +0x44 0, 1 or 2 (vf07, SetGameState; -demo sets 1)
    MessageQueue* console_queue;  // +0x48 "lpConsoleQueue": a CEventQueue(0x2000) made by vf04 (0x404bf3);
                                  //       passed to the menu draw thread (EnterMenus) and CLogicThread::Setup;
                                  //       LeaveState deletes it through its +4 subobject
    MessageQueue* object4c;        // +0x4c the queue to the network thread (EnterGame; deleted by LeaveGame
                                  //       through its +4 subobject's vtable)
    MessageQueue* object50;        // +0x50 the queue from the network thread (the same)
    CSiedlerMainWindowFields* main_window;    // +0x54 "lpMainWindow": the CSiedlerMainWindow (0xc8 bytes, vf04 0x404c53;
                                  //       vf06 returns it; Lobby_sub_45ae60, PostMessage)
    framework::CDirectDraw* direct_draw;    // +0x58 the DirectX::CDirectDraw (0xc bytes, vf04 0x404de2; its +4 the
                                  //       IDirectDraw); passed to the menu draw thread (EnterMenus)
    framework::CDIMouse* mouse;          // +0x5c "lpMouse": a DirectX::CDirectInputDevice (0x24 bytes, vf04 0x404f16)
    DrawDataView* object60;        // +0x60 the draw data (DrawData, EnterGame passes its address); destroyed by
                                  //       DrawData::~DrawData 0x405a50 and freed by LeaveGame
    framework::CEvent event64;          // +0x64 the draw event (a Win32::CEvent; EnterGame)
    framework::CEvent event78;          // +0x78 the draw-request event
    gfx::CDrawThread* draw_thread;  // +0x8c the draw thread (EnterGame; vf07 in state 1)
    s3re::game::CLogicThread* logic_90;       // +0x90 the logic thread (EnterGame)
    menus::CDrawThread* menu_draw_thread;  // +0x94 the menu draw thread (EnterMenus; vf07 in state 0)
    s3re::game::framework::CGameThread* menu_net;       // +0x98 the menu net thread (EnterMenus, with a network session)
    net::NetSession* net_session;    // +0x9c "lpNetSession" (0x9ac bytes, vf04 0x405258 with +0xb2); passed to
                                  //       Net_sub_470170 by LeaveGame
    framework::CGameThread* net_thread;  // +0xa0 the network (CNetThread) or echo (CNetBounceThread) thread (EnterGame),
                                  //       both CNetThreadBase
    s3re::game::MenuSharedData* menu_shared;    // +0xa4 a CMenuSharedData (EnterMenus, LeaveMenus)
    s3re::game::lobby::LobbyClient* lobby;          // +0xa8 "lpLobby" (0xb4 bytes, vf04 0x405093); CMenuSharedData's constructor
                                  //       arguments (EnterMenus) with +0xac
    CLobbyManager* lobby_manager;  // +0xac "lpLobbyManager" (0xf30 bytes, vf04 0x4050f8, made from +0xa8)
    std::uint8_t ready_b0;        // +0xb0 set when CountStartupStep reaches 4, cleared by LeaveGame
    std::uint8_t exiting_b1;      // +0xb1 set by OnExit; LeaveState then also destroys the objects vf04 made
    std::uint8_t network_b2;      // +0xb2 a network session (EnterMenus starts the menu net thread)
    std::uint8_t winsock_b3;      // +0xb3 WinSock works (EnterState: GameConfig::Byte39); the lobby objects need it
    std::uint32_t steps_b4;       // +0xb4 CountStartupStep's counter
    std::uint32_t step_key_b8;    // +0xb8 the value CountStartupStep counts
    std::uint32_t value_bc;       // +0xbc 14 or 15 (SetGameState from state 1)
    framework::CMutex mutex_c0;  // +0xc0
                                  // (+0xd4 the virtual bases follow)

    // <generated methods: python tools/class_methods.py gen>
    void* Construct(std::uintptr_t instance, std::uintptr_t cmdLine, std::uint32_t showCmd, std::uint32_t mostDerived);
    std::uint32_t CountStartupStep(std::uint32_t value);
    void DeleteDonePatchKeys(s3re::game::framework::CRegistryKey* key);
    void EnterGame();
    void EnterMenus(std::uint32_t flag);
    void EnterState();
    void InstallMissionCDGraphics();
    void LeaveGame();
    void LeaveMenus();
    void LeaveState();
    void ParseCommandLine();
    void ReleaseDirectDraw();
    void RenameOldMultiplayerMaps();
    void RunPatches();
    std::uint32_t SetDisplayMode(std::uint32_t mode);
    std::uint32_t SetGameState(std::uint32_t state, std::uint32_t flag);
    s3re::game::CSiedlerMainWindowFields* vf06(std::uint8_t* out) const;
    s3re::game::framework::CGameDrawThread* vf07() const;
    // </generated methods>
};
#pragma warning(pop)
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, game_state) == 0x44);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, console_queue) == 0x48);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, object4c) == 0x4c);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, main_window) == 0x54);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, direct_draw) == 0x58);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, mouse) == 0x5c);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, object60) == 0x60);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, event64) == 0x64);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, event78) == 0x78);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, draw_thread) == 0x8c);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, logic_90) == 0x90);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, menu_draw_thread) == 0x94);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, menu_net) == 0x98);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, net_session) == 0x9c);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, net_thread) == 0xa0);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, menu_shared) == 0xa4);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, lobby_manager) == 0xac);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, ready_b0) == 0xb0);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, network_b2) == 0xb2);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, value_bc) == 0xbc);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, commandLine) == 0x14);
static_assert(sizeof(void*) != 4 || offsetof(ConsoleThreadFields, mutex_c0) == 0xc0);
static_assert(sizeof(void*) != 4 || sizeof(ConsoleThreadFields) == 0x10c);
static_assert(sizeof(void*) != 4 || framework::kThreadPlace<ConsoleThreadFields> == 0xd8);
static_assert(sizeof(void*) != 4 || framework::kQueuePlace<ConsoleThreadFields> == 0x104);

}  // namespace s3re::game

#include "game/framework/console_thread_methods.h"
