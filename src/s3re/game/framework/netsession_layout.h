#pragma once

// DirectX::CGameNetSession (DirectX\netsession.cpp): the game's side of a network session
// (host/network_session.h), with the records of its players.

#include "containers/vector.h"
#include "game/framework/framework_layout.h"
#include "game/framework/running_session.h"
#include "host/network_session.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

namespace s3re::game::framework {

// DirectX::CGameNetSession::CPlayerIndex: an entry of the session's player
// index, sorted by id. (Lobby::priv::CPlayerIndex is another class.)
struct SessionPlayerIndex {
    std::uint32_t id = 0;       // the sort key
    CPlayer* player = nullptr;  // owned: deleted with its entry

    bool operator==(const SessionPlayerIndex& other) const { return id == other.id; }
    bool operator<(const SessionPlayerIndex& other) const { return id < other.id; }
};

struct CGameNetSession {
    explicit CGameNetSession(const Guid& application);  // 0x5bb410
    virtual ~CGameNetSession() noexcept(false);         // 0x5bb520
    CGameNetSession(const CGameNetSession&) = delete;
    CGameNetSession& operator=(const CGameNetSession&) = delete;

    // What the session tells its local player (OnSystemMessage).
    virtual CPlayer* CreateRemotePlayer(const host::Player& player);  // slot 2: 0x5bc8e0
    virtual void OnCreatePlayer(const host::Player& player);          // slot 3: 0x5bc950
    virtual void OnDestroyPlayer(std::uint32_t id);                   // slot 4: 0x5bcad0
    virtual void OnSessionLost();                                     // slot 7: 0x5bcd80
    virtual void OnSetPlayerData(std::uint32_t id);                   // slot 9: 0x582530 (empty)
    virtual void OnHost();                                            // slot 11: 0x5bcda0
    void OnSystemMessage(const host::Message& message);               // 0x5bcdc0

    void Startup();                                // 0x5bb630: ready for a new game
    void Connect(const std::string& search_host);  // 0x5bb810: see host::NetworkSession's constructor
    void Close();                                  // 0x5bb790
    void DPClose();                                // 0x5bb950
    void ReportError(NetworkError error);          // 0x5bd060
    void Host(const CRunningSession& session, const std::string& password);
    void Join(const Guid& instance, const std::string& password);

    // The sessions of this game that can be joined (0x5bbd60).
    containers::SortedVector<CRunningSession> FindSessions(const std::string& password);
    // Looks for one session for up to 20 seconds (0x5bbed0).
    std::optional<CRunningSession> FindSession(const Guid& instance, const std::string& password);
    CRunningSession GetSessionDesc();  // 0x5bbd10

    bool FindIndex(std::uint32_t id, std::int32_t* at);
    CPlayer* GetPlayer(std::uint32_t id);                // 0x5bd080
    containers::SortedPointerVector<CPlayer> Players();  // the open session's (0x5bbfe0)
    // Those of a session that was found; the caller owns the records (0x5bbfe0).
    containers::SortedPointerVector<CPlayer> PlayersOf(const CRunningSession& session);

    // The network; an exception before Connect.
    host::NetworkSession& Network();

    containers::SortedVector<SessionPlayerIndex> playerIndex;

private:
    void IndexPlayers();

    Guid application;
    bool open = false;
    std::string search_host;  // the last Connect's
    std::unique_ptr<host::NetworkSession> network;
};

}  // namespace s3re::game::framework
