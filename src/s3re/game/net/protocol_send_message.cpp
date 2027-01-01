// Sending a message of the lobby protocol (Dirk\protocol.cpp).

#include "game/framework/virtuals.h"
#include "game/net/protocol_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/protocol.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using lobby_protocol::LobbyProtocol;
using lobby_protocol::PlayerIndex;

// The per-id statistics of one message sent.
void CountMessage(LobbyProtocol* self, framework::CLMGeneric* message) {
    const std::uint32_t id = message->GetId() & 0xff;
    self->bytesById[id] += message->GetSize();
    self->countById[message->GetId() & 0xff] += 1;
}

void SendToEntry(LobbyProtocol* self, std::uint32_t index, const framework::CLMGeneric* message) {
    self->players[index].protocol->Send(message);
}

// The position of the player `key` in the index (-1: none).
std::int32_t FindPlayer(LobbyProtocol* self, lobby::SocketAddress* key) {
    const PlayerIndex probe(key);
    return self->players.IndexOf(probe);
}

void SendProtocolMessageBody(LobbyProtocol* self, lobby::SocketAddress* key, framework::CLMGeneric* message,
                             bool direct, framework::CLMMessageBlock* block) {
    if (key != nullptr) {
        CountMessage(self, message);
        if (direct) {
            block->AppendMessage(message);
            self->bytesSent += block->GetSize();
            self->directBytes += block->GetSize();
            self->directCount += 1;
            self->listener->Send(block);
            return;
        }
        self->bytesSent += message->GetSize();
        self->players.At(FindPlayer(self, key)).protocol->Send(message);
        return;
    }
    for (std::uint32_t i = 0; i < self->players.size(); ++i) {
        CountMessage(self, message);
        self->bytesSent += message->GetSize();
        SendToEntry(self, i, message);
    }
}

}  // namespace

// Sends a lobby protocol message to one player (queued in its protocol, or directly as a block through the listener) or
// to every player (key 0), counting the bytes and messages sent per message id.
std::uint32_t lobby_protocol::LobbyProtocol::SendProtocolMessage(s3re::game::lobby::SocketAddress* key,
                                                                 s3re::game::framework::CLMGeneric* message,
                                                                 std::uint32_t direct) {
    framework::CLMMessageBlock block(key, 0);
    SendProtocolMessageBody(this, key, message, static_cast<std::uint8_t>(direct) != 0, &block);
    return 0;
}

S3RE_METHOD(0x00606ff0, lobby_protocol::LobbyProtocol::SendProtocolMessage);

}  // namespace s3re::game
