// CLobbySession::OnAddGroupToGroup (0x005d2790) and OnAddGroupToGroup2
// (0x005d3b50) (Dirk\lobbyclient.cpp): the lobby server announces a group,
// or another player opens a private chat. The two do the same with
// messages of different layouts.

#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_message_classes.h"
#include "game/net/lobby_message_fields.h"
#include "game/net/lobby_session_handlers.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {
lobby::GroupRecord* Lobby_CGroupEntry_Copy(lobby::GroupRecord* self,
                                           const lobby::GroupRecord* other);  // game/net/lobby_socket_address.cpp

namespace {

using namespace lobby_handlers;

constexpr std::uint32_t kWantsImages = 0x4000000;  // the group flag that asks for the group's images
constexpr std::uint32_t kStatusGroupAdded = 2;     // kinds of status messages
constexpr std::uint32_t kStatusPrivateChat = 3;

struct AddGroupHandler {
    ReadMessageGroupFn readEntry;
    ReadMessageTextFn readText2;
    ReadMessageTextFn readText1;
    ReadMessageDwordFn readValue;
    ReadMessageDataFn readData;
    bool dropsFlags;         // the entry's flags and league don't count
    std::int32_t firstLine;  // the first ASSERT's line; the others at +8, +24, +28, +37, +41
};

constexpr AddGroupHandler kAddGroup{&Lobby_CLMAddGroupToGroup_GetGroup,
                                    &Lobby_CLMAddGroupToGroup_GetText2,
                                    &Lobby_CLMAddGroupToGroup_GetText1,
                                    &Lobby_CLMAddGroupToGroup_GetValue,
                                    &Lobby_CLMAddGroupToGroup_GetData,
                                    true,
                                    1789};
constexpr AddGroupHandler kAddGroup2{&Lobby_CLMAddGroupToGroup2_GetGroup,
                                     &Lobby_CLMAddGroupToGroup2_GetText2,
                                     &Lobby_CLMAddGroupToGroup2_GetText1,
                                     &Lobby_CLMAddGroupToGroup2_GetValue,
                                     &Lobby_CLMAddGroupToGroup2_GetData,
                                     false,
                                     1855};

// The message's ids: of the group the new one goes into, and of the new one.
std::uint32_t ParentIdOf(framework::CLMGeneric* message) { return message->FirstDword(); }
std::uint32_t GroupIdOf(framework::CLMGeneric* message) { return message->DwordAt4(); }

// The group the message describes.
lobby::Group ReadGroup(framework::CLMGeneric* message, const AddGroupHandler& h, bool joined) {
    lobby::GroupRecord entry;
    h.readEntry(message, &entry);
    if (h.dropsFlags) {
        const lobby::GroupRecord received = entry;
        Lobby_CGroupEntry_Copy(&entry, &received);
    }
    String text1;
    String text2;
    h.readText2(message, &text2);
    h.readText1(message, &text1);
    return lobby::Group(GroupIdOf(message), joined ? 1 : 0, &text1, &text2, message->DwordAt8(), &entry,
                        h.readData(message), h.readValue(message));
}

void AddTopLevel(LobbySession* session, framework::CLMGeneric* message, const AddGroupHandler& h) {
    if (FindGroup(session, GroupIdOf(message)) != nullptr) {
        FailWithSyncError(texts::kNotJoinedGroupsContain, h.firstLine + 8);
    }
    session->groups.Insert(ReadGroup(message, h, true));
    if ((message->DwordAt8() & kWantsImages) != 0) {
        lobby::CLMGetImageList request(GroupIdOf(message));
        session->connection->SendProtocolMessage(session->server, &request, 0);
    }
    AppendStatus(session, kStatusGroupAdded, 0, GroupIdOf(message));
}

// A player (not the server) opens a private chat.
void OpenPrivateChat(LobbySession* session, lobby::SocketAddress* sender, framework::CLMGeneric* message,
                     const AddGroupHandler& h) {
    if (GroupIdOf(message) != 0) {
        FailWithDataError(texts::kGroupIdIsZero, h.firstLine + 24);
    }
    lobby::Group* const group = FindGroup(session, ParentIdOf(message), h.firstLine + 28);
    lobby::Player* player = nullptr;
    for (lobby::Player& member : group->players) {
        if ((member.address.Equal(sender) & 0xff) != 0) {
            player = &member;
            break;
        }
    }
    if (player == nullptr) {
        FailWithSyncError(texts::kMemberIndexValid, h.firstLine + 37);
    }
    if (FindPrivateChat(session, player->id) != nullptr) {
        FailWithSyncError(texts::kNotPrivateChatsContain, h.firstLine + 41);
    }
    session->connection->AnswerPlayer(sender);
    session->privateChats.Append(lobby::PrivateChat(group, player, sender, 0));
    AppendStatus(session, kStatusPrivateChat, 0, player->id);
}

void HandleAddGroup(LobbySession* session, lobby::SocketAddress* sender, framework::CLMGeneric* message,
                    const AddGroupHandler& h) {
    if (sender != session->server) {
        OpenPrivateChat(session, sender, message, h);
    } else if (ParentIdOf(message) != 0) {
        lobby::Group* const parent = FindGroup(session, ParentIdOf(message), h.firstLine);
        lobby::Group group = ReadGroup(message, h, false);
        parent->AddVisibleGroup(&group);
    } else {
        AddTopLevel(session, message, h);
    }
}

}  // namespace

// Purpose: a group was added: from the server, a new group inside a known
// group or a new top-level group (which may ask the server for its
// images); from another player, the request to open a private chat with
// us inside a group we share.
void LobbyClient_CLobbySession_OnAddGroupToGroup(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                                 framework::CLMGeneric* message) {
    HandleAddGroup(SessionOf(self), sender, message, kAddGroup);
}

// Purpose: as OnAddGroupToGroup for the second message class.
void LobbyClient_CLobbySession_OnAddGroupToGroup2(lobby::CLMMessageHandler* self, lobby::SocketAddress* sender,
                                                  framework::CLMGeneric* message) {
    HandleAddGroup(SessionOf(self), sender, message, kAddGroup2);
}

S3RE_FUNCTION(0x005d2790, LobbyClient_CLobbySession_OnAddGroupToGroup);
S3RE_FUNCTION(0x005d3b50, LobbyClient_CLobbySession_OnAddGroupToGroup2);

}  // namespace s3re::game
