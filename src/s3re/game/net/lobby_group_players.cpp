// CLobbySession::OnAddPlayerToGroup (0x005d5990), OnMessage37 (0x005d5f60)
// and OnMessage38 (0x005d6520) (Dirk\lobbyclient.cpp): a player came into a
// group. Three messages, each with more fields than the one before.

#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_fields.h"
#include "game/net/lobby_session_handlers.h"
#include "msvc6/string.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

using namespace lobby_handlers;

struct PlayerHandler {
    std::int32_t firstLine;  // the first ASSERT's line; the second at +3
    ReadMessageDwordFn readGroupId;
    ReadMessageDwordFn readPlayerId;
    ReadMessageAddressFn readAddress;
    ReadMessageTextFn readName;
    ReadMessageTextFn readText;  // the others: not in every message
    ReadMessageDwordFn readClan;
    ReadMessageDwordFn readLast;
};

constexpr PlayerHandler kAddPlayer{1936,
                                   &Lobby_CLMAddPlayerToGroup_GetDword4,
                                   &Lobby_CLMAddPlayerToGroup_GetDword8,
                                   &Lobby_CLMAddPlayerToGroup_GetAddress,
                                   &Lobby_CLMAddPlayerToGroup_GetText,
                                   nullptr,
                                   nullptr,
                                   nullptr};
constexpr PlayerHandler kMessage37{1950,
                                   &Lobby_CLMMessage37_GetDword4,
                                   &Lobby_CLMMessage37_GetDword8,
                                   &Lobby_CLMMessage37_GetAddress,
                                   &Lobby_CLMMessage37_GetText1,
                                   &Lobby_CLMMessage37_GetText3,
                                   &Lobby_CLMMessage37_GetCount,
                                   nullptr};
constexpr PlayerHandler kMessage38{1964,
                                   &Lobby_CLMMessage38_GetDword4,
                                   &Lobby_CLMMessage38_GetDword8,
                                   &Lobby_CLMMessage38_GetAddress,
                                   &Lobby_CLMMessage38_GetText1,
                                   &Lobby_CLMMessage38_GetText3,
                                   &Lobby_CLMMessage38_GetCount,
                                   &Lobby_CLMMessage38_GetCount2};

void HandlePlayerToGroup(LobbySession* session, const lobby::SocketAddress* sender, framework::CLMGeneric* message,
                         const PlayerHandler& h) {
    AssertFromServer(session, sender, h.firstLine);
    lobby::Group* const group = FindGroup(session, h.readGroupId(message), h.firstLine + 3);
    String name;
    String text;
    lobby::SocketAddress address;
    h.readAddress(message, &address);
    h.readName(message, &name);
    if (h.readText != nullptr) {
        h.readText(message, &text);
    }
    const std::uint32_t clan = h.readClan != nullptr ? h.readClan(message) : 0;
    const std::uint32_t last = h.readLast != nullptr ? h.readLast(message) : 0;
    group->players.Insert(lobby::Player(h.readPlayerId(message), clan, &name, &text, address, last));
}

}  // namespace

// Purpose: the lobby server added a player to a group: the session's copy
// of the group gets the player.
void lobby::LobbySession::OnMessage12(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    HandlePlayerToGroup(SessionOf(this), sender, message, kAddPlayer);
}

// Purpose: probably the lobby server's full player record for a group
// (message 37: a player with two texts and a count) added to the session's
// copy of the group.
void lobby::LobbySession::OnMessage37(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    HandlePlayerToGroup(SessionOf(this), sender, message, kMessage37);
}

// Purpose: as message 37 with one more count (message 38).
void lobby::LobbySession::OnMessage38(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    HandlePlayerToGroup(SessionOf(this), sender, message, kMessage38);
}

S3RE_METHOD(0x005d5990, lobby::LobbySession::OnMessage12);
S3RE_METHOD(0x005d5f60, lobby::LobbySession::OnMessage37);
S3RE_METHOD(0x005d6520, lobby::LobbySession::OnMessage38);

}  // namespace s3re::game
