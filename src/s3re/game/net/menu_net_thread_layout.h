#pragma once

// The menus' network thread. It carries out what the menus ask for in MenuSharedData (open a connection, search,
// create, join and leave sessions).

#include "game/framework/thread_layout.h"
#include "game/net/menu_shared_layout.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace s3re::game {
struct MenuSharedData;
}
namespace s3re::game::framework {
struct CLocalPlayer;
struct CPlayer;
struct CTimer;
}  // namespace s3re::game::framework
namespace s3re::game::net {
struct NetSession;
}

namespace s3re::game::framework {
struct CPlayer;
struct CTimer;
}  // namespace s3re::game::framework
namespace s3re::game::net {
struct NetSession;
}

namespace s3re::game::menus {

struct CNetThread : framework::CGameThread {
    CNetThread(net::NetSession* session, MenuSharedData* shared);  // 0x45eee0
    ~CNetThread() noexcept(false) override;                        // 0x45f170
    void OnStart() override;                                       // 0x45f380
    void OnExit() override;                                        // 0x45f4a0
    void Step() override;                                          // 0x45f4c0

    s3re::game::MenuSharedData* shared;                 // MenuSharedData*
    s3re::game::net::NetSession* session;               // net::NetSession*
    s3re::game::framework::CLocalPlayer* local_player;  // (null: none)
    framework::CWaitableBag waits;                      // what Step waits for
    std::unique_ptr<framework::CTimer> timer;           // every 500 ms
    framework::CRunningSession chosen;                  // the chosen session
    std::string game_name;
    std::string password;
    std::int32_t poll_countdown;  // PollSession: polls left without waiting
    std::uint32_t poll_time;      // PollSession: the last poll

    void CreateSession(const std::string* playerName, const std::string* sessionName, const std::string* password);
    void LeaveSession(std::uint32_t state, std::uint32_t setRequest);
    void PollSession();
    void RefreshConnections();
    void RefreshSessionLists();
    void ResetSessions(std::uint32_t state);
    void SendTypedKeys();
    void OpenSession(framework::CRunningSession& session, const std::string* playerName, const std::string* password,
                     std::uint32_t lobby);
    void OpenConnection(const std::optional<std::string>& address);
    void SelectSession(const framework::CRunningSession& session);
    void LeaveSessionState();
};

}  // namespace s3re::game::menus
