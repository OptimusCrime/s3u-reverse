// The lobby protocol's periodic step (Dirk\protocol.cpp).

#include "game/framework/virtuals.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/net/protocol_layout.h"
#include "registration.h"
#include "system/clock.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Updates each player's connection with the current time and drops the players whose connection closed (telling the
// listener how it closed).
void lobby_protocol::LobbyProtocol::UpdatePlayers() {
    lobby_protocol::PlayerIndexVector& players = this->players;
    const std::uint32_t now = Milliseconds();
    std::uint32_t i = 0;
    while (i < players.size()) {
        players[i].protocol->Update(now);
        if ((players[i].protocol->IsClosedOrIdle() & 0xFF) == 0) {
            ++i;
            continue;
        }
        const std::uint32_t kind = players[i].protocol->CloseKind();
        listener->OnConnectionClosed(players[i].key, 1, kind);
        players.RemoveAt(static_cast<std::int32_t>(i));
    }
}

S3RE_METHOD(0x00607390, lobby_protocol::LobbyProtocol::UpdatePlayers);

}  // namespace s3re::game
