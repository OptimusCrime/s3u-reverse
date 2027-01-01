// The lobby client's requests (Dirk\lobbyclient.cpp): each passes its arguments on to the session (LobbySession) and
// returns what that returns; without a session there is nothing to do.

#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace s3re::game {

using lobby::LobbyClient;

namespace {

lobby::LobbySession* Session(LobbyClient* self) { return self->session; }

constexpr std::uint32_t kLogoutStatusKind = 6;  // the status message kind that ends the login

}  // namespace

using D = std::uint32_t;

S3RE_METHOD(0x005dcc70, lobby::LobbyClient::GetPatchInfos);

// Asks the lobby's index servers for the patch infos of this game version (CheckFileVersion), and collects their answer
// on a later call; remembers the second argument.
bool lobby::LobbyClient::GetPatchInfos(const GameVersion& version, PatchInfos* infos) {
    loginArg = version.group;
    return Session(this)->GetPatchInfos(version, infos);
}

S3RE_METHOD(0x005dd380, lobby::LobbyClient::Logout);

// Logs out of the lobby server.
void lobby::LobbyClient::Logout() {
    Session(this)->Logout();
    loggedIn = 0;
}

S3RE_METHOD(0x005dd3a0, lobby::LobbyClient::IsLoggedIn);

// Whether the client is logged in to a lobby server.
bool lobby::LobbyClient::IsLoggedIn() { return loggedIn != 0; }

S3RE_METHOD(0x005dd3b0, lobby::LobbyClient::GetOwnPlayer);

// A copy of the own player's record (an empty one when there is none).
lobby::Player lobby::LobbyClient::GetOwnPlayer() { return Session(this)->GetOwnPlayer(); }

S3RE_METHOD(0x005dd4c0, lobby::LobbyClient::TakeChatMessages);

// The chat messages received since the last call.
lobby::ChatMessages lobby::LobbyClient::TakeChatMessages() { return Session(this)->TakeChatMessages(); }

S3RE_METHOD(0x005dd4e0, lobby::LobbyClient::SendChatMessage);

// Sends a chat message to the players of a group.
void lobby::LobbyClient::SendChatMessage(const lobby::Group* group, const std::string* text) {
    Session(this)->SendChatMessage(group, text);
}

S3RE_METHOD(0x005dd500, lobby::LobbyClient::JoinGroup);

// Joins a group (a chat room or a game).
void lobby::LobbyClient::JoinGroup(const lobby::Group* group, const std::string* password) {
    Session(this)->JoinGroup(group, password);
}

S3RE_METHOD(0x005dd520, lobby::LobbyClient::LeaveGroup);

// Leaves a group.
void lobby::LobbyClient::LeaveGroup(const lobby::Group* group) { Session(this)->LeaveGroup(group); }

S3RE_METHOD(0x005dd530, lobby::LobbyClient::TakeStatusMessage);

// Takes the oldest status message of the session; a message that reports the end of the login logs out.
bool lobby::LobbyClient::TakeStatusMessage(lobby::StatusMessage* message) {
    if (!Session(this)->TakeStatusMessage(message)) {
        return false;
    }
    if (message->kind == kLogoutStatusKind && message->value != 0) {
        Logout();
    }
    return true;
}

S3RE_METHOD(0x005dd570, lobby::LobbyClient::CreateGameGroup);

// Creates a game (a group with a network address and settings).
void lobby::LobbyClient::CreateGameGroup(const lobby::Group* parent, const std::string* name,
                                         const std::string* description, std::uint32_t flags,
                                         const std::string* password, std::uint32_t maxPlayers,
                                         const framework::Guid* guid, std::uint32_t league, std::uint32_t build0,
                                         std::uint32_t build1, std::uint32_t version, std::uint32_t entryFlags,
                                         const void* data, std::uint32_t size) {
    Session(this)->CreateGameGroup(parent, name, description, flags, password, maxPlayers, guid, league, build0, build1,
                                   version, entryFlags, data, size);
}

