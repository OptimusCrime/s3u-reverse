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
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {
// The by-value DPSESSIONDESC2 of DirectX::CDirectPlay::EnumSessions.
struct SessionDescValue {
    std::uint32_t words[20];
};
static_assert(sizeof(SessionDescValue) == 0x50);
}  // namespace s3re::game

namespace s3re::game::framework {

#pragma pack(push, 1)

// DirectX::CGameNetSession::CPlayerIndex: an entry of the session's player
// index, sorted by id. (Lobby::priv::CPlayerIndex is another class.)
struct SessionPlayerIndex {
    std::uint32_t id;  // +0x00 the DirectPlay id (the sort key)
    CPlayer* player;   // +0x04 owned: deleted by DeletePlayer

    // <generated methods: python tools/class_methods.py gen>
    void* Construct(s3re::game::framework::CPlayer* player);
    void DeletePlayer();
    std::uint32_t Less(const s3re::game::framework::SessionPlayerIndex* other);
    // </generated methods>
};
static_assert(sizeof(SessionPlayerIndex) == 8);

// DirectX::CGameNetSession (a DirectX::CDirectPlay; vtable 0x65ccc0).
struct CGameNetSession : CDirectPlay {
    watcom::ValueVector<SessionPlayerIndex> playerIndex;     // +0x10 WCValSortedVector<CPlayerIndex> (8-byte elements)
    watcom::ValueVector<CConnectionShortcut> shortcuts;       // +0x2c WCValOrderedVector<CConnectionShortcut>
    const Guid* application;            // +0x48 the constructor's argument: whose connections GetConnections asks for
    std::uint8_t open;                  // +0x4c a session is open (DPOpen / connected), DPClose clears it
    std::uint8_t lobbyConnected;        // +0x4d set when the lobby's connection settings were taken
    std::uint8_t pad4e[2];              // +0x4e
    CConnectionShortcut shortcut;       // +0x50 the connection in use
    watcom::VectorBase* playerList;     // +0x90 the list GetPlayers fills (EnumPlayers callback 0x5bc770)
    // FindSession 0x5bbed0 and its EnumSessions callback 0x5bc580:
    Guid findInstance;                  // +0x94 the guidInstance looked for
    SessionDescription foundDesc;       // +0xa4 the session found
    std::uint8_t found;                 // +0xf4 set by the callback when the session was seen

    NetSessionVirtuals& Virtual() { return *reinterpret_cast<NetSessionVirtuals*>(this); }

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Close();
    s3re::game::framework::CConnectionShortcut* Connect(const s3re::game::framework::CConnectionShortcut* shortcut);
    s3re::game::framework::CGameNetSession* Construct(const s3re::game::framework::Guid* application);
    s3re::game::framework::CPlayer* CreateRemotePlayer(std::uint32_t id, const s3re::game::framework::DirectPlayName* name);
    void DPClose();
    void Destroy();
    std::uint8_t FindSession(s3re::game::framework::SessionDescription* desc, std::uint32_t flags);
    s3re::watcom::VectorBase* GetConnections();
    s3re::game::framework::CPlayer* GetPlayer(std::uint32_t id);
    s3re::game::framework::CRunningSession* GetSessionDesc(s3re::game::framework::CRunningSession* out);
    std::uint8_t IsLobbyConnected();
    std::uint32_t OnCreatePlayer(const s3re::game::framework::CreatePlayerMessage* message);
    void OnDestroyPlayer(const std::uint32_t* message);
    void OnHost(std::uint32_t arg2);
    void OnSessionLost(std::uint32_t arg2);
    void OnSystemMessage(const std::uint32_t* message, std::uint32_t arg3);
    std::uint32_t Open(s3re::game::framework::SessionDescription* desc, std::uint32_t flags);
    std::uint32_t OpenFromLobby(std::uint32_t value);
    std::uint32_t ReportError(std::uint32_t code);
    s3re::game::framework::CGameNetSession* ScalarDeletingDestructor(std::uint32_t flags);
    bool Startup();
    // </generated methods>
};
static_assert(offsetof(CGameNetSession, playerIndex) == 0x10);
static_assert(offsetof(CGameNetSession, shortcuts) == 0x2c);
static_assert(offsetof(CGameNetSession, application) == 0x48);
static_assert(offsetof(CGameNetSession, open) == 0x4c);
static_assert(offsetof(CGameNetSession, shortcut) == 0x50);
static_assert(offsetof(CGameNetSession, playerList) == 0x90);
static_assert(offsetof(CGameNetSession, findInstance) == 0x94);
static_assert(offsetof(CGameNetSession, foundDesc) == 0xa4);
static_assert(offsetof(CGameNetSession, found) == 0xf4);

#pragma pack(pop)

}  // namespace s3re::game::framework
#include "game/framework/game_net_session_methods.h"
#include "game/framework/session_player_index_methods.h"
