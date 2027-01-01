// A player's request to open a connection (Dirk\protocol.cpp).

#include "game/net/protocol_lifetime.h"
#include "game/framework/virtuals.h"
#include "game/framework/framework_layout.h"
#include "game/net/protocol_layout.h"
#include "game/call.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {}  // namespace s3re::game
namespace s3re::game {

namespace {

using lobby_protocol::PlayerIndexVector;

using lobby_protocol::PlayerIndex;

constexpr std::uint32_t kAnswerAccept = 1;

// The entry of the player `key` (none: the first one's).
PlayerIndex& EntryOf(PlayerIndexVector& players, lobby::SocketAddress* key) {
    return players.At(players.IndexOf(PlayerIndex(key)));
}

}  // namespace

// A new player (when accepted) is added to the index and answered; a known one's protocol takes the request.
void lobby_protocol::LobbyProtocol::OnOpenConnection(s3re::game::lobby::SocketAddress* key,
                                                     framework::CLMGeneric* message, std::uint32_t accept) {
    auto* const p = this;
    const bool known = static_cast<std::uint8_t>(HasPlayer(key)) != 0;
    if (!known && static_cast<std::uint8_t>(accept) != 0) {
        players.Append(PlayerIndex(key));
        PlayerIndex* const entry = &EntryOf(players, key);
        const std::uint32_t value = message->FirstDword();
        Lobby_CPlayerIndex_Answer(entry, p->listener, p->localAddress, p->unk44, kAnswerAccept, value);
        return;
    }
    const PlayerIndex* const entry = &EntryOf(players, key);
    const std::uint32_t value = message->FirstDword();
    entry->protocol->ReceivedOpenConnection(value, accept);
}

S3RE_METHOD(0x00609600, lobby_protocol::LobbyProtocol::OnOpenConnection);

}  // namespace s3re::game
