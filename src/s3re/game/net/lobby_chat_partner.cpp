// LobbyClient::priv::CLobbySession::GetPrivateChatPartner (0x005cb7e0,
// Dirk\lobbyclient.cpp): the partner of the private chat whose address (a
// sender of the UDP session) is `address`.

#include "game/net/lobby_client_layout.h"
#include "registration.h"

namespace s3re::game {

S3RE_METHOD(0x005cb7e0, lobby::LobbySession::GetPrivateChatPartner);

// Purpose: the lobby's private-chat handling: who the other side of the
// private chat with a given address is (an empty player when there is none).
lobby::Player lobby::LobbySession::GetPrivateChatPartner(const lobby::SocketAddress* address) {
    for (const lobby::PrivateChat& chat : privateChats) {
        if (chat.address == address) {
            return chat.partner;
        }
    }
    return lobby::Player();
}

}  // namespace s3re::game
