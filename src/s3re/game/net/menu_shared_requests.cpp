// The requests the menu dialogs leave for the menus' network thread
// (CMenuSharedData, Dirk\MenuShared.cpp): open a connection, create a
// session, join a game found in the lobby. Each fills in the shared data
// under its lock and wakes the thread.

#include "game/framework/running_session.h"
#include "game/framework/netsession_layout.h"
#include "game/framework/thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/program.h"
#include "system/threads.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

S3RE_METHOD(0x00467390, MenuSharedData::RequestOpenConnection);
S3RE_METHOD(0x00467900, MenuSharedData::RequestCreateSession);
S3RE_METHOD(0x00467e00, MenuSharedData::RequestJoinLobbyGame);

// Purpose: Asks the menu net thread to open the connection the player
// picked in the connection dialog, with the typed address,
// forgetting any chosen session.
std::uint32_t MenuSharedData::RequestOpenConnection(const std::string* typed) {
    Lock();
    if (!connections.empty()) {
        address = *typed;
        text_bc = *typed;
    } else {
        address.reset();
    }
    requested_state = static_cast<std::int32_t>(MenuNetState::kConnectionOpen);
    session = framework::CRunningSession();
    net_to_event->Pulse();
    return Unlock();
}

// Purpose: Asks the menu net thread to host a new multiplayer game with
// the given game name and password, on this machine.
void MenuSharedData::RequestCreateSession(const std::string* gameName, const std::string* newPassword) {
    Lock();
    requested_state = static_cast<std::int32_t>(MenuNetState::kCreate);
    if (address) {
        address = std::string();
    }
    game_name = *gameName;
    password = *newPassword;
    lobby_group.Clear();
    net_to_event->Pulse();
    Unlock();
}

// Purpose: Asks the menu net thread to join a game found in the online
// lobby: its host's address and session become the connection to open.
void MenuSharedData::RequestJoinLobbyGame(lobby::Group* game, const std::string* gamePassword) {
    Lock();
    if (net_state == static_cast<std::int32_t>(MenuNetState::kNone) ||
        net_state == static_cast<std::int32_t>(MenuNetState::kIdle)) {
        requested_state = static_cast<std::int32_t>(MenuNetState::kJoin);
        address = game->GetAddressText();
        session = framework::CRunningSession();
        game->GetGuid(&session.instance);
        game_name = texts::kEmpty.c_str();
        password = *gamePassword;
        lobby_group.Assign(game);
        net_to_event->Pulse();
    }
    Unlock();
}

}  // namespace s3re::game
