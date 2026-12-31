// CLobbySession::OnChatMessage (0x005d0800) and OnChatMessage2 (0x005d1610)
// (Dirk\lobbyclient.cpp): a chat line arrived. The two do the same with
// messages of different layouts.

#include "game/debug_log.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_fields.h"
#include "game/net/lobby_session_handlers.h"
#include "game/texts.h"
#include "msvc6/string.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

using namespace lobby_handlers;

constexpr std::uint32_t kPrivateLine = 1;  // ChatMessage's last field

struct ChatHandler {
    ReadMessageDwordFn readGroupId;
    ReadMessageDwordFn readPlayerId;
    ReadMessageTextFn readText;
    ReadMessageDwordFn readLast;  // the group message's last field
    std::int32_t firstLine;       // the first ASSERT's line; the others follow at +2, +13, +15, +16
};

constexpr ChatHandler kChatMessage{&Lobby_CLMMessage11_GetDword4, &Lobby_CLMMessage11_GetDword8,
                                   &Lobby_CLMMessage11_GetTextC, [](framework::CLMGeneric*) { return 0u; }, 1701};
constexpr ChatHandler kChatMessage2{[](framework::CLMGeneric* message) { return message->FirstDword(); },
                                    [](framework::CLMGeneric* message) { return message->DwordAt4(); },
                                    &Lobby_CLMChatMessage2_GetText,
                                    [](framework::CLMGeneric* message) { return message->DwordAt8(); }, 1733};

void OnGroupMessage(LobbySession* session, framework::CLMGeneric* message, const ChatHandler& h) {
    const std::uint32_t groupId = h.readGroupId(message);
    const std::uint32_t playerId = h.readPlayerId(message);
    lobby::Group* const group = FindGroup(session, groupId);
    if (group == nullptr) {
        FailWithSyncError(texts::kJoinedGroupsContain, h.firstLine);
    }
    if (FindSame(group->players, lobby::Player(playerId)) == nullptr) {
        FailWithSyncError(texts::kGroupMemberContains, h.firstLine + 2);
    }
    if (session->ignoredPlayers.Contains(playerId)) {
        DebugLog(texts::kLogDroppingChat, playerId);
        return;
    }
    String text;
    h.readText(message, &text);
    lobby::ChatMessage line(groupId, playerId, &text, h.readLast(message));
    session->AddChatMessage(&line);
}

void OnPrivateMessage(LobbySession* session, const lobby::SocketAddress* sender, framework::CLMGeneric* message,
                      const ChatHandler& h) {
    const std::uint32_t playerId = h.readPlayerId(message);
    const lobby::PrivateChat* const chat = FindPrivateChat(session, playerId);
    if (chat == nullptr) {
        FailWithSyncError(texts::kPrivateChatsContain, h.firstLine + 13);
    }
    if (chat->address != sender) {
        FailWithDataError(texts::kChatAddressIsSender, h.firstLine + 15);
    }
    if (chat->partner.id != playerId) {
        FailWithDataError(texts::kChatPartnerIsSender, h.firstLine + 16);
    }
    String text;
    h.readText(message, &text);
    lobby::ChatMessage line(chat->partner.id, playerId, &text, kPrivateLine);
    session->AddChatMessage(&line);
}

void HandleChat(LobbySession* session, const lobby::SocketAddress* sender, framework::CLMGeneric* message,
                const ChatHandler& h) {
    if (h.readGroupId(message) != 0) {
        OnGroupMessage(session, message, h);
    } else {
        OnPrivateMessage(session, sender, message, h);
    }
}

}  // namespace

// Purpose: a chat message arrived from the lobby server, either to a group
// we joined or in a private chat: after checking it is consistent with the
// session's groups and private chats, it is added to the session's chat
// (unless the sender is on the ignore list).
void lobby::LobbySession::OnMessage11(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    HandleChat(SessionOf(this), sender, message, kChatMessage);
}

// Purpose: as OnChatMessage for the second chat message class (its group
// messages carry one more field).
void lobby::LobbySession::OnMessage30(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    HandleChat(SessionOf(this), sender, message, kChatMessage2);
}

S3RE_METHOD(0x005d0800, lobby::LobbySession::OnMessage11);
S3RE_METHOD(0x005d1610, lobby::LobbySession::OnMessage30);

}  // namespace s3re::game
