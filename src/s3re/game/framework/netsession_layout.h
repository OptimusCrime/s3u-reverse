#pragma once

// Layouts of the classes of DirectX\netsession.cpp (session-r15): the
// DirectPlay connection records (DirectX::CConnectionShortcut and
// CTCPConnectionShortcut), the session record CRunningSession (the
// SessionDesc of framework_layout.h) and the game's DirectPlay session
// DirectX::CGameNetSession with its players (CGameLocalPlayer,
// CGameRemotePlayer). Names of fields are ours; evidence in the files that
// use them (directx_netsession*.cpp).

#include "game/framework/framework_layout.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

#pragma pack(push, 1)

// A GUID as DirectPlay passes it (16 bytes, copied as four dwords).
struct Guid {
    std::uint32_t words[4];
};
static_assert(sizeof(Guid) == 16);

// DirectX::CConnectionShortcut (0x40 bytes, vtable 0x65ccb0): one DirectPlay
// connection (service provider) as EnumConnections reports it, with a copy
// of its connection data (the DirectPlay address to InitializeConnection
// with).
struct CConnectionShortcut {
    std::uint32_t vtable;            // +0x00
    Guid serviceProvider;            // +0x04 the service provider's GUID
    void* connection;                // +0x14 lpConnection, operator new'd copy of the address (0: none)
    std::uint32_t connectionSize;    // +0x18
    msvc6::String shortName;         // +0x1c the DPNAME's short name
    msvc6::String longName;          // +0x2c the DPNAME's long name
    std::uint32_t flags;             // +0x3c EnumConnections' flags

    // <generated methods: python tools/class_methods.py gen>
    void* ConstructEmpty();
    std::uint32_t Destroy();
    s3re::msvc6::String* GetShortName();
    void* ScalarDeletingDestructor(std::uint32_t flags);
    // </generated methods>
};
static_assert(offsetof(CConnectionShortcut, connection) == 0x14);
static_assert(offsetof(CConnectionShortcut, shortName) == 0x1c);
static_assert(offsetof(CConnectionShortcut, longName) == 0x2c);
static_assert(sizeof(CConnectionShortcut) == 0x40);

// DirectX::CGameNetSession (a DirectX::CDirectPlay; vtable 0x65ccc0).
struct CGameNetSession {
    CDirectPlay play;                   // +0x00
    watcom::VectorBase playerIndex;     // +0x10 WCValSortedVector<CPlayerIndex> (8-byte elements)
    watcom::VectorBase shortcuts;       // +0x2c WCValOrderedVector<CConnectionShortcut>
    std::uint32_t unk48;                // +0x48 the constructor's argument
    std::uint8_t open;                  // +0x4c a session is open (DPOpen / connected), DPClose clears it
    std::uint8_t lobbyConnected;        // +0x4d set when the lobby's connection settings were taken
    std::uint8_t pad4e[2];              // +0x4e
    CConnectionShortcut shortcut;       // +0x50 the connection in use
    watcom::VectorBase* playerList;     // +0x90 the list GetPlayers fills (EnumPlayers callback 0x5bc770)
    // FindSession 0x5bbed0 and its EnumSessions callback 0x5bc580:
    Guid findInstance;                  // +0x94 the guidInstance looked for
    std::uint32_t foundDesc[20];        // +0xa4 the DPSESSIONDESC2 found (0x50 bytes)
    std::uint8_t found;                 // +0xf4 set by the callback when the session was seen

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t Close();
    void* Construct(std::uint32_t value);
    std::uint32_t CreateRemotePlayer(std::uint32_t id, std::uint32_t name);
    void DPClose();
    std::uint32_t Destroy();
    std::uint8_t FindSession(std::uint32_t* desc, std::uint32_t flags);
    s3re::watcom::VectorBase* GetConnections();
    std::uint32_t GetPlayer(std::uint32_t id);
    void* GetSessionDesc(void* out);
    std::uint8_t IsLobbyConnected();
    std::uint32_t OnCreatePlayer(std::uint32_t message);
    std::uint32_t OnDestroyPlayer(const std::uint32_t* message);
    void OnHost(std::uint32_t arg2);
    void OnSessionLost(std::uint32_t arg2);
    void OnSystemMessage(const std::uint32_t* message, std::uint32_t arg3);
    std::uint32_t Open(std::uint32_t desc, std::uint32_t flags);
    std::uint32_t OpenFromLobby(std::uint32_t value);
    std::uint32_t ReportError(std::uint32_t code);
    std::uint32_t ResizeIndex(std::uint32_t count);
    void* ScalarDeletingDestructor(std::uint32_t flags);
    bool Startup();
    // </generated methods>
};
static_assert(offsetof(CGameNetSession, playerIndex) == 0x10);
static_assert(offsetof(CGameNetSession, shortcuts) == 0x2c);
static_assert(offsetof(CGameNetSession, unk48) == 0x48);
static_assert(offsetof(CGameNetSession, open) == 0x4c);
static_assert(offsetof(CGameNetSession, shortcut) == 0x50);
static_assert(offsetof(CGameNetSession, playerList) == 0x90);
static_assert(offsetof(CGameNetSession, findInstance) == 0x94);
static_assert(offsetof(CGameNetSession, foundDesc) == 0xa4);
static_assert(offsetof(CGameNetSession, found) == 0xf4);

#pragma pack(pop)

}  // namespace s3re::game::framework
#include "game/framework/game_net_session_methods.h"
#include "game/framework/connection_shortcut_methods.h"
