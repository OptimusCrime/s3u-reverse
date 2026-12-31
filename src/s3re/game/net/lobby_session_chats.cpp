// LobbyClient::priv::CLobbySession's private chats (Dirk\lobbyclient.cpp).

#include "game/framework/critical_section.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/lobby_session_handlers.h"
#include "game/net/protocol_layout.h"
#include "registration.h"

#include <cstdint>
#include <string>

namespace s3re::game {

using namespace lobby_handlers;

namespace {

// CLMResult's answers to an invitation.
constexpr std::uint32_t kResultAccepted = 100;
constexpr std::uint32_t kResultDeclined = 101;
constexpr std::uint32_t kPrivateMessage = 1;  // ChatMessage::unk1c

}  // namespace

S3RE_METHOD(0x005c9f60, lobby::LobbySession::SendPrivateChatMessage);
S3RE_METHOD(0x005ca100, lobby::LobbySession::ClosePrivateChat);
S3RE_METHOD(0x005ca210, lobby::LobbySession::AnswerPrivateChat);
S3RE_METHOD(0x005ca5e0, lobby::LobbySession::LeaveGroup);

// Purpose: closes the connection of a private chat.
void lobby::LobbySession::ClosePrivateChat(const lobby::PrivateChat* key) {
    const GameLock locked(lock);
    const lobby::PrivateChat* const chat = FindSame(privateChats, *key);
    connection->Update_608ea0(chat != nullptr ? chat->address : nullptr);
}

// Purpose: sends a line to the partner of a private chat and shows it to
// the player too.
void lobby::LobbySession::SendPrivateChatMessage(const lobby::PrivateChat* key, const std::string* text) {
    if ((IsConnectionLost() & 0xff) != 0) {
        return;
    }
    const GameLock locked(lock);
    const lobby::PrivateChat* const found = FindSame(privateChats, *key);
    const lobby::PrivateChat chat = found != nullptr ? *found : lobby::PrivateChat();
    lobby::CLMChatMessage2 message(0, ownPlayer->id, text, 0);
    connection->SendProtocolMessage(chat.address, &message, 0);
    lobby::ChatMessage shown(chat.partner.id, ownPlayer->id, text, kPrivateMessage);
    AddChatMessage(&shown);
}

// Purpose: answers an invitation to a private chat.
void lobby::LobbySession::AnswerPrivateChat(const lobby::PrivateChat* key, std::uint32_t accept) {
    const GameLock locked(lock);
    lobby::PrivateChat* chat = FindSame(privateChats, *key);
    if (chat == nullptr && privateChats.size() != 0) {
        chat = &privateChats[0];  // (the original's list clamps the index -1)
    }
    const bool accepted = (accept & 0xff) != 0;
    lobby::CLMResult message(accepted ? kResultAccepted : kResultDeclined, ownPlayer->id);
    connection->SendProtocolMessage(chat != nullptr ? chat->address : nullptr, &message, 0);
    if (accepted && chat != nullptr) {
        chat->flag174 = 1;
    }
}

// Purpose: leaves a lobby group (tells the server) and drops the private
// chats that belong to it.
void lobby::LobbySession::LeaveGroup(const lobby::Group* group) {
    if ((IsConnectionLost() & 0xff) != 0) {
        return;
    }
    const GameLock locked(lock);
    lobby::CLMRemovePlayerFromGroup message(group->id, ownPlayer->id);
    connection->SendProtocolMessage(server, &message, 0);
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(privateChats.size());) {
        if (privateChats[i].group.IsSame(group)) {
            privateChats.RemoveAt(i);
        } else {
            ++i;
        }
    }
}

}  // namespace s3re::game
