#pragma once

// Layouts of the classes of DirectX\netsession.cpp (session-r15): the
// DirectPlay connection records (DirectX::CConnectionShortcut and
// CTCPConnectionShortcut), the session record CRunningSession (the
// SessionDesc of framework_layout.h) and the game's DirectPlay session
// DirectX::CGameNetSession with its players (CGameLocalPlayer,
// CGameRemotePlayer). Names of fields are ours; evidence in the files that
// use them (directx_netsession*.cpp).

#include "game/framework/framework_layout.h"
#include "game/framework/running_session.h"
#include "game/framework/virtuals.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "watcom/value_vector.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

// DirectX::CGameNetSession::CPlayerIndex: an entry of the session's player
// index, sorted by id. (Lobby::priv::CPlayerIndex is another class.)
struct SessionPlayerIndex {
    std::uint32_t id = 0;       // +0x00 the DirectPlay id (the sort key)
    CPlayer* player = nullptr;  // +0x04 owned: deleted with its entry

    bool operator==(const SessionPlayerIndex& other) const { return id == other.id; }
    bool operator<(const SessionPlayerIndex& other) const { return id < other.id; }
};

// DirectX::CGameNetSession (a DirectX::CDirectPlay; vtable 0x65ccc0). The
// handlers (slots 3 to 11) get the DirectPlay system message (DPMSG_*).
struct CGameNetSession : CDirectPlay {
    explicit CGameNetSession(const Guid* applicationGuid);                              // 0x5bb410
    ~CGameNetSession() noexcept(false) override;                                        // slot 0: 0x5bb500; 0x5bb520
    virtual std::uint32_t ReportError(std::uint32_t code);                              // slot 1: 0x5bd060
    virtual CPlayer* CreateRemotePlayer(std::uint32_t id, const DirectPlayName* name);  // slot 2: 0x5bc8e0
    virtual std::uint32_t OnCreatePlayer(const CreatePlayerMessage* message);           // slot 3: 0x5bc950
    virtual void OnDestroyPlayer(const std::uint32_t* message);                         // slot 4: 0x5bcad0
    virtual void OnCreateGroup(const std::uint32_t* message);                           // slot 5: 0x582530 (empty)
    virtual void OnDestroyGroup(const std::uint32_t* message);                          // slot 6: 0x582530
    virtual void OnSessionLost(const std::uint32_t* message);                           // slot 7: 0x5bcd80
    virtual void OnSetSessionDesc(const std::uint32_t* message);                        // slot 8: 0x582530
    virtual void OnSetPlayerData(const std::uint32_t* message);                         // slot 9: 0x582530
    virtual void OnSetGroupData(const std::uint32_t* message);                          // slot 10: 0x582530
    virtual void OnHost(const std::uint32_t* message);                                  // slot 11: 0x5bcda0

    watcom::WCValSortedVector<SessionPlayerIndex> playerIndex;  // +0x10 (8-byte elements)
    watcom::WCValOrderedVector<CConnectionShortcut> shortcuts;  // +0x2c
    const Guid* application;       // +0x48 the constructor's argument: whose connections GetConnections asks for
    std::uint8_t open;             // +0x4c a session is open (DPOpen / connected), DPClose clears it
    std::uint8_t lobbyConnected;   // +0x4d set when the lobby's connection settings were taken
    CConnectionShortcut shortcut;  // +0x50 the connection in use
    // +0x90 the list GetPlayers fills (EnumPlayers callback 0x5bc770)
    watcom::WCPtrSortedVector<CPlayer>* playerList;
    // FindSession 0x5bbed0 and its EnumSessions callback 0x5bc580:
    Guid findInstance;             // +0x94 the guidInstance looked for
    SessionDescription foundDesc;  // +0xa4 the session found
    std::uint8_t found;            // +0xf4 set by the callback when the session was seen

    void Close();
    void Connect(const CConnectionShortcut& chosen);
    watcom::WCValSortedVector<CRunningSession> EnumSessions(const SessionDescription& wanted, std::uint32_t enumFlags);
    bool FindIndex(std::uint32_t id, std::int32_t* at);
    std::uint8_t FindSession(SessionDescription* desc, std::uint32_t flags);
    watcom::WCValOrderedVector<CConnectionShortcut>& GetConnections();
    CPlayer* GetPlayer(std::uint32_t id);
    watcom::WCPtrSortedVector<CPlayer> GetPlayers(CRunningSession* runningSession);
    CRunningSession GetSessionDesc();
    std::uint8_t IsLobbyConnected();
    void OnSystemMessage(const std::uint32_t* message, std::uint32_t arg2);
    std::uint32_t Open(SessionDescription* desc, std::uint32_t flags);
    std::uint32_t OpenFromLobby(std::uint32_t value);
    bool Startup();

    void DPClose();

    // <generated methods: python tools/class_methods.py gen>
    // </generated methods>
};

}  // namespace s3re::game::framework
#include "game/framework/game_net_session_methods.h"
