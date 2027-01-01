// The players of the lobby protocol, in a sorted index (Dirk\protocol.cpp).

#include "game/net/protocol_lifetime.h"
#include "game/net/protocol_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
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

using lobby_protocol::PlayerIndex;
using lobby_protocol::PlayerIndexVector;

using lobby_protocol::LobbyProtocol;

using lobby_protocol::PlayerProtocol;

constexpr std::uint32_t kAnswerArg4 = 0;
constexpr std::uint32_t kAnswerArg5 = 0xFFFFFFFFu;  // -1

// The entry of a key as GetPlayer finds it (an unknown key: the first entry; an empty index first gets one).
PlayerIndex* FindEntry(PlayerIndexVector* players, lobby::SocketAddress* key) {
    lobby_protocol::PlayerIndex probe(key);
    return &players->At(players->IndexOf(probe));
}

}  // namespace

S3RE_METHOD(0x00608ee0, lobby_protocol::LobbyProtocol::HasPlayer);
S3RE_METHOD(0x00608f80, lobby_protocol::LobbyProtocol::GetPlayerKeyAt);
S3RE_METHOD(0x00609010, lobby_protocol::LobbyProtocol::GetPlayer);
S3RE_METHOD(0x00608a80, lobby_protocol::LobbyProtocol::OpenPlayer);
S3RE_METHOD(0x00608c90, lobby_protocol::LobbyProtocol::AnswerPlayer);
S3RE_METHOD(0x00605d90, lobby_protocol::PlayerProtocol::AcknowledgeUpTo);

// Whether the lobby protocol has a player with this key.
std::uint32_t lobby_protocol::LobbyProtocol::HasPlayer(s3re::game::lobby::SocketAddress* key) {
    lobby_protocol::PlayerIndex probe(key);
    return players.Contains(probe) ? 1 : 0;
}

// The key of the player at a position of the lobby protocol's index (positions outside are clamped).
s3re::game::lobby::SocketAddress* lobby_protocol::LobbyProtocol::GetPlayerKeyAt(std::uint32_t index) {
    return players.At(static_cast<std::int32_t>(index)).key;
}

// The protocol state of the player with this key (an unknown key gives the first entry's; an empty index first gets an
// entry).
lobby_protocol::PlayerProtocol* lobby_protocol::LobbyProtocol::GetPlayer(s3re::game::lobby::SocketAddress* key) {
    return FindEntry(&players, key)->protocol;
}

namespace {

// The entry of a key, added to the index first when it is new.
PlayerIndex* AddOrFindEntry(lobby_protocol::LobbyProtocol* self, lobby::SocketAddress* key) {
    PlayerIndexVector* const players = &self->players;
    if ((self->HasPlayer(key) & 0xFF) == 0) {
        lobby_protocol::PlayerIndex entry(key);
        players->Append(entry);
    }
    return FindEntry(players, key);
}

}  // namespace

// Opens the protocol of the player with this key, adding the player to the index first when it is new.
void lobby_protocol::LobbyProtocol::OpenPlayer(s3re::game::lobby::SocketAddress* key) {
    const LobbyProtocol* const lobby = this;
    PlayerIndex* const entry = AddOrFindEntry(this, key);
    Lobby_CPlayerIndex_Open(entry, lobby->listener, lobby->localAddress, lobby->unk44);
}

// Answers the connection request of the player with this key (probably), adding the player to the index first when it
// is new.
void lobby_protocol::LobbyProtocol::AnswerPlayer(s3re::game::lobby::SocketAddress* key) {
    const LobbyProtocol* const lobby = this;
    PlayerIndex* const entry = AddOrFindEntry(this, key);
    Lobby_CPlayerIndex_Answer(entry, lobby->listener, lobby->localAddress, lobby->unk44, kAnswerArg4, kAnswerArg5);
}

// Takes an acknowledgement up to `value`: the ids below it leave the front of the list of ids waiting for one.
void lobby_protocol::PlayerProtocol::AcknowledgeUpTo(std::uint32_t value) {
    PlayerProtocol* const player = this;
    if (value < player->acknowledged) {
        return;
    }
    while (!pending.empty() && pending[0] < value) {
        pending.RemoveAt(0);
    }
    player->acknowledged = value;
}

}  // namespace s3re::game
