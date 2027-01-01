#pragma once

// The state the menu dialogs share with the menus' network thread (Dirk\MenuShared.cpp; the name comes from the assert
// text "lpMenuSharedData"). Every access holds the game settings' lock. Field notes: re/ui_classes.md
// "CMenuSharedData".

#include "containers/vector.h"
#include "game/class_types.h"
#include "game/framework/network_error.h"
#include "game/framework/running_session.h"
#include "game/net/lobby_client_layout.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace s3re::game {
struct CLobbyManager;
}
namespace s3re::game::framework {
struct CEvent;
}
namespace s3re::game::lobby {
struct LobbyClient;
}

namespace s3re::game {

// The requested and the current net state (the thread steps toward the request one level at a time).
enum class MenuNetState : std::int32_t {
    kNone = 0,             // offline (leave the lobby game)
    kIdle = 1,             // idle or error
    kConnectionOpen = 2,   // a connection opened, sessions looked for
    kSessionSelected = 3,  // a session chosen in the list
    kJoin = 4,             // join the chosen / lobby session
    kCreate = 5,           // host a new session
    kConnected = 6,
};

struct MenuSharedData {
    MenuSharedData(lobby::LobbyClient* lobbyClient, CLobbyManager* lobbyManager);  // 0x466dd0
    ~MenuSharedData() noexcept(false);                                             // 0x467070
    MenuSharedData(const MenuSharedData&) = delete;
    MenuSharedData& operator=(const MenuSharedData&) = delete;

    // The listed sessions and players forgotten (the player records are the
    // list's own).
    void ForgetPlayers();
    void ForgetSessions();

    s3re::game::framework::CEvent* net_to_event = nullptr;    // CEvent* lpNetToEvent
    s3re::game::framework::CEvent* net_from_event = nullptr;  // CEvent* lpNetFromEvent
    std::int32_t net_state = 0;                               // written by the net thread (MenuNetState)
    std::int32_t requested_state = 0;                         // the dialogs' request (MenuNetState)
    std::int32_t processing_request = -1;                     // the request the net thread works on (-1: none)
    std::uint8_t busy = 0;                                    // inside a blocking network call
    containers::Vector<std::string> connections;              // the names of the connections there are
    containers::SortedVector<framework::CRunningSession> sessions;
    containers::SortedPointerVector<framework::CPlayer> players;
    framework::NetworkError last_error = framework::NetworkError::kNone;
    std::uint8_t error_flag = 0;
    framework::CLocalPlayer* unk074 = nullptr;
    std::uint32_t status_text = 0x90010;  // text id (0x90010: error)  raw-ok: a text id
    // the connection in use: the computer whose sessions are looked for (empty: the local network); nullopt: none
    std::optional<std::string> address;
    std::string text_bc;                 // the address as last typed
    framework::CRunningSession session;  // the chosen session
    std::string game_name;
    std::string player_name;                       // the player name (logon / session; OpenSession, CreateSession)
    std::string password;                          // the session password
    std::uint8_t online = 0;                       // logged in to the lobby
    std::uint8_t unlinked = 0;                     // the lobby game already unlinked
    s3re::game::lobby::LobbyClient* lobby_client;  // (constructor argument)
    s3re::game::CLobbyManager* lobby_manager;      // (constructor argument)
    lobby::Group lobby_group;                      // LobbyClient::CGroup
    lobby::TextVector patch_servers;               // the FTP servers of the patch
    lobby::TextVector patch_files;
    containers::Vector<std::uint32_t> patch_versions;  // one per file
    std::uint32_t patch_offered = 0;                   // CLobbyClient::GetPatchInfos' last result

    void BeginNetOperation(std::uint32_t keep);
    void ConnectToLobby();
    void DisconnectFromLobby();
    void EndNetOperation(std::uint32_t keep);
    framework::CCriticalSection* GetLock();
    std::uint32_t IsRequestSuperseded() const;
    void RequestCreateSession(const std::string* gameName, const std::string* password);
    std::uint32_t RequestCreateSessionTCP(const std::string* gameName, const std::string* playerName);
    void RequestJoinLobbyGame(lobby::Group* game, const std::string* password);
    void RequestLeaveSession();
    std::uint32_t RequestOpenConnection(const std::string* typed);
    void SetNetError(framework::NetworkError error);
    void UnlinkFromLobbyGame();
    std::uint32_t Unlock();

    std::uint32_t Lock();
};

}  // namespace s3re::game
