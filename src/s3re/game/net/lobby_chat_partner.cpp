// The partner of a private chat, found by address (Dirk\lobbyclient.cpp).

#include "game/net/lobby_client_layout.h"
#include "registration.h"

namespace s3re::game {

S3RE_METHOD(0x005cb7e0, lobby::LobbySession::GetPrivateChatPartner);

// The other side of the private chat with this address (an empty player when there is none).
lobby::Player lobby::LobbySession::GetPrivateChatPartner(const lobby::SocketAddress* address) {
    for (const lobby::PrivateChat& chat : privateChats) {
        if (chat.address == address) {
            return chat.partner;
        }
    }
    return lobby::Player();
}

}  // namespace s3re::game
