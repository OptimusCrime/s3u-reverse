// LobbyClient::CLobbyClient's requests (the code after Dirk\lobbyclient.cpp):
// thin members that pass their arguments on to the session object
// (LobbyClient::priv::CLobbySession, the pointer at +4) and return what it
// returns. Names come from the lobby message each session member sends
// (Lobby::CLM* constructors it calls) and are ours. All thiscall; each
// forwards every stack argument unchanged in the same order.
//
//   address    ours                       session member    args
//   0x5dcc70   GetPatchInfos              0x5c50a0          7 (also +0x7c = the second argument)
//   0x5dd380   Logout                     0x5c5e80          0 (then byte +0xb0 = 0; EAX the session's)
//   0x5dd3b0   GetOwnPlayer(result)       0x5c6110          1 (EAX = result)
//   0x5dd4c0   TakeChatMessages(result)   0x5c6160          1 (EAX = result)
//   0x5dd4e0   SendChatMessage            0x5c62b0          2
//   0x5dd500   JoinGroup                  0x5ca430          2
//   0x5dd520   LeaveGroup                 0x5ca5e0          1
//   0x5dd570   CreateGameGroup            0x5ca7d0          14
//   0x5dd5d0   UpdateGroup                0x5caa90          10
//   0x5dd610   CreateGroup                0x5cab50          2
//   0x5dd630   RemoveGroup                0x5caf60          2
//   0x5dd650   OpenPrivateChat            0x5cb0b0          3
//   0x5dd670   AnswerPrivateChat          0x5ca210          2
//   0x5dd690   GetPrivateChats(result)    0x5c9e20          1 (EAX = result)
//   0x5dd6b0   SendPrivateChatMessage     0x5c9f60          2
//   0x5dd6d0   ClosePrivateChat           0x5ca100          1
//   0x5dd6e0   GetTextMessage             0x5cb4d0          3
//   0x5dd700   SendGameStatus             0x5cb000          6
//   0x5dd730   Forward_5cba60             0x5cba60          1 (passes the argument to the protocol, 0x6091c0)
// Messages sent: Login: CLMCheckFileVersion; Logout: CLMLogout; chat:
// CLMChatMessage2; join/leave: CLMAddPlayerToGroup / CLMRemovePlayerFromGroup;
// CreateGameGroup: CLMAddGroupToGroup2; UpdateGroup: CLMUpdateGroup;
// CreateGroup / RemoveGroup: CLMAddGroupToGroup / CLMRemoveGroupFromGroup;
// AnswerPrivateChat: CLMResult; GetTextMessage: CLMGetTextMessage;
// SendGameStatus: CLMGameStatus.
//
// IsLoggedIn (0x005dd3a0): AL = byte +0xb0 (upper EAX the caller's).
// TakeStatusMessage (0x005dd530) (message) ret 4: the session's 0x5cbc70
//   (takes the oldest status message into `message`; AL = whether there was
//   one); if there was one, message->0x49fbb0() is 6 and message's dword +4
//   (Folded_GetMember4 0x618250) is non-zero, Logout (0x5dd380). AL = the
//   session's result (upper EAX: the last call's).
// Lobby_CallCompare_5ddb60 (0x005ddb60) (a, b) ret 8, ECX unused: a->0x5e1cb0(b)
//   (Dirk\Lobby.cpp), EAX = its AL zero-extended; probably a Watcom compare
//   callback.

#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

// Our replacements called here.
namespace s3re::game {
std::uint32_t Lobby_CServerData_Equal(const lobby::ServerData* self,
                                      const lobby::ServerData* other);  // game/net/lobby_address_compare.cpp
}  // namespace s3re::game

