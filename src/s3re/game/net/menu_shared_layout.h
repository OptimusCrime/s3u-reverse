#pragma once

// CMenuSharedData (no RTTI; the name comes from the assert text
// "lpMenuSharedData"; Dirk\MenuShared.cpp): the state the menu dialogs share
// with the menu net thread (Menus::CNetThread keeps it at +0x44). 0x2dc
// bytes, made by CConsoleThread::EnterMenus 0x405450 into the thread's
// +0xa4. Every access holds the critical section at the start of
// g_gameSettings (0x7a7a18). Field notes: re/ui_classes.md "CMenuSharedData".

#include "game/class_types.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>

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

// The requested / current net states (+0x0c / +0x08; Menus::CNetThread::Step
// 0x45f4c0 steps toward the request one level at a time).
enum class MenuNetState : std::int32_t {
    kNone = 0,             // offline (leave the lobby game)
    kIdle = 1,             // idle or error
    kConnectionOpen = 2,   // a service provider opened, sessions enumerated
    kSessionSelected = 3,  // a session chosen in the list
    kJoin = 4,             // join the chosen / lobby session
    kCreate = 5,           // host a new session
    kConnected = 6,
};

#pragma pack(push, 1)
struct MenuSharedData {
    s3re::game::framework::CEvent* net_to_event;        // +0x000 CEvent* lpNetToEvent
    s3re::game::framework::CEvent* net_from_event;      // +0x004 CEvent* lpNetFromEvent
    std::int32_t net_state;            // +0x008 written by the net thread (MenuNetState)
    std::int32_t requested_state;      // +0x00c the dialogs' request (MenuNetState)
    std::int32_t processing_request;   // +0x010 the request the net thread works on (-1: none)
    std::uint8_t busy;                 // +0x014 inside a blocking DirectPlay call
    std::uint8_t unk015[3];
    watcom::VectorBase shortcuts;      // +0x018 WCValOrderedVector<CConnectionShortcut> (0x40 each)
    watcom::VectorBase sessions;       // +0x034 WCValSortedVector<CRunningSession>
    watcom::VectorBase players;       // +0x050 WCPtrSortedVector<DirectX::CPlayer> (vtable 0x6573bc; was vector50)
    std::int32_t last_error;           // +0x06c
    std::uint8_t error_flag;           // +0x070
    std::uint8_t unk071[3];
    std::uint32_t unk074;              // +0x074
    std::uint32_t status_text;         // +0x078 text id (0x90010: error)
    std::uint8_t shortcut[0x40];       // +0x07c the current CConnectionShortcut
    msvc6::String text_bc;             // +0x0bc
    std::uint8_t session[0x50];        // +0x0cc session description (GUID at +0 of its +8 part)
    msvc6::String session_name;        // +0x11c the session description's string
    msvc6::String game_name;           // +0x12c
    msvc6::String player_name;         // +0x13c the player name (logon / session; OpenSession, CreateSession)
    msvc6::String password;            // +0x14c the session password (was player_name, renamed wip/b1-part3)
    std::uint8_t online;               // +0x15c logged in to the lobby
    std::uint8_t unlinked;             // +0x15d the lobby game already unlinked
    std::uint8_t unk15e[2];
    s3re::game::lobby::LobbyClient* lobby_client;        // +0x160 (constructor argument)
    s3re::game::CLobbyManager* lobby_manager;       // +0x164 (constructor argument)
    std::uint8_t lobby_group[0x11c];   // +0x168 LobbyClient::CGroup
    watcom::VectorBase patch_servers;     // +0x284 WCValOrderedVector<String> the FTP servers of the patch
    watcom::VectorBase patch_files;     // +0x2a0 WCValOrderedVector<String>
    watcom::VectorBase patch_versions;       // +0x2bc WCValOrderedVector<unsigned int> one per file
    std::uint32_t patch_offered;              // +0x2d8 CLobbyClient::GetPatchInfos' last result

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t BeginNetOperation(std::uint32_t keep);
    std::uint32_t ConnectToLobby();
    std::uint32_t Destroy();
    void DisconnectFromLobby();
    std::uint32_t EndNetOperation(std::uint32_t keep);
    s3re::game::framework::CCriticalSection* GetLock();
    std::uint32_t IsRequestSuperseded() const;
    std::uint32_t Lock();
    std::uint32_t RequestCreateSession(const s3re::msvc6::String* gameName, const s3re::msvc6::String* password);
    std::uint32_t RequestCreateSessionTCP(std::uint32_t gameName, std::uint32_t playerName);
    std::uint32_t RequestJoinLobbyGame(std::uintptr_t game, const s3re::msvc6::String* password);
    void RequestLeaveSession();
    std::uint32_t RequestOpenConnection(std::uint32_t providerIndex, const s3re::msvc6::String* address);
    std::uint32_t SetNetError(std::int32_t code);
    std::uint32_t UnlinkFromLobbyGame();
    std::uint32_t Unlock();
    // </generated methods>
};
#pragma pack(pop)
static_assert(offsetof(MenuSharedData, shortcuts) == 0x18);
static_assert(offsetof(MenuSharedData, last_error) == 0x6c);
static_assert(offsetof(MenuSharedData, status_text) == 0x78);
static_assert(offsetof(MenuSharedData, shortcut) == 0x7c);
static_assert(offsetof(MenuSharedData, text_bc) == 0xbc);
static_assert(offsetof(MenuSharedData, session) == 0xcc);
static_assert(offsetof(MenuSharedData, game_name) == 0x12c);
static_assert(offsetof(MenuSharedData, online) == 0x15c);
static_assert(offsetof(MenuSharedData, lobby_group) == 0x168);
static_assert(offsetof(MenuSharedData, patch_servers) == 0x284);
static_assert(offsetof(MenuSharedData, patch_versions) == 0x2bc);
static_assert(sizeof(MenuSharedData) == 0x2dc, "operator new(0x2dc) in CConsoleThread::EnterMenus");

// DirectX::CConnectionShortcut and DirectX::CRunningSession (a
// DPSESSIONDESC2 and its name) as Menus::CNetThread's OpenConnection,
// SelectSession and OpenSession take them, by value (no member points into
// the object, so a bitwise move is a move). Here so that their callers
// (menu_net_thread_step.cpp) can declare them.
struct ConnectionShortcutArg {
    std::uint32_t words[0x40 / 4];
};
static_assert(sizeof(ConnectionShortcutArg) == 0x40);
struct RunningSessionArg {
    std::uint8_t desc[0x50];
    msvc6::String name;  // +0x50
};
static_assert(sizeof(RunningSessionArg) == 0x60);

}  // namespace s3re::game

#include "game/net/menu_shared_methods.h"
