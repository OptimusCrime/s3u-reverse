// LobbyClient::priv::CLobbySession::OnConnectionClosed (0x5cc840, Dirk\
// lobbyclient.cpp).

#include "game/debug_log.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_session_handlers.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>
#include <string>

namespace s3re::game {

using namespace lobby_handlers;

namespace {

// The status messages' kinds.
constexpr std::uint32_t kChatClosed = 5;
constexpr std::uint32_t kDisconnected = 6;

}  // namespace

S3RE_METHOD(0x005cc840, lobby::LobbySession::OnConnectionClosed);

// Purpose: a lobby connection was closed: the server's (log out, report it
// in the status messages, forget the server) or a private chat's (close the
// chat or report its partner gone and drop it).
void lobby::LobbySession::OnConnectionClosed(lobby::SocketAddress* address, std::uint32_t byLocal,
                                             std::uint32_t reason) {
    const bool lost = (byLocal & 0xff) != 0;
    std::string text = address->GetText(1);
    DebugLog(texts::kLogConnectionClosed, text.c_str(), byLocal & 0xff, reason);
    if (address == server) {
        if (!lost) {
            Logout();
        }
        AppendStatus(this, kDisconnected, reason == 0 ? 7 : reason == 1 ? 2 : 5, 0);
        connectionLost = 1;
        server = nullptr;
        return;
    }
    const lobby::Player partner = GetPrivateChatPartner(address);
    if (partner.id == 0) {
        return;
    }
    const lobby::PrivateChat chat(partner.id);
    if (!lost) {
        ClosePrivateChat(&chat);
        return;
    }
    AppendStatus(this, kChatClosed, reason == 0 ? 0 : 2, partner.id);
    if (const lobby::PrivateChat* const found = FindSame(privateChats, chat); found != nullptr) {
        privateChats.RemoveAt(static_cast<std::int32_t>(found - privateChats.data()));
    }
}

}  // namespace s3re::game
