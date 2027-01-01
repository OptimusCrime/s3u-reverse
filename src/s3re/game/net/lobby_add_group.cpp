// The lobby server announces a group, or another player opens a private chat (Dirk\lobbyclient.cpp). The two messages
// do the same; the second one's group record is longer.

#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/lobby_received.h"
#include "game/net/lobby_session_handlers.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>
#include <string>

namespace s3re::game {
namespace {

using namespace lobby_handlers;

constexpr std::uint32_t kWantsImages = 0x4000000;  // the group flag that asks for the group's images
constexpr std::uint32_t kStatusGroupAdded = 2;     // kinds of status messages
constexpr std::uint32_t kStatusPrivateChat = 3;

using lobby::received::AddedGroup;
using lobby::received::AddedGroup2;

// The ASSERTs' lines: the first one's; the others at +8, +24, +28, +37, +41.
constexpr std::int32_t kAddGroupLine = 1789;
constexpr std::int32_t kAddGroup2Line = 1855;

// The group the message describes.
lobby::Group ReadGroup(const AddedGroup& added, bool joined) {
    const lobby::GroupRecord record = added.Record();
    const std::string description = added.Description();
    const std::string name = added.Name();
    return lobby::Group(added.GroupId(), joined ? 1 : 0, &name, &description, added.Flags(), &record, added.Data(),
                        added.DataSize());
}

void AddTopLevel(LobbySession* session, const AddedGroup& added, std::int32_t line) {
    if (FindGroup(session, added.GroupId()) != nullptr) {
        FailWithSyncError(texts::kNotJoinedGroupsContain, line + 8);
    }
    session->groups.Insert(ReadGroup(added, true));
    if ((added.Flags() & kWantsImages) != 0) {
        lobby::CLMGetImageList request(added.GroupId());
        session->connection->SendProtocolMessage(session->server, &request, 0);
    }
    AppendStatus(session, kStatusGroupAdded, 0, added.GroupId());
}

// A player (not the server) opens a private chat.
void OpenPrivateChat(LobbySession* session, lobby::SocketAddress* sender, const AddedGroup& added, std::int32_t line) {
    if (added.GroupId() != 0) {
        FailWithDataError(texts::kGroupIdIsZero, line + 24);
    }
    lobby::Group* const group = FindGroup(session, added.ParentId(), line + 28);
    lobby::Player* player = nullptr;
    for (lobby::Player& member : group->players) {
        if (member.address == *sender) {
            player = &member;
            break;
        }
    }
    if (player == nullptr) {
        FailWithSyncError(texts::kMemberIndexValid, line + 37);
    }
    if (FindPrivateChat(session, player->id) != nullptr) {
        FailWithSyncError(texts::kNotPrivateChatsContain, line + 41);
    }
    session->connection->AnswerPlayer(sender);
    session->privateChats.Append(lobby::PrivateChat(group, player, sender, 0));
    AppendStatus(session, kStatusPrivateChat, 0, player->id);
}

void HandleAddGroup(LobbySession* session, lobby::SocketAddress* sender, const AddedGroup& added, std::int32_t line) {
    if (sender != session->server) {
        OpenPrivateChat(session, sender, added, line);
    } else if (added.ParentId() != 0) {
        lobby::Group* const parent = FindGroup(session, added.ParentId(), line);
        lobby::Group group = ReadGroup(added, false);
        parent->AddVisibleGroup(&group);
    } else {
        AddTopLevel(session, added, line);
    }
}

}  // namespace

// A group was added: from the server, a new group inside a known group or a new top-level group (which may ask the
// server for its images); from another player, the request to open a private chat with us inside a group we share.
void lobby::LobbySession::OnAddGroupToGroup(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    HandleAddGroup(SessionOf(this), sender, AddedGroup(message), kAddGroupLine);
}

// As OnAddGroupToGroup for the second message class.
void lobby::LobbySession::OnAddGroupToGroup2(lobby::SocketAddress* sender, framework::CLMGeneric* message) {
    HandleAddGroup(SessionOf(this), sender, AddedGroup2(message), kAddGroup2Line);
}

S3RE_METHOD(0x005d2790, lobby::LobbySession::OnAddGroupToGroup);
S3RE_METHOD(0x005d3b50, lobby::LobbySession::OnAddGroupToGroup2);

}  // namespace s3re::game
