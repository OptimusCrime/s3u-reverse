// CLobbySession::OpenPrivateChat (0x005cb0b0, Dirk\lobbyclient.cpp).

#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/lobby_session_handlers.h"
#include "game/net/protocol_layout.h"
#include "msvc6/string.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

using namespace lobby_handlers;

constexpr std::uint32_t kMessageNoTarget = 0xFFFFFFFFu;  // CLMAddGroupToGroup's seventh argument
constexpr std::uint8_t kChatOpened = 1;                  // CPrivateChat's last argument

// The session's record of a player of a group; an empty one when it has none.
// (A group it doesn't know is looked for in the first one instead.)
lobby::Player KnownPlayer(LobbySession* session, const lobby::Group& group, const lobby::Player& player) {
    lobby::Group* known = FindSame(session->groups, group);
    if (known == nullptr) {
        known = GroupAt(session, 0);
    }
    const lobby::Player* const found = FindSame(known->players, player);
    return found != nullptr ? *found : lobby::Player();
}

void SendOpenMessage(LobbySession* session, lobby::SocketAddress* peer, const lobby::Group& group,
                     std::uint32_t flags) {
    const String empty;
    lobby::GroupRecord info;
    lobby::CLMAddGroupToGroup message(group.id, 0, &empty, &empty, &empty, flags, kMessageNoTarget,
                                      info.ConstructInfo());
    session->connection->SendProtocolMessage(peer, &message, 0);
}

}  // namespace

S3RE_METHOD(0x005cb0b0, lobby::LobbySession::OpenPrivateChat);

// Purpose: opens a private chat with another player of a lobby group:
// connects to that player directly, tells them, and keeps the chat in the
// session's list.
void lobby::LobbySession::OpenPrivateChat(const lobby::Group* group, const Player* partner, std::uint32_t flags) {
    if (connectionLost != 0) {
        return;
    }
    const GameLock locked(lock);
    lobby::Player player = KnownPlayer(this, *group, *partner);
    lobby::SocketAddress* const peer = AddSender(&player.address);
    connection->OpenPlayer(peer);
    SendOpenMessage(this, peer, *group, flags);
    privateChats.Append(lobby::PrivateChat(group, &player, peer, kChatOpened));
}

}  // namespace s3re::game