S3RE_METHOD(0x005dd5d0, lobby::LobbyClient::UpdateGroup);

// Changes a group's settings.
void lobby::LobbyClient::UpdateGroup(const lobby::Group* group, std::uint32_t changes, const std::string* a2,
                                     const std::string* a3, const std::string* a4, std::uint32_t flags,
                                     std::uint32_t a6, const lobby::GroupRecord* info, const void* data,
                                     std::uint32_t size) {
    (Session(this))->UpdateGroup(group, changes, a2, a3, a4, flags, a6, info, data, size);
}

S3RE_METHOD(0x005dd610, lobby::LobbyClient::CreateGroup);

// Creates a group (a chat room).
void lobby::LobbyClient::CreateGroup(const lobby::Group* group, const lobby::Group* parent) {
    Session(this)->CreateGroup(group, parent);
}

S3RE_METHOD(0x005dd630, lobby::LobbyClient::RemoveGroup);

// Removes a group.
void lobby::LobbyClient::RemoveGroup(const lobby::Group* group, const lobby::Group* parent) {
    (Session(this))->RemoveGroup(group, parent);
}

S3RE_METHOD(0x005dd650, lobby::LobbyClient::OpenPrivateChat);

// Opens a private chat with a player.
void lobby::LobbyClient::OpenPrivateChat(const s3re::game::lobby::Group* a0, const s3re::game::lobby::Player* a1,
                                         D a2) {
    Session(this)->OpenPrivateChat(a0, a1, a2);
}

S3RE_METHOD(0x005dd670, lobby::LobbyClient::AnswerPrivateChat);

// Answers another player's private chat request.
void lobby::LobbyClient::AnswerPrivateChat(const lobby::PrivateChat* chat, bool accept) {
    Session(this)->AnswerPrivateChat(chat, accept);
}

S3RE_METHOD(0x005dd690, lobby::LobbyClient::GetPrivateChats);

// A copy of the open private chats.
lobby::PrivateChats lobby::LobbyClient::GetPrivateChats() { return Session(this)->GetPrivateChats(); }

S3RE_METHOD(0x005dd6b0, lobby::LobbyClient::SendPrivateChatMessage);

// Sends a message in a private chat.
void lobby::LobbyClient::SendPrivateChatMessage(const s3re::game::lobby::PrivateChat* a0, const std::string* a1) {
    (Session(this))->SendPrivateChatMessage(a0, a1);
}

S3RE_METHOD(0x005dd6d0, lobby::LobbyClient::ClosePrivateChat);

// Closes a private chat.
void lobby::LobbyClient::ClosePrivateChat(const s3re::game::lobby::PrivateChat* a0) {
    (Session(this))->ClosePrivateChat(a0);
}

S3RE_METHOD(0x005dd6e0, lobby::LobbyClient::GetTextMessage);

// Asks the server for a text (probably the message of the day or a news text).
bool lobby::LobbyClient::GetTextMessage(std::uint32_t id, std::string* text, lobby::TextVector* arguments) {
    return Session(this)->GetTextMessage(id, text, arguments);
}

S3RE_METHOD(0x005dd700, lobby::LobbyClient::SendGameStatus);

// Reports a game's status (running, results) to the server.
void lobby::LobbyClient::SendGameStatus(const lobby::Group* game, const std::string* a1, const lobby::GameStatuses& a2,
                                        std::uint32_t a3, std::uint32_t a4, std::uint32_t a5) {
    (Session(this))->SendGameStatus(game, a1, a2, a3, a4, a5);
}

S3RE_METHOD(0x005dd730, lobby::LobbyClient::AdjustConnectionTimeout);

// Changes the connection timeout of the lobby server, in milliseconds (the lobby manager sets one or ten minutes).
void lobby::LobbyClient::AdjustConnectionTimeout(std::uint32_t timeout) {
    Session(this)->AdjustConnectionTimeout(timeout);
}

}  // namespace s3re::game
