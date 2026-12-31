// LobbyClient::priv::CLobbySession (Dirk\lobbyclient.cpp): what the player
// asks of the lobby server (logon, logout, groups, texts).

#include "game/debug_log.h"
#include "game/framework/critical_section.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/lobby_session_handlers.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::msvc6 {
// Our replacement called here.
std::uint32_t Crt_rand();  // msvc6/crt_random.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacement called here (net/lobby_socket_address.cpp).
void Lobby_AppendSizedBlock(framework::CLMGeneric* self, const void* bytes, std::uint32_t size);

using namespace lobby_handlers;

namespace {

constexpr std::uint32_t kFlagHasData = 1u << 18;  // CreateGameGroup: the message carries the owner's data
constexpr std::uint32_t kNoParent = 0xffffffffu;  // CLMAddGroupToGroup2's second argument
constexpr std::uint32_t kNoText = 0xffffffffu;    // LobbySession::textId

// LobbySession::logonRetval.
constexpr std::uint32_t kLoggedOut = 2;
constexpr std::uint32_t kLogonPending = 3;
constexpr std::uint32_t kConnectionLost = 2;  // Logon's result

// The packet loss the original can simulate: the datagrams with a random
// number (0..32767) not below this are dropped, so none.
constexpr std::int32_t kSendBelow = 40000;

std::string TextOf(lobby::SocketAddress& address) { return address.GetText(1); }

}  // namespace

S3RE_METHOD(0x005c5c10, lobby::LobbySession::Logon);
S3RE_METHOD(0x005c5e80, lobby::LobbySession::Logout);
S3RE_METHOD(0x005ca430, lobby::LobbySession::JoinGroup);
S3RE_METHOD(0x005ca7d0, lobby::LobbySession::CreateGameGroup);
S3RE_METHOD(0x005cb4d0, lobby::LobbySession::GetTextMessage);
S3RE_METHOD(0x005cbad0, lobby::LobbySession::Send);

// Purpose: logs in to the first of the lobby servers that answers: sends
// the logon to all of them. The result is the logon's state so far.
std::uint32_t lobby::LobbySession::Logon(const lobby::SocketAddressVector& addresses, const std::string* user,
                                         const std::string* password, std::uint32_t version,
                                         const std::string* serial) {
    if ((IsConnectionLost() & 0xff) != 0) {
        return kConnectionLost;
    }
    const GameLock locked(lock);
    lobbyServer = 1;
    if (logonRetval == kLoggedOut) {
        logonRetval = kLogonPending;
        if (protocolPending == 0) {
            protocolPending = 1;
            serverAddresses = addresses;
            for (lobby::SocketAddress& address : serverAddresses) {
                lobby::SocketAddress* const sender = AddSender(&address);
                connection->OpenPlayer(sender);
                DebugLog(texts::kSearchingLobbyServer, TextOf(address).c_str());
                lobby::CLMLogon message(user, password, version, serial);
                connection->SendProtocolMessage(sender, &message, 0);
            }
        }
    }
    if (logonRetval != kLogonPending) {
        protocolPending = 0;
    }
    return logonRetval;
}

// Purpose: logs out of the lobby server (when connected) and forgets the
// session's own player, groups, chat messages and the other per-login
// state.
void lobby::LobbySession::Logout() {
    if ((IsConnectionLost() & 0xff) != 0) {
        return;
    }
    const GameLock locked(lock);
    if (server != nullptr) {
        lobby::CLMLogout message;
        connection->SendProtocolMessage(server, &message, 0);
        connection->Update_608ea0(server);
    }
    logonRetval = kLoggedOut;
    lobbyServer = 0;
    server = nullptr;
    textId = kNoText;
    text.clear();
    textArguments.Clear();
    connectionLost = 0;
    delete ownPlayer;
    ownPlayer = nullptr;
    serverData.Clear();
    serverAddresses.Clear();
    groups.Clear();
    chatMessages.Clear();
}

// Purpose: hands out a text of the server's and its arguments once it has
// arrived; the first call asks the server for it.
bool lobby::LobbySession::GetTextMessage(std::uint32_t id, std::string* result, lobby::TextVector* arguments) {
    if ((IsConnectionLost() & 0xff) != 0) {
        return true;
    }
    const GameLock locked(lock);
    if (textId != id) {
        text.clear();
        textArguments.Clear();
        textId = id;
        lobby::CLMGetTextMessage message(id);
        connection->SendProtocolMessage(server, &message, 0);
    }
    if (text.empty()) {
        return false;
    }
    *result = text;
    *arguments = textArguments;
    text.clear();
    textArguments.Clear();
    textId = kNoText;
    return true;
}

// Purpose: joins a lobby group (a chat room or a game) with its password.
void lobby::LobbySession::JoinGroup(const lobby::Group* group, const std::string* password) {
    if ((IsConnectionLost() & 0xff) != 0) {
        return;
    }
    const GameLock locked(lock);
    lobby::CLMAddPlayerToGroup message(group->id, ownPlayer->id, password, &ownPlayer->address, &ownPlayer->name);
    connection->SendProtocolMessage(server, &message, 0);
}

// Purpose: makes a group of the player's own (a chat room or a game) inside
// `parent`.
void lobby::LobbySession::CreateGameGroup(const lobby::Group* parent, const std::string* name,
                                          const std::string* description, std::uint32_t flags,
                                          const std::string* password, std::uint32_t maxPlayers,
                                          const framework::Guid* guid, std::uint32_t league, std::uint32_t build0,
                                          std::uint32_t build1, std::uint32_t version, std::uint32_t entryFlags,
                                          const void* data, std::uint32_t size) {
    if ((IsConnectionLost() & 0xff) != 0) {
        return;
    }
    const GameLock locked(lock);
    lobby::GroupRecord entry;
    entry.address = ownPlayer->address;
    std::memcpy(entry.guid, guid, sizeof(entry.guid));
    entry.version = version;
    entry.build[0] = build0;
    entry.build[1] = build1;
    entry.flags = entryFlags;
    entry.league = league;
    lobby::CLMAddGroupToGroup2 message(parent->id, kNoParent, name, description, password, flags, maxPlayers, &entry);
    if ((flags & kFlagHasData) != 0) {
        Lobby_AppendSizedBlock(&message, data, size);
    }
    connection->SendProtocolMessage(server, &message, 0);
}

// Purpose: sends a datagram of the lobby's protocol.
std::uint32_t lobby::LobbySession::Send(const framework::CLMMessageBlock* block) {
    auto* const message = const_cast<framework::CLMMessageBlock*>(block);
    if (static_cast<std::int32_t>(msvc6::Crt_rand()) >= kSendBelow) {
        DebugLog(texts::kDroppedBytes, message->GetSize(), TextOf(*message->GetAddress()).c_str());
        return 0;
    }
    return SendTo(message->GetAddress(), Lobby_CLMMessageBlock_GetBytes(message), message->GetSize());
}

}  // namespace s3re::game
