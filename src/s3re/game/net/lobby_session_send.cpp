// Members of the lobby session that send one message (Dirk\lobbyclient.cpp).

#include "game/framework/critical_section.h"
#include "game/net/lobby_message_classes.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/protocol_layout.h"
#include "registration.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

using lobby::LobbySession;

namespace {

// Sends the message `build` makes to the lobby server, unless the
// connection is lost, with the session locked.
template <typename Build>
void SendLocked(LobbySession* session, Build build) {
    const GameLock locked(session->lock);
    if (static_cast<std::uint8_t>(session->IsConnectionLost()) == 0) {
        auto message = build();
        session->connection->SendProtocolMessage(session->server, &message, 0);
    }
}

}  // namespace

S3RE_METHOD(0x005caa90, lobby::LobbySession::UpdateGroup);

// Sends the lobby server a group's changed settings.
void lobby::LobbySession::UpdateGroup(const s3re::game::lobby::Group* group, std::uint32_t a2, const std::string* a3,
                                      const std::string* a4, const std::string* a5, std::uint32_t a6, std::uint32_t a7,
                                      const s3re::game::lobby::GroupRecord* a8, const void* a9, std::uint32_t a10) {
    SendLocked(this, [&] { return lobby::CLMUpdateGroup(group->GetId(), a2, a3, a4, a5, a6, a7, a8, a9, a10); });
}

S3RE_METHOD(0x005caf60, lobby::LobbySession::RemoveGroup);

// Asks the lobby server to remove a group from its parent group.
void lobby::LobbySession::RemoveGroup(const s3re::game::lobby::Group* group, const s3re::game::lobby::Group* parent) {
    SendLocked(this, [&] {
        const std::uint32_t parentId = parent->GetId();
        return lobby::CLMRemoveGroupFromGroup(group->GetId(), parentId);
    });
}

S3RE_METHOD(0x005cb000, lobby::LobbySession::SendGameStatus);

// Sends the lobby server the status of a game group.
void lobby::LobbySession::SendGameStatus(const s3re::game::lobby::Group* group, const std::string* a2,
                                         const lobby::GameStatuses& a3, std::uint32_t a4, std::uint32_t a5,
                                         std::uint32_t a6) {
    SendLocked(this, [&] { return lobby::CLMGameStatus(group->GetId(), a2, a3, a4, a5, a6); });
}

}  // namespace s3re::game
