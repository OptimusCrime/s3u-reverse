// CLobbySession::OnRemovePlayerFromGroup (0x005d6af0, Dirk\lobbyclient.cpp).

#include "game/debug_log.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_session_handlers.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {
std::uint32_t Lobby_CLMRemovePlayerFromGroup_GetDword4(framework::CLMGeneric* self);  // the group
std::uint32_t Lobby_CLMRemovePlayerFromGroup_GetDword8(framework::CLMGeneric* self);  // the player

namespace {

using namespace lobby_handlers;

constexpr std::int32_t kFromServerLine = 1978;
constexpr std::int32_t kIndexFoundLine = 1981;

void ClosePartnerChats(LobbySession* session, std::uint32_t groupId, std::uint32_t playerId) {
    auto& chats = session->privateChats;
    std::uint32_t i = 0;
    while (i < chats.length) {
        const lobby::PrivateChat& chat = chats.data[i];
        if (chat.group.id == groupId && chat.partner.id == playerId) {
            DebugLog(texts::kLogChatPartnerLeftGroup, groupId, playerId);
            chats.RemoveAt(static_cast<std::int32_t>(i));
        } else {
            ++i;
        }
    }
}

// The original compares the chats with the group at the dropped one's place
// after dropping it: it closes the chats of the next group (or the last
// one), not those of the group left. Kept.
void DropOwnGroup(LobbySession* session, std::uint32_t index) {
    session->groups.RemoveAt(static_cast<std::int32_t>(index));
    auto& chats = session->privateChats;
    std::uint32_t i = 0;
    while (i < chats.length) {
        if (chats.data[i].group.id == GroupAt(session, index)->id) {
            chats.RemoveAt(static_cast<std::int32_t>(i));
        } else {
            ++i;
        }
    }
}

}  // namespace

// Purpose: the lobby server removed a player from a group: the session's
// copy of the group loses the player, private chats with that player in
// the group are closed, and when the player is us, the group and all its
// private chats are dropped.
void LobbyClient_CLobbySession_OnRemovePlayerFromGroup(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                                       framework::CLMGeneric* message) {
    LobbySession* const session = SessionOf(self);
    AssertFromServer(session, sender, kFromServerLine);
    const std::uint32_t groupId = Lobby_CLMRemovePlayerFromGroup_GetDword4(message);
    const std::uint32_t playerId = Lobby_CLMRemovePlayerFromGroup_GetDword8(message);
    lobby::Group* const group = FindGroup(session, groupId, kIndexFoundLine);
    lobby::Player player(playerId);
    group->RemovePlayer(&player);
    ClosePartnerChats(session, groupId, playerId);
    if (playerId == session->ownPlayer->id) {
        DropOwnGroup(session, static_cast<std::uint32_t>(group - session->groups.data));
    }
}

S3RE_FUNCTION(0x005d6af0, LobbyClient_CLobbySession_OnRemovePlayerFromGroup);

}  // namespace s3re::game
