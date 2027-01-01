#pragma once

// CConsoleThread: the application and its main (UI) thread (the original's Dirk\Console.cpp; its members' code is in
// the files console_*.cpp). The names in quotes are the original's variable names, from its error messages.

#include "game/class_types.h"
#include "game/framework/thread_layout.h"
#include "game/framework/directx_game_app_layout.h"
#include "game/graphics/draw_data_slot.h"

#include <cstddef>
#include <memory>
#include <cstdint>

namespace s3re::game {
struct CSiedlerMainWindow;
}

namespace s3re::game {
struct CLogicThread;
struct MenuSharedData;
}  // namespace s3re::game
namespace s3re::game::framework {
struct CGameThread;
}
namespace s3re::game::lobby {
struct LobbyClient;
}

namespace s3re::game {

struct CConsoleThread : framework::CGameAppDraw {
    CConsoleThread(void* instance, const char* programCommandLine, std::uint32_t show);  // 0x4043d0
    ~CConsoleThread() noexcept(false) override;                                          // 0x40a860
    std::uint32_t Initialize() override;                                                 // EnterState
    void Shutdown() override;                                                            // LeaveState
    framework::CWindow* CreateMainWindow() override;                                     // 0x405b00
    framework::CGameDrawThread* GetDrawThread() override;                                // 0x405b10
    void OnStart() override;                                                             // 0x40b3f0
    std::uint32_t Main() override;                                                       // 0x404860
    void OnExit() override;                                                              // 0x404b10
    std::uint32_t OnThreadMessage(std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam) override;

    std::uint32_t game_state;                             // 0: the menus, 1: a game (-demo starts with 1)
    std::unique_ptr<MessageQueue> console_queue;          // "lpConsoleQueue": events of window and mouse,
                                                          // passed to the menu draw thread and the logic thread
    std::unique_ptr<MessageQueue> to_net_queue;           // the queue to the network thread, during a game
    std::unique_ptr<MessageQueue> from_net_queue;         // the queue from the network thread, during a game
    std::unique_ptr<CSiedlerMainWindow> main_window;      // "lpMainWindow"
    std::unique_ptr<framework::CDirectDraw> direct_draw;  // "lpDirectDraw"
    std::unique_ptr<framework::CDIMouse> mouse;           // "lpMouse"
    DrawDataSlot draw_slot;             // where the logic and the draw thread swap the draw data; emptied by LeaveGame
    framework::CEvent draw_data_event;  // there is a new picture to draw
    framework::CEvent draw_request_event;    // the draw thread asks for the next one
    gfx::CDrawThread* draw_thread;           // the draw thread of a game
    s3re::game::CLogicThread* logic_thread;  // the logic thread of a game
    menus::CDrawThread* menu_draw_thread;    // the draw thread of the menus
    // the network thread of the menus
    s3re::game::framework::CGameThread* menu_net_thread;
    std::unique_ptr<net::NetSession> net_session;  // "lpNetSession"
    // the network's thread, or the echo of a game without one
    framework::CGameThread* net_thread;
    std::unique_ptr<MenuSharedData> menu_shared;  // a CMenuSharedData (EnterMenus, LeaveMenus)
    // what the menus' threads share
    std::unique_ptr<lobby::LobbyClient> lobby;
    std::unique_ptr<CLobbyManager> lobby_manager;  // "lpLobbyManager"
    std::uint8_t game_running;                     // set when CountStartupStep reaches 4, cleared by LeaveGame
    std::uint8_t exiting;                          // set by OnExit; LeaveState then also destroys what EnterState made
    std::uint8_t network_works;                    // WinSock works; the lobby needs it
    std::uint32_t startup_steps;                   // CountStartupStep's counter
    std::uint32_t game_number;       // the number of the game; CountStartupStep counts only the steps of this one
    std::uint32_t menu_start_state;  // what the menus begin with: 13 at the start, 14 or 15 after a game
    framework::CMutex running_mutex;

    std::uint32_t CountStartupStep(std::uint32_t value);
    void EnterGame();
    void EnterMenus();
    void EnterState();
    void LeaveGame();
    void LeaveMenus();
    void LeaveState();
    void ParseCommandLine();
    void ReleaseDirectDraw();
    void RunPatches();
    bool SetDisplayMode(std::uint32_t mode);
    std::uint32_t SetGameState(std::uint32_t state, std::uint32_t flag);
    framework::CGameDrawThread* CurrentDrawThread() const;

    void DeleteDonePatchKeys(framework::CRegistryKey* key);
    void InstallMissionCDGraphics();
    void RenameOldMultiplayerMaps();
};

}  // namespace s3re::game
