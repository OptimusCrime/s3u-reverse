// The menus go online (Dirk\MenuShared.cpp).

#include "game/framework/critical_section.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/ui/lobby_manager_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {}  // namespace

S3RE_METHOD(0x004676e0, MenuSharedData::ConnectToLobby);

// Logs on to the online lobby: opens a new lobby session, hands the player's lobby name to the lobby manager and marks
// the menus online.
void MenuSharedData::ConnectToLobby() {
    const GameLock locked(GetLock());
    lobby_client->NewSession();
    lobby_manager->Start(&player_name, g_config->Dword28(), true);
    online = 1;
    lobby_group.Clear();
}

}  // namespace s3re::game
