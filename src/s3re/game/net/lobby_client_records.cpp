// Small members of the lobby client's records (Dirk\lobbyclient.cpp).

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "registration.h"

#include <cstdint>
#include <cstring>

namespace s3re::game {

using lobby::Group;
using lobby::PrivateChat;

// --- CPlayer

// --- CGroup

S3RE_METHOD(0x005db4c0, lobby::Group::GetGuid);

// A copy of the GUID of the group's game (its network session).
const framework::Guid* lobby::Group::GetGuid(framework::Guid* result) {
    const Group* const group = this;
    std::memcpy(result, group->entry.guid, sizeof(group->entry.guid));
    return result;
}

S3RE_METHOD(0x005db4f0, lobby::Group::GetPlayerCount);

// The group's player count: the players in its list, or the count the server told while the list is empty.
std::uint32_t lobby::Group::GetPlayerCount() {
    const Group* const group = this;
    return !group->players.empty() ? group->players.size() : group->player_count;
}

S3RE_METHOD(0x005db500, lobby::Group::GetServerNumbers);

// A copy of the server's six numbers shown on the lobby's first page.
std::uint32_t* lobby::Group::GetServerNumbers(std::uint32_t* result) {
    const Group* const group = this;
    for (int i = 0; i < 6; ++i) {
        result[i] = group->server_numbers[i];
    }
    return result;
}

S3RE_METHOD(0x005db530, lobby::Group::GetPlayers);

S3RE_METHOD(0x005db570, lobby::Group::operator<);

// The order of the sorted group vectors: by group id.
bool lobby::Group::operator<(const Group& other) const { return id < other.id; }

S3RE_METHOD(0x005dbf60, lobby::Group::SetPlayerCounts);

// Sets the group's player count, its limit and its flag.
void lobby::Group::SetPlayerCounts(std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    player_count = a;
    max_players = b;
    settings80 = c;
}

S3RE_METHOD(0x005dc1c0, lobby::Group::SetBlock84);

// Sets the server's six numbers.
void lobby::Group::SetBlock84(const std::uint32_t* source) {
    for (int i = 0; i < 6; ++i) {
        server_numbers[i] = source[i];
    }
}

// --- CChatMessage

S3RE_METHOD(0x005dc1e0, lobby::ChatMessage::ChatMessage);

// --- CPrivateChat

S3RE_METHOD(0x005dc780, lobby::PrivateChat::operator==);

// Two private chats are the same when they are with the same player.
bool lobby::PrivateChat::operator==(const PrivateChat& other) const { return partner == other.partner; }

// The address a message block goes to or came from.
s3re::game::lobby::SocketAddress* framework::CLMMessageBlock::GetAddress() { return key; }

// The bytes of a message block.
const std::uint8_t* Lobby_CLMMessageBlock_GetBytes(const framework::CLMMessageBlock* self) { return self->block.data; }

// --- The session

S3RE_METHOD(0x005cb7d0, lobby::LobbySession::IsConnectionLost);

// Whether the session lost its connection (checked first by most session requests).
std::uint32_t lobby::LobbySession::IsConnectionLost() { return connectionLost; }

}  // namespace s3re::game
