// The lobby client's destructor (Dirk\lobbyclient.cpp).

#include "game/framework/virtuals.h"
#include "game/framework/thread_layout.h"
#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

S3RE_METHOD(0x005dca40, lobby::LobbyClient::~LobbyClient);

// Tears the lobby client down: logs out and deletes the session, then frees its texts and lists.
lobby::LobbyClient::~LobbyClient() noexcept(false) {
    if (session != nullptr) {
        Logout();

        delete session;
    }
}

}  // namespace s3re::game
