// The session's host is gone (Dirk\Net.cpp).

#include "containers/vector.h"
#include "game/framework/directx_drawer.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

constexpr std::uint32_t kSetIsHostArgument = 1;  // ignored by the setter
constexpr std::uint32_t kMarkGone = 1;           // DestroyPlayer's flag: SetType(3)

}  // namespace

S3RE_METHOD(0x00470b40, net::NetSession::OnSessionLost);

// The local player becomes the session's host while the game runs: marks the game settings as host and every other
// player as gone (once per session).
void net::NetSession::OnSessionLost() {
    containers::SortedVector<int> ids;
    if (closed != 0 && became_host == 0) {
        remote_player = nullptr;
        GameSettings_SetIsHost(&g_gameSettings.get(), kSetIsHostArgument);
        ids = g_gameSettings->SortedPlayerIdsOfType1();
        for (std::uint32_t i = 0; i < ids.size(); ++i) {
            const std::uint32_t local = g_gameSettings->LocalPlayerId();
            const auto id = static_cast<std::uint32_t>(ids[i]);
            if (id == local) {
                continue;
            }
            g_gameSettings->DestroyPlayer(id, kMarkGone);
        }
    }
    became_host = 1;
}

}  // namespace s3re::game
