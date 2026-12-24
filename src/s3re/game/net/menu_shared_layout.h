#pragma once

// CMenuSharedData (no RTTI; the name comes from the assert text
// "lpMenuSharedData"; Dirk\MenuShared.cpp): the state the menu dialogs share
// with the menu net thread (Menus::CNetThread keeps it at +0x44). 0x2dc
// bytes, made by CConsoleThread::EnterMenus 0x405450 into the thread's
// +0xa4. Every access holds the critical section at the start of
// g_gameSettings (0x7a7a18). Field notes: re/ui_classes.md "CMenuSharedData".

#include "game/class_types.h"
#include "game/framework/running_session.h"
#include "game/net/lobby_client_layout.h"
#include "msvc6/string.h"
#include "watcom/value_vector.h"
#include "watcom/value_vectors.h"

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
    msvc6::ObjectBytes<watcom::WCValOrderedVector<framework::CConnectionShortcut>> shortcuts;  // +0x018
    msvc6::ObjectBytes<watcom::WCValSortedVector<framework::CRunningSession>> sessions;        // +0x034
    msvc6::ObjectBytes<watcom::WCPtrSortedVector<framework::CPlayer>> players;                 // +0x050
    std::int32_t last_error;           // +0x06c
    std::uint8_t error_flag;           // +0x070
    std::uint8_t unk071[3];
    framework::CLocalPlayer* unk074;              // +0x074
    std::uint32_t status_text;         // +0x078 text id (0x90010: error)
    msvc6::ObjectBytes<framework::CConnectionShortcut> shortcut;  // +0x07c the connection in use
    msvc6::String text_bc;             // +0x0bc
    framework::CRunningSession session;  // +0x0cc the chosen session
    msvc6::String game_name;           // +0x12c
    msvc6::String player_name;         // +0x13c the player name (logon / session; OpenSession, CreateSession)
    msvc6::String password;            // +0x14c the session password (was player_name, renamed wip/b1-part3)
    std::uint8_t online;               // +0x15c logged in to the lobby
    std::uint8_t unlinked;             // +0x15d the lobby game already unlinked
    std::uint8_t unk15e[2];
    s3re::game::lobby::LobbyClient* lobby_client;        // +0x160 (constructor argument)
    s3re::game::CLobbyManager* lobby_manager;       // +0x164 (constructor argument)
    msvc6::ObjectBytes<lobby::Group> lobby_group;          // +0x168 LobbyClient::CGroup
    watcom::StringVector patch_servers;     // +0x284 WCValOrderedVector<String> the FTP servers of the patch
    watcom::StringVector patch_files;     // +0x2a0 WCValOrderedVector<String>
    watcom::IntVector patch_versions;       // +0x2bc WCValOrderedVector<unsigned int> one per file
    std::uint32_t patch_offered;              // +0x2d8 CLobbyClient::GetPatchInfos' last result

    // <generated methods: python tools/class_methods.py gen>
    void BeginNetOperation(std::uint32_t keep);
    void ConnectToLobby();
    s3re::game::MenuSharedData* Construct(s3re::game::lobby::LobbyClient* lobbyClient, s3re::game::CLobbyManager* lobbyManager);
    void Destroy();
    void DisconnectFromLobby();
    void EndNetOperation(std::uint32_t keep);
    s3re::game::framework::CCriticalSection* GetLock();
    std::uint32_t IsRequestSuperseded() const;
    std::uint32_t Lock();
    void RequestCreateSession(const s3re::msvc6::String* gameName, const s3re::msvc6::String* password);
    std::uint32_t RequestCreateSessionTCP(const s3re::msvc6::String* gameName, const s3re::msvc6::String* playerName);
    void RequestJoinLobbyGame(s3re::game::lobby::Group* game, const s3re::msvc6::String* password);
    void RequestLeaveSession();
    std::uint32_t RequestOpenConnection(std::uint32_t providerIndex, const s3re::msvc6::String* address);
    void SetNetError(std::int32_t code);
    void UnlinkFromLobbyGame();
    std::uint32_t Unlock();
    // </generated methods>
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(MenuSharedData, shortcuts) == 0x18);
static_assert(sizeof(void*) != 4 || offsetof(MenuSharedData, sessions) == 0x34);
static_assert(sizeof(void*) != 4 || offsetof(MenuSharedData, players) == 0x50);
static_assert(sizeof(void*) != 4 || offsetof(MenuSharedData, last_error) == 0x6c);
static_assert(sizeof(void*) != 4 || offsetof(MenuSharedData, status_text) == 0x78);
static_assert(sizeof(void*) != 4 || offsetof(MenuSharedData, shortcut) == 0x7c);
static_assert(sizeof(void*) != 4 || offsetof(MenuSharedData, text_bc) == 0xbc);
static_assert(sizeof(void*) != 4 || offsetof(MenuSharedData, session) == 0xcc);
static_assert(sizeof(void*) != 4 || offsetof(MenuSharedData, game_name) == 0x12c);
static_assert(sizeof(void*) != 4 || offsetof(MenuSharedData, online) == 0x15c);
static_assert(sizeof(void*) != 4 || offsetof(MenuSharedData, lobby_group) == 0x168);
static_assert(sizeof(void*) != 4 || offsetof(MenuSharedData, patch_servers) == 0x284);
static_assert(sizeof(void*) != 4 || offsetof(MenuSharedData, patch_versions) == 0x2bc);
static_assert(sizeof(void*) != 4 || sizeof(MenuSharedData) == 0x2dc, "operator new(0x2dc) in CConsoleThread::EnterMenus");

}  // namespace s3re::game

#include "game/net/menu_shared_methods.h"
