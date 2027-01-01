// CMenuSharedData's constructor and destructor (Dirk\MenuShared.cpp).

#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "registration.h"

#include <cstdint>
#include <memory>

namespace s3re::game {

S3RE_METHOD(0x00466dd0, MenuSharedData::MenuSharedData);
S3RE_METHOD(0x00467070, MenuSharedData::~MenuSharedData);

// Builds the state the menu dialogs share with the menus' network thread; when the player is logged in to the lobby
// already (after a lobby game), the lobby is shown again.
MenuSharedData::MenuSharedData(lobby::LobbyClient* lobbyClient, CLobbyManager* lobbyManager)
    : lobby_client(lobbyClient), lobby_manager(lobbyManager) {
    net_to_event = std::make_unique<framework::CEvent>();
    net_to_event->Create(nullptr, 0, 0, nullptr);
    net_from_event = std::make_unique<framework::CEvent>();
    net_from_event->Create(nullptr, 0, 0, nullptr);
    if (lobby_client != nullptr && lobby_client->IsLoggedIn()) {
        lobby_manager->Start(&player_name, g_config->Language(), false);
        online = 1;
        lobby_group.Clear();
    }
}

// Logs off from the lobby (unless the game was left another way) and frees the shared state when the menus are left.
MenuSharedData::~MenuSharedData() noexcept(false) {
    const GameLock locked(GetLock());
    if (online != 0 && unlinked == 0) {
        DisconnectFromLobby();
    }
    net_to_event.reset();
    net_from_event.reset();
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
