// CMenuSharedData's constructor and destructor (Dirk\MenuShared.cpp).

#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

S3RE_METHOD(0x00466dd0, MenuSharedData::MenuSharedData);
S3RE_METHOD(0x00467070, MenuSharedData::~MenuSharedData);

// Purpose: builds the state the menu dialogs share with the menus' network
// thread; when the player is logged in to the lobby already (after a lobby
// game), the lobby is shown again.
MenuSharedData::MenuSharedData(lobby::LobbyClient* lobbyClient, CLobbyManager* lobbyManager)
    : lobby_client(lobbyClient), lobby_manager(lobbyManager) {
    net_to_event = new framework::CEvent();
    net_to_event->Create(nullptr, 0, 0, nullptr);
    net_from_event = new framework::CEvent();
    net_from_event->Create(nullptr, 0, 0, nullptr);
    if (lobby_client != nullptr && (lobby_client->IsLoggedIn() & 0xff) != 0) {
        lobby_manager->Start(&player_name, g_config->Dword28(), false);
        online = 1;
        lobby_group.Clear();
    }
}

// Purpose: logs off from the lobby (unless the game was left another way)
// and frees the shared state when the menus are left.
MenuSharedData::~MenuSharedData() noexcept(false) {
    const GameLock locked(GetLock());
    if (online != 0 && unlinked == 0) {
        DisconnectFromLobby();
    }
    delete net_to_event;
    delete net_from_event;
}

void MenuSharedData::ForgetPlayers() {
    for (const framework::CPlayer* const player : players) {
        delete player;
    }
    players.Clear();
}

void MenuSharedData::ForgetSessions() {
    sessions.Clear();
    ForgetPlayers();
}

}  // namespace s3re::game
