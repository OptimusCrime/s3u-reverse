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
#include "msvc6/string.h"
#include "msvc6/try_finally.h"
#include "system/program.h"
#include "system/threads.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

using msvc6::String;

bool IsTcpIp(framework::CConnectionShortcut* shortcut) {
    return std::memcmp(shortcut->GetServiceProvider(), g_dpspGuidTcpip.get(), sizeof(framework::Guid)) == 0;
}

}  // namespace

S3RE_METHOD(0x00467390, MenuSharedData::RequestOpenConnection);
S3RE_METHOD(0x00467900, MenuSharedData::RequestCreateSession);
S3RE_METHOD(0x00467e00, MenuSharedData::RequestJoinLobbyGame);

// Purpose: Asks the menu net thread to open the connection the player
// picked in the connection dialog (for TCP/IP with the typed address),
// forgetting any chosen session.
std::uint32_t MenuSharedData::RequestOpenConnection(std::uint32_t providerIndex, const String* address) {
    Lock();
    framework::CConnectionShortcut chosen = shortcuts.Nearest(static_cast<std::int32_t>(providerIndex));
    if (IsTcpIp(&chosen)) {
        shortcut = framework::CTCPConnectionShortcut(*address);
        text_bc = *address;
    } else {
        shortcut = chosen;
    }
    requested_state = static_cast<std::int32_t>(MenuNetState::kConnectionOpen);
    session = framework::CRunningSession();
    net_to_event->Pulse();
    return Unlock();
}

// Purpose: Asks the menu net thread to host a new multiplayer game with
// the given game and player names (over TCP/IP: on this machine).
void MenuSharedData::RequestCreateSession(const String* gameName, const String* newPassword) {
    Lock();
    requested_state = static_cast<std::int32_t>(MenuNetState::kCreate);
    if (IsTcpIp(&shortcut)) {
        shortcut = framework::CTCPConnectionShortcut(texts::kEmpty.c_str());
    }
    game_name = *gameName;
    password = *newPassword;
    lobby_group.Clear();
    net_to_event->Pulse();
    Unlock();
}

// Purpose: Asks the menu net thread to join a game found in the online
// lobby: its host's address and session become the connection to open.
void MenuSharedData::RequestJoinLobbyGame(lobby::Group* game, const String* gamePassword) {
    Lock();
    if (net_state == static_cast<std::int32_t>(MenuNetState::kNone) ||
        net_state == static_cast<std::int32_t>(MenuNetState::kIdle)) {
        requested_state = static_cast<std::int32_t>(MenuNetState::kJoin);
        String host;
        game->GetAddressText(&host);
        shortcut = framework::CTCPConnectionShortcut(host);
        framework::Guid guid;
        session = framework::CRunningSession(*game->GetGuid(&guid));
        game_name = texts::kEmpty.c_str();
        password = *gamePassword;
        lobby_group.Assign(game);
        net_to_event->Pulse();
    }
    Unlock();
}

}  // namespace s3re::game
