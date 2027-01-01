// Constructors and small members of the lobby client's objects (Dirk\lobbyclient.cpp).

#include "game/framework/win32_errors.h"
#include "game/framework/critical_section.h"
#include "game/framework/virtuals.h"
#include "game/net/socket_address.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/protocol_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

using lobby::LobbyClient;
using lobby::LobbySession;

namespace {

constexpr std::uint32_t kGetLobbyServerListId = 5;
constexpr std::uint32_t kNewSessionLine = 2730;

// A new session.
lobby::LobbySession* AllocateSession() { return new lobby::LobbySession(); }

}  // namespace

S3RE_METHOD(0x005e16f0, lobby::CLMGetLobbyServerList::CLMGetLobbyServerList);

// Constructor of the lobby message that asks for the list of lobby servers.
lobby::CLMGetLobbyServerList::CLMGetLobbyServerList() : CLMGeneric(kGetLobbyServerListId) {}

S3RE_METHOD(0x005cba60, lobby::LobbySession::AdjustConnectionTimeout);

// Changes the connection timeout of the lobby server (the lobby manager sets 60 seconds or 10 minutes), unless the
// connection is lost.
void lobby::LobbySession::AdjustConnectionTimeout(std::uint32_t timeout) {
    LobbySession* const session = this;
    const GameLock locked(session->lock);
    if (static_cast<std::uint8_t>(IsConnectionLost()) == 0) {
        session->connection->AdjustPlayerTimeout(session->server, timeout);
    }
}

S3RE_METHOD(0x005dc460, lobby::ChatMessage::operator==);

// Whether two lobby chat messages are the same (sender, kind and text).
bool lobby::ChatMessage::operator==(const ChatMessage& other) const {
    return unk04 == other.unk04 && unk08 == other.unk08 && text == other.text;
}

S3RE_METHOD(0x005dcbd0, lobby::LobbyClient::NewSession);

// Replaces the lobby client's session by a fresh one (before a login), handing it the client's saved vector.
void lobby::LobbyClient::NewSession() {
    LobbyClient* const client = this;

    delete client->session;

    client->session = nullptr;
    client->unkB1 = 0;
    client->loggedIn = 0;
    client->session = AllocateSession();
    if (client->session == nullptr) {
        Win32_ThrowOutOfMemory(texts::kLpSession.c_str(), texts::kLobbyClientSourceFile.c_str(), kNewSessionLine);
    }
    client->session->SetIndexServers(client->indexServerAddresses);
}

S3RE_METHOD(0x005c5040, lobby::LobbySession::SetIndexServers);

// The index servers of a session, unless its connection is lost.
void lobby::LobbySession::SetIndexServers(const SocketAddressVector& addresses) {
    if (static_cast<std::uint8_t>(IsConnectionLost()) == 0) {
        indexServerAddresses = addresses;
    }
}

}  // namespace s3re::game
