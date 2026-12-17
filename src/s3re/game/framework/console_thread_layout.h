#pragma once

// The fields of CConsoleThread (the application object on WinMain's stack;
// vtable 0x6553fc; Dirk\Console.cpp) that our members use; the rest
// unknown. Members in console_thread_small.cpp and
// console_thread_members.cpp. The names in quotes are the variable names
// vf04 0x404b60 passes to Win32::ThrowOutOfMemory when a block can't be
// allocated.

#include "game/class_types.h"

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

#pragma pack(push, 1)
// A Win32::CEvent embedded in the console thread (0x14 bytes): LeaveGame
// calls slot 1 of the vtable at its +4 (probably Close).
struct EventObject {
    std::uint32_t head;    // +0x00
    std::uint32_t vtable;  // +0x04
    std::uint8_t rest[0x14 - 8];
};
static_assert(sizeof(EventObject) == 0x14);

struct ConsoleThreadFields {
    std::uint32_t vtable;         // +0x00 0x6553fc
    std::uint8_t unk004[4];
    std::uint32_t value08;        // +0x08 EnterState passes it to CCDAudio::Init (with the window's HWND)
    std::uint8_t unk00c[0x14 - 0xc];
    const char* command_line;     // +0x14 the program's command line (ParseCommandLine)
    std::uint8_t unk018[0x44 - 0x18];
    std::uint32_t game_state;     // +0x44 0, 1 or 2 (vf07, SetGameState; -demo sets 1)
    std::uint32_t console_queue;  // +0x48 "lpConsoleQueue": a CEventQueue(0x2000) made by vf04 (0x404bf3);
                                  //       passed to the menu draw thread (EnterMenus) and CLogicThread::Setup;
                                  //       LeaveState deletes it through its +4 subobject
    std::uint32_t object4c;       // +0x4c the queue to the network thread (EnterGame; deleted by LeaveGame
                                  //       through its +4 subobject's vtable)
    std::uint32_t object50;       // +0x50 the queue from the network thread (the same)
    CSiedlerMainWindowFields* main_window;    // +0x54 "lpMainWindow": the CSiedlerMainWindow (0xc8 bytes, vf04 0x404c53;
                                  //       vf06 returns it; Lobby_sub_45ae60, PostMessage)
    std::uint32_t direct_draw;    // +0x58 the DirectX::CDirectDraw (0xc bytes, vf04 0x404de2; its +4 the
                                  //       IDirectDraw); passed to the menu draw thread (EnterMenus)
    framework::CDIMouse* mouse;          // +0x5c "lpMouse": a DirectX::CDirectInputDevice (0x24 bytes, vf04 0x404f16)
    std::uint32_t object60;       // +0x60 the draw data (DrawData, EnterGame passes its address); destroyed by
                                  //       DrawData::~DrawData 0x405a50 and freed by LeaveGame
    EventObject event64;          // +0x64 the draw event (a Win32::CEvent; EnterGame)
    EventObject event78;          // +0x78 the draw-request event
    std::uint32_t value8c;        // +0x8c the draw thread (EnterGame; vf07 in state 1)
    s3re::game::CLogicThread* logic_90;       // +0x90 the logic thread (EnterGame)
    std::uint32_t value94;        // +0x94 the menu draw thread (EnterMenus; vf07 in state 0)
    s3re::game::framework::CGameThread* menu_net;       // +0x98 the menu net thread (EnterMenus, with a network session)
    net::NetSession* net_session;    // +0x9c "lpNetSession" (0x9ac bytes, vf04 0x405258 with +0xb2); passed to
                                  //       Net_sub_470170 by LeaveGame
    std::uint32_t net_a0;         // +0xa0 the network (or echo) thread (EnterGame)
    s3re::game::MenuSharedData* menu_shared;    // +0xa4 a CMenuSharedData (EnterMenus, LeaveMenus)
    s3re::game::lobby::LobbyClient* lobby;          // +0xa8 "lpLobby" (0xb4 bytes, vf04 0x405093); CMenuSharedData's constructor
                                  //       arguments (EnterMenus) with +0xac
    std::uint32_t lobby_manager;  // +0xac "lpLobbyManager" (0xf30 bytes, vf04 0x4050f8, made from +0xa8)
    std::uint8_t ready_b0;        // +0xb0 set when CountStartupStep reaches 4, cleared by LeaveGame
    std::uint8_t exiting_b1;      // +0xb1 set by OnExit; LeaveState then also destroys the objects vf04 made
    std::uint8_t network_b2;      // +0xb2 a network session (EnterMenus starts the menu net thread)
    std::uint8_t winsock_b3;      // +0xb3 WinSock works (EnterState: GameConfig::Byte39); the lobby objects need it
    std::uint32_t steps_b4;       // +0xb4 CountStartupStep's counter
    std::uint32_t step_key_b8;    // +0xb8 the value CountStartupStep counts
    std::uint32_t value_bc;       // +0xbc 14 or 15 (SetGameState from state 1)
    std::uint8_t mutex_c0[0x18];  // +0xc0 a Win32::CMutex; the virtual bases follow

