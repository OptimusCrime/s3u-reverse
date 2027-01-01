// A player came into a group (Dirk\lobbyclient.cpp). Three messages, each with more fields than the one before.

#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_received.h"
#include "game/net/lobby_session_handlers.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

namespace {

using namespace lobby_handlers;

using namespace lobby::received;

// The group a player came into. `line`: of the first ASSERT; the second at +3.
lobby::Group* GroupOf(LobbySession* session, const lobby::SocketAddress* sender, const AddedPlayer& added,
                      std::int32_t line) {
    AssertFromServer(session, sender, line);
    return FindGroup(session, added.GroupId(), line + 3);
}

}  // namespace

// The lobby server added a player to a group: the session's copy of the group gets the player.
void lobby::LobbySession::OnAddPlayerToGroup(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    const AddedPlayer added(message);
    lobby::Group* const group = GroupOf(SessionOf(this), sender, added, 1936);
    const std::string name = added.Name();
    const std::string clanText;
    group->players.Insert(lobby::Player(added.PlayerId(), 0, &name, &clanText, added.Address(), 0));
}

// Probably the lobby server's full player record for a group (message 37: a player with two texts and a count) added to
// the session's copy of the group.
void lobby::LobbySession::OnAddPlayerToGroup2(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    const AddedPlayer2 added(message);
    lobby::Group* const group = GroupOf(SessionOf(this), sender, added, 1950);
    const std::string name = added.Name();
    const std::string clanText = added.ClanText();
    group->players.Insert(lobby::Player(added.PlayerId(), added.Clan(), &name, &clanText, added.Address(), 0));
}

// As message 37 with one more count (message 38).
void lobby::LobbySession::OnAddPlayerToGroup3(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    const AddedPlayer3 added(message);
    lobby::Group* const group = GroupOf(SessionOf(this), sender, added, 1964);
    const std::string name = added.Name();
    const std::string clanText = added.ClanText();
    group->players.Insert(
        lobby::Player(added.PlayerId(), added.Clan(), &name, &clanText, added.Address(), added.LastNumber()));
}

S3RE_METHOD(0x005d5990, lobby::LobbySession::OnAddPlayerToGroup);
S3RE_METHOD(0x005d5f60, lobby::LobbySession::OnAddPlayerToGroup2);
S3RE_METHOD(0x005d6520, lobby::LobbySession::OnAddPlayerToGroup3);

}  // namespace s3re::game
