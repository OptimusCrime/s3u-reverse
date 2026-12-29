// The lobby session's lists handed out as copies (Dirk\lobbyclient.cpp):
// TakeChatMessages (0x005c6160), GetPrivateChats (0x005c9e20).

#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "registration.h"

namespace s3re::game {

S3RE_METHOD(0x005c6160, lobby::LobbySession::TakeChatMessages);
S3RE_METHOD(0x005c9e20, lobby::LobbySession::GetPrivateChats);

// Purpose: the chat messages received since the last call; they leave the
// session.
lobby::ChatMessages lobby::LobbySession::TakeChatMessages() {
    const GameLock locked(lock);
    ChatMessages taken = chatMessages;
    chatMessages.Clear();
    return taken;
}

// Purpose: a copy of the open private chats.
lobby::PrivateChats lobby::LobbySession::GetPrivateChats() { return privateChats; }

}  // namespace s3re::game