    // <generated methods: python tools/class_methods.py gen>
    void CheckWinsock();
    std::uint32_t CountStartupStep(std::uint32_t value);
    void DeleteDonePatchKeys(s3re::game::framework::CRegistryKey* key);
    void DestroyMembers();
    void EnterGame();
    void EnterMenus(std::uint32_t flag);
    void EnterState();
    void ForwardUnhandledException(std::uint32_t a, std::uint32_t b);
    void InstallMissionCDGraphics();
    void LeaveGame();
    void LeaveMenus();
    void LeaveState();
    std::uint32_t Main();
    void OnExit();
    std::uint32_t OnThreadMessage(std::uint32_t message, std::uint32_t wParam, std::uint32_t lParam);
    void ParseCommandLine();
    void ReleaseDirectDraw();
    void RenameOldMultiplayerMaps();
    void RunPatches();
    s3re::game::ConsoleThreadFields* ScalarDeletingDestructor(std::uint32_t flags);
    std::uint32_t SetDisplayMode(std::uint32_t mode);
    std::uint32_t SetGameState(std::uint32_t state, std::uint32_t flag);
    std::uint32_t vf07() const;
    // </generated methods>
};
#pragma pack(pop)
static_assert(offsetof(ConsoleThreadFields, game_state) == 0x44);
static_assert(offsetof(ConsoleThreadFields, console_queue) == 0x48);
static_assert(offsetof(ConsoleThreadFields, object4c) == 0x4c);
static_assert(offsetof(ConsoleThreadFields, main_window) == 0x54);
static_assert(offsetof(ConsoleThreadFields, direct_draw) == 0x58);
static_assert(offsetof(ConsoleThreadFields, mouse) == 0x5c);
static_assert(offsetof(ConsoleThreadFields, object60) == 0x60);
static_assert(offsetof(ConsoleThreadFields, event64) == 0x64);
static_assert(offsetof(ConsoleThreadFields, event78) == 0x78);
static_assert(offsetof(ConsoleThreadFields, value8c) == 0x8c);
static_assert(offsetof(ConsoleThreadFields, logic_90) == 0x90);
static_assert(offsetof(ConsoleThreadFields, value94) == 0x94);
static_assert(offsetof(ConsoleThreadFields, menu_net) == 0x98);
static_assert(offsetof(ConsoleThreadFields, net_session) == 0x9c);
static_assert(offsetof(ConsoleThreadFields, net_a0) == 0xa0);
static_assert(offsetof(ConsoleThreadFields, menu_shared) == 0xa4);
static_assert(offsetof(ConsoleThreadFields, lobby_manager) == 0xac);
static_assert(offsetof(ConsoleThreadFields, ready_b0) == 0xb0);
static_assert(offsetof(ConsoleThreadFields, network_b2) == 0xb2);
static_assert(offsetof(ConsoleThreadFields, value_bc) == 0xbc);
static_assert(offsetof(ConsoleThreadFields, command_line) == 0x14);
static_assert(offsetof(ConsoleThreadFields, mutex_c0) == 0xc0);

}  // namespace s3re::game

#include "game/framework/console_thread_methods.h"
