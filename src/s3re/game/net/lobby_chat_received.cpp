// A chat line arrived (Dirk\lobbyclient.cpp). The two messages do the same with different layouts.

#include "game/debug_log.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_received.h"
#include "game/net/lobby_session_handlers.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

using namespace lobby_handlers;

constexpr std::uint32_t kPrivateLine = 1;  // ChatMessage's last field

// The ASSERTs' lines: the first one's; the others follow at +2, +13, +15, +16.
constexpr std::int32_t kChatMessageLine = 1701;
constexpr std::int32_t kChatMessage2Line = 1733;

// (Line: a ChatLine or a ChatLine2)
template <typename Line>
void OnGroupMessage(LobbySession* session, const Line& received, std::int32_t line) {
    const std::uint32_t groupId = received.GroupId();
    const std::uint32_t playerId = received.PlayerId();
    lobby::Group* const group = FindGroup(session, groupId);
    if (group == nullptr) {
        FailWithSyncError(texts::kJoinedGroupsContain, line);
    }
    if (FindSame(group->players, lobby::Player(playerId)) == nullptr) {
        FailWithSyncError(texts::kGroupMemberContains, line + 2);
    }
    if (session->ignoredPlayers.Contains(playerId)) {
        DebugLog(texts::kLogDroppingChat, playerId);
        return;
    }
    const std::string text = received.Text();
    lobby::ChatMessage message(groupId, playerId, &text, received.Flags());
    session->AddChatMessage(&message);
}

template <typename Line>
void OnPrivateMessage(LobbySession* session, const lobby::SocketAddress* sender, const Line& received,
                      std::int32_t line) {
    const std::uint32_t playerId = received.PlayerId();
    const lobby::PrivateChat* const chat = FindPrivateChat(session, playerId);
    if (chat == nullptr) {
        FailWithSyncError(texts::kPrivateChatsContain, line + 13);
    }
    if (chat->address != sender) {
        FailWithDataError(texts::kChatAddressIsSender, line + 15);
    }
    if (chat->partner.id != playerId) {
        FailWithDataError(texts::kChatPartnerIsSender, line + 16);
    }
    const std::string text = received.Text();
    lobby::ChatMessage message(chat->partner.id, playerId, &text, kPrivateLine);
    session->AddChatMessage(&message);
}

template <typename Line>
void HandleChat(LobbySession* session, const lobby::SocketAddress* sender, const Line& received, std::int32_t line) {
    if (received.GroupId() != 0) {
        OnGroupMessage(session, received, line);
    } else {
        OnPrivateMessage(session, sender, received, line);
    }
}

}  // namespace

// A chat message arrived from the lobby server, either to a group we joined or in a private chat: after checking it is
// consistent with the session's groups and private chats, it is added to the session's chat (unless the sender is on
// the ignore list).
void lobby::LobbySession::OnChatMessage(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    HandleChat(SessionOf(this), sender, lobby::received::ChatLine(message), kChatMessageLine);
}

// As OnChatMessage for the second chat message class (its group messages carry one more field).
void lobby::LobbySession::OnChatMessage2(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    HandleChat(SessionOf(this), sender, lobby::received::ChatLine2(message), kChatMessage2Line);
}

S3RE_METHOD(0x005d0800, lobby::LobbySession::OnChatMessage);
S3RE_METHOD(0x005d1610, lobby::LobbySession::OnChatMessage2);

}  // namespace s3re::game