namespace s3re::game {

using lobby::LobbyClient;

namespace {

lobby::LobbySession* Session(LobbyClient* self) {
    return self->session;
}

constexpr std::uint32_t kLogoutStatusKind = 6;  // the status message kind that ends the login

}  // namespace

using D = std::uint32_t;
using msvc6::String;

void LobbyClient_CLobbyClient_RemoveGroup(lobby::LobbyClient* self, const lobby::Group* group, const lobby::Group* parent);
std::uint32_t Lobby_CallCompare_5ddb60(const s3re::game::lobby::ServerData* a, const s3re::game::lobby::ServerData* b);

S3RE_METHOD(0x005dcc70, lobby::LobbyClient::GetPatchInfos);

// Purpose: asks the lobby's index servers for the patch infos of this
// game version (CheckFileVersion), and collects their answer on a later
// call; remembers the second argument.
std::uint32_t lobby::LobbyClient::GetPatchInfos(D a0, D a1, D a2, watcom::VectorBase* files,
                                                                 watcom::VectorBase* versions, watcom::VectorBase* ids, std::uint32_t* dword) {
    loginArg = a1;
    return Session(this)->GetPatchInfos(a0, a1, a2, files, versions, ids, dword);
}

S3RE_METHOD(0x005dd380, lobby::LobbyClient::Logout);

// Purpose: logs out of the lobby server.
std::uint32_t lobby::LobbyClient::Logout() {
    const std::uint32_t result =
        (Session(this))->Logout();
    loggedIn = 0;
    return result;
}

S3RE_METHOD(0x005dd3a0, lobby::LobbyClient::IsLoggedIn);

// Purpose: whether the client is logged in to a lobby server.
std::uint32_t lobby::LobbyClient::IsLoggedIn() {
    return loggedIn;  // AL; callers test AL only
}

S3RE_METHOD(0x005dd3b0, lobby::LobbyClient::GetOwnPlayer);

// Purpose: a copy of the own player's record (an empty one when there is none).
s3re::game::lobby::Player* lobby::LobbyClient::GetOwnPlayer(s3re::game::lobby::Player* result) {
    (Session(this))
        ->GetOwnPlayer(result);
    return result;
}

S3RE_METHOD(0x005dd4c0, lobby::LobbyClient::TakeChatMessages);

// Purpose: the chat messages received since the last call.
s3re::game::lobby::ChatMessageVector* lobby::LobbyClient::TakeChatMessages(lobby::ChatMessageVector* result) {
    (Session(this))->TakeChatMessages(result);
    return result;
}

S3RE_METHOD(0x005dd4e0, lobby::LobbyClient::SendChatMessage);

// Purpose: sends a chat message to the players of a group.
std::uint32_t lobby::LobbyClient::SendChatMessage(const lobby::Group* group, const String* text) {
    return Session(this)->SendChatMessage(group, text);
}

S3RE_METHOD(0x005dd500, lobby::LobbyClient::JoinGroup);

// Purpose: joins a group (a chat room or a game).
std::uint32_t lobby::LobbyClient::JoinGroup(const lobby::Group* group, const String* password) {
    return (Session(this))
        ->JoinGroup(group, password);
}

S3RE_METHOD(0x005dd520, lobby::LobbyClient::LeaveGroup);

// Purpose: leaves a group.
std::uint32_t lobby::LobbyClient::LeaveGroup(const lobby::Group* group) {
    return (Session(this))->LeaveGroup(group);
}

S3RE_METHOD(0x005dd530, lobby::LobbyClient::TakeStatusMessage);

// Purpose: takes the oldest status message of the session; a message that
// reports the end of the login logs out.
std::uint32_t lobby::LobbyClient::TakeStatusMessage(s3re::game::lobby::StatusMessage* message) {
    std::uint32_t eax = (Session(this))->TakeStatusMessage(message);
    const auto taken = static_cast<std::uint8_t>(eax);
    if (taken != 0) {
        lobby::StatusMessage* const status = message;
        eax = status->GetKind();
        if (eax == kLogoutStatusKind) {
            eax = status->GetValue();
            if (eax != 0) {
                eax = Logout();
            }
        }
    }
    return (eax & 0xFFFFFF00u) | taken;  // AL: the session's result; the rest the last call's
}

S3RE_METHOD(0x005dd570, lobby::LobbyClient::CreateGameGroup);

// Purpose: creates a game (a group with a network address and settings).
std::uint32_t lobby::LobbyClient::CreateGameGroup(const lobby::Group* parent, const String* name, const String* description, std::uint32_t flags, const String* password, std::uint32_t a5, const s3re::game::framework::Guid* guid, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10, std::uint32_t a11, const void* a12, std::uint32_t a13) {
    return (Session(this))
        ->CreateGameGroup(parent, name, description, flags, password, a5, guid, a7, a8, a9, a10, a11, a12, a13);
}

S3RE_METHOD(0x005dd5d0, lobby::LobbyClient::UpdateGroup);

// Purpose: changes a group's settings.
void lobby::LobbyClient::UpdateGroup(const lobby::Group* group, std::uint32_t changes, const String* a2, const String* a3, const String* a4, std::uint32_t flags, std::uint32_t a6, const lobby::GroupRecord* info, const void* data, std::uint32_t size) {
    (Session(this))->UpdateGroup(group, changes, a2, a3, a4, flags, a6, info, data, size);
}

S3RE_METHOD(0x005dd610, lobby::LobbyClient::CreateGroup);

// Purpose: creates a group (a chat room).
void lobby::LobbyClient::CreateGroup(const lobby::Group* group, const lobby::Group* parent) {
    Session(this)->CreateGroup(group, parent);
}

S3RE_FUNCTION(0x005dd630, LobbyClient_CLobbyClient_RemoveGroup);

// Purpose: removes a group.
void LobbyClient_CLobbyClient_RemoveGroup(lobby::LobbyClient* self, const lobby::Group* group, const lobby::Group* parent) {
    (Session(self))
        ->RemoveGroup(group, parent);
}

S3RE_METHOD(0x005dd650, lobby::LobbyClient::OpenPrivateChat);

// Purpose: opens a private chat with a player.
void lobby::LobbyClient::OpenPrivateChat(const s3re::game::lobby::Group* a0, const s3re::game::lobby::Player* a1, D a2) {
    Session(this)->OpenPrivateChat(a0, a1, a2);
}

S3RE_METHOD(0x005dd670, lobby::LobbyClient::AnswerPrivateChat);

// Purpose: answers another player's private chat request.
std::uint32_t lobby::LobbyClient::AnswerPrivateChat(const s3re::game::lobby::PrivateChat* a0, D a1) {
    return (Session(this))->AnswerPrivateChat(a0, a1);
}

S3RE_METHOD(0x005dd690, lobby::LobbyClient::GetPrivateChats);

// Purpose: a copy of the open private chats.
lobby::PrivateChatVector* lobby::LobbyClient::GetPrivateChats(lobby::PrivateChatVector* result) {
    (Session(this))->GetPrivateChats(result);
    return result;
}

S3RE_METHOD(0x005dd6b0, lobby::LobbyClient::SendPrivateChatMessage);

// Purpose: sends a message in a private chat.
void lobby::LobbyClient::SendPrivateChatMessage(const s3re::game::lobby::PrivateChat* a0, const s3re::msvc6::String* a1) {
    (Session(this))->SendPrivateChatMessage(a0, a1);
}

S3RE_METHOD(0x005dd6d0, lobby::LobbyClient::ClosePrivateChat);

// Purpose: closes a private chat.
void lobby::LobbyClient::ClosePrivateChat(const s3re::game::lobby::PrivateChat* a0) {
    (Session(this))->ClosePrivateChat(a0);
}

S3RE_METHOD(0x005dd6e0, lobby::LobbyClient::GetTextMessage);

// Purpose: asks the server for a text (probably the message of the day or
// a news text).
std::uint32_t lobby::LobbyClient::GetTextMessage(std::uint32_t id, String* text, watcom::VectorBase* arguments) {
    return (Session(this))
        ->GetTextMessage(id, text, arguments);
}

S3RE_METHOD(0x005dd700, lobby::LobbyClient::SendGameStatus);

// Purpose: reports a game's status (running, results) to the server.
void lobby::LobbyClient::SendGameStatus(const lobby::Group* game, const msvc6::String* a1, s3re::watcom::VectorBase* a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5) {
    (Session(this))
        ->SendGameStatus(game, a1, a2, a3, a4, a5);
}

S3RE_METHOD(0x005dd730, lobby::LobbyClient::Forward_5cba60);

// Purpose: changes the connection timeout of the lobby server, in
// milliseconds (the lobby manager sets one or ten minutes).
void lobby::LobbyClient::Forward_5cba60(std::uint32_t a0) {
    (Session(this))
        ->AdjustConnectionTimeout(a0);
}

S3RE_FUNCTION(0x005ddb60, Lobby_CallCompare_5ddb60);

// Purpose: probably a Watcom container's comparison callback: a->0x5e1cb0(b)
// as a 0/1 value.
std::uint32_t Lobby_CallCompare_5ddb60(const s3re::game::lobby::ServerData* a, const s3re::game::lobby::ServerData* b) {
    return Lobby_CServerData_Equal(a, b) & 0xFF;
}

}  // namespace s3re::game
