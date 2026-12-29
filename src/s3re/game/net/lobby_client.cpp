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
#include "hooks.h"

#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_CServerData_Equal(const lobby::ServerData* self, void*,
                                                 const lobby::ServerData* other);  // game/net/lobby_address_compare.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_SendChatMessage(lobby::LobbySession* self, void* edx,
                                                                   const lobby::Group* group,
                                                                   const msvc6::String* text);  // game/net/lobby_send_chat.cpp (naked)
std::uint32_t __fastcall LobbyClient_CLobbySession_OpenPrivateChat(lobby::LobbySession* self, void* edx,
                                                                   const lobby::Group* group,
                                                                   const lobby::Player* partner,
                                                                   std::uint32_t a3);  // game/net/lobby_open_private_chat.cpp (naked)
}  // namespace s3re::game

namespace s3re::game {

using lobby::LobbyClient;

namespace {

template <std::size_t>
using Dword = std::uint32_t;

// __fastcall (ECX = this, EDX unused) with N dword stack arguments: the
// shape of a thiscall member with N arguments.
template <typename Seq>
struct ThisCall;
template <std::size_t... I>
struct ThisCall<std::index_sequence<I...>> {
    using Fn = std::uint32_t(__fastcall*)(void* self, void* edx, Dword<I>... args);
};
template <std::size_t N>
using ThisFn = typename ThisCall<std::make_index_sequence<N>>::Fn;

lobby::LobbySession* Session(LobbyClient* self) {
    return self->session;
}

constexpr std::uintptr_t kSessionGetPatchInfos = 0x005c50a0;
constexpr std::uintptr_t kSessionLogout = 0x005c5e80;
constexpr std::uintptr_t kSessionGetOwnPlayer = 0x005c6110;
constexpr std::uintptr_t kSessionTakeChatMessages = 0x005c6160;
constexpr std::uintptr_t kSessionSendChatMessage = 0x005c62b0;
constexpr std::uintptr_t kSessionJoinGroup = 0x005ca430;
constexpr std::uintptr_t kSessionLeaveGroup = 0x005ca5e0;
constexpr std::uintptr_t kSessionCreateGameGroup = 0x005ca7d0;
constexpr std::uintptr_t kSessionUpdateGroup = 0x005caa90;
constexpr std::uintptr_t kSessionCreateGroup = 0x005cab50;
constexpr std::uintptr_t kSessionRemoveGroup = 0x005caf60;
constexpr std::uintptr_t kSessionOpenPrivateChat = 0x005cb0b0;
constexpr std::uintptr_t kSessionAnswerPrivateChat = 0x005ca210;
constexpr std::uintptr_t kSessionGetPrivateChats = 0x005c9e20;
constexpr std::uintptr_t kSessionSendPrivateChatMessage = 0x005c9f60;
constexpr std::uintptr_t kSessionClosePrivateChat = 0x005ca100;
constexpr std::uintptr_t kSessionGetTextMessage = 0x005cb4d0;
constexpr std::uintptr_t kSessionSendGameStatus = 0x005cb000;
constexpr std::uintptr_t kSession5cba60 = 0x005cba60;
constexpr std::uintptr_t kSessionTakeStatusMessage = 0x005cbc70;
constexpr std::uintptr_t kStatusMessageKind = 0x0049fbb0;  // (Dirk\nethelp.cpp) thiscall, no arguments
constexpr std::uintptr_t kFoldedGetMember4 = 0x00618250;
constexpr std::uintptr_t kClientLogout = 0x005dd380;
constexpr std::uintptr_t kLobbyCompare = 0x005e1cb0;  // (Dirk\Lobby.cpp) thiscall, 1 argument

constexpr std::uint32_t kLogoutStatusKind = 6;  // the status message kind that ends the login

}  // namespace

using D = std::uint32_t;
using msvc6::String;

std::uint32_t __fastcall LobbyClient_CLobbyClient_GetPatchInfos(lobby::LobbyClient* self, void* edx, D a0, D a1, D a2, watcom::VectorBase* files,
                                                                 watcom::VectorBase* versions, watcom::VectorBase* ids, std::uint32_t* dword);
std::uint32_t __fastcall LobbyClient_CLobbyClient_Logout(lobby::LobbyClient* self, void* edx);
std::uint32_t __fastcall LobbyClient_CLobbyClient_IsLoggedIn(lobby::LobbyClient* self, void* edx);
s3re::game::lobby::Player* __fastcall LobbyClient_CLobbyClient_GetOwnPlayer(lobby::LobbyClient* self, void* edx, s3re::game::lobby::Player* result);
s3re::game::lobby::ChatMessageVector* __fastcall LobbyClient_CLobbyClient_TakeChatMessages(lobby::LobbyClient* self, void* edx, lobby::ChatMessageVector* result);
std::uint32_t __fastcall LobbyClient_CLobbyClient_SendChatMessage(lobby::LobbyClient* self, void* edx, const lobby::Group* group, const String* text);
std::uint32_t __fastcall LobbyClient_CLobbyClient_JoinGroup(lobby::LobbyClient* self, void* edx, const lobby::Group* group, const String* password);
std::uint32_t __fastcall LobbyClient_CLobbyClient_LeaveGroup(lobby::LobbyClient* self, void* edx, const lobby::Group* group);
std::uint32_t __fastcall LobbyClient_CLobbyClient_TakeStatusMessage(lobby::LobbyClient* self, void* edx, s3re::game::lobby::StatusMessage* message);
std::uint32_t __fastcall LobbyClient_CLobbyClient_CreateGameGroup(lobby::LobbyClient* self, void* edx, const lobby::Group* parent, const String* name, const String* description, std::uint32_t flags, const String* password, std::uint32_t a5, const s3re::game::framework::Guid* guid, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10, std::uint32_t a11, const void* a12, std::uint32_t a13);
void __fastcall LobbyClient_CLobbyClient_UpdateGroup(lobby::LobbyClient* self, void* edx, const lobby::Group* group, std::uint32_t changes, const String* a2, const String* a3, const String* a4, std::uint32_t flags, std::uint32_t a6, const lobby::GroupRecord* info, const void* data, std::uint32_t size);
void __fastcall LobbyClient_CLobbyClient_CreateGroup(lobby::LobbyClient* self, void* edx, const lobby::Group* group, const lobby::Group* parent);
void __fastcall LobbyClient_CLobbyClient_RemoveGroup(lobby::LobbyClient* self, void* edx, const lobby::Group* group, const lobby::Group* parent);
void __fastcall LobbyClient_CLobbyClient_OpenPrivateChat(lobby::LobbyClient* self, void* edx, const s3re::game::lobby::Group* a0, const s3re::game::lobby::Player* a1, D a2);
std::uint32_t __fastcall LobbyClient_CLobbyClient_AnswerPrivateChat(lobby::LobbyClient* self, void* edx, const s3re::game::lobby::PrivateChat* a0, D a1);
lobby::PrivateChatVector* __fastcall LobbyClient_CLobbyClient_GetPrivateChats(lobby::LobbyClient* self, void* edx, lobby::PrivateChatVector* result);
void __fastcall LobbyClient_CLobbyClient_SendPrivateChatMessage(lobby::LobbyClient* self, void* edx, const s3re::game::lobby::PrivateChat* a0, const s3re::msvc6::String* a1);
void __fastcall LobbyClient_CLobbyClient_ClosePrivateChat(lobby::LobbyClient* self, void* edx, const s3re::game::lobby::PrivateChat* a0);
std::uint32_t __fastcall LobbyClient_CLobbyClient_GetTextMessage(lobby::LobbyClient* self, void* edx, std::uint32_t id, String* text, watcom::VectorBase* arguments);
void __fastcall LobbyClient_CLobbyClient_SendGameStatus(lobby::LobbyClient* self, void* edx, const lobby::Group* game, const msvc6::String* a1, s3re::watcom::VectorBase* a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
void __fastcall LobbyClient_CLobbyClient_Forward_5cba60(lobby::LobbyClient* self, void* edx, std::uint32_t a0);
std::uint32_t __stdcall Lobby_CallCompare_5ddb60(const s3re::game::lobby::ServerData* a, const s3re::game::lobby::ServerData* b);

S3RE_HOOK(0x005dcc70, LobbyClient_CLobbyClient_GetPatchInfos, decltype(&LobbyClient_CLobbyClient_GetPatchInfos),
          Original_LobbyClient_CLobbyClient_GetPatchInfos, LobbyClient_CLobbyClient_GetPatchInfos);

// Purpose: asks the lobby's index servers for the patch infos of this
// game version (CheckFileVersion), and collects their answer on a later
// call; remembers the second argument.
std::uint32_t __fastcall LobbyClient_CLobbyClient_GetPatchInfos(lobby::LobbyClient* self, void* /*edx*/, D a0, D a1, D a2, watcom::VectorBase* files,
                                                                 watcom::VectorBase* versions, watcom::VectorBase* ids, std::uint32_t* dword) {
    self->loginArg = a1;
    return Session(self)->GetPatchInfos(a0, a1, a2, files, versions, ids, dword);
}

S3RE_HOOK(0x005dd380, LobbyClient_CLobbyClient_Logout, decltype(&LobbyClient_CLobbyClient_Logout), Original_LobbyClient_CLobbyClient_Logout,
          LobbyClient_CLobbyClient_Logout);

// Purpose: logs out of the lobby server.
std::uint32_t __fastcall LobbyClient_CLobbyClient_Logout(lobby::LobbyClient* self, void* /*edx*/) {
    const std::uint32_t result =
        (Session(self))->Logout();
    self->loggedIn = 0;
    return result;
}

S3RE_HOOK(0x005dd3a0, LobbyClient_CLobbyClient_IsLoggedIn, decltype(&LobbyClient_CLobbyClient_IsLoggedIn), Original_LobbyClient_CLobbyClient_IsLoggedIn,
          LobbyClient_CLobbyClient_IsLoggedIn);

// Purpose: whether the client is logged in to a lobby server.
std::uint32_t __fastcall LobbyClient_CLobbyClient_IsLoggedIn(lobby::LobbyClient* self, void* /*edx*/) {
    return self->loggedIn;  // AL; callers test AL only
}

S3RE_HOOK(0x005dd3b0, LobbyClient_CLobbyClient_GetOwnPlayer, decltype(&LobbyClient_CLobbyClient_GetOwnPlayer), Original_LobbyClient_CLobbyClient_GetOwnPlayer,
          LobbyClient_CLobbyClient_GetOwnPlayer);

// Purpose: a copy of the own player's record (an empty one when there is none).
s3re::game::lobby::Player* __fastcall LobbyClient_CLobbyClient_GetOwnPlayer(lobby::LobbyClient* self, void* /*edx*/, s3re::game::lobby::Player* result) {
    (Session(self))
        ->GetOwnPlayer(result);
    return result;
}

S3RE_HOOK(0x005dd4c0, LobbyClient_CLobbyClient_TakeChatMessages, decltype(&LobbyClient_CLobbyClient_TakeChatMessages),
          Original_LobbyClient_CLobbyClient_TakeChatMessages, LobbyClient_CLobbyClient_TakeChatMessages);

// Purpose: the chat messages received since the last call.
s3re::game::lobby::ChatMessageVector* __fastcall LobbyClient_CLobbyClient_TakeChatMessages(lobby::LobbyClient* self, void* /*edx*/, lobby::ChatMessageVector* result) {
    (Session(self))->TakeChatMessages(result);
    return result;
}

S3RE_HOOK(0x005dd4e0, LobbyClient_CLobbyClient_SendChatMessage, decltype(&LobbyClient_CLobbyClient_SendChatMessage),
          Original_LobbyClient_CLobbyClient_SendChatMessage, LobbyClient_CLobbyClient_SendChatMessage);

// Purpose: sends a chat message to the players of a group.
std::uint32_t __fastcall LobbyClient_CLobbyClient_SendChatMessage(lobby::LobbyClient* self, void* /*edx*/, const lobby::Group* group, const String* text) {
    return S3RE_CALL(kSessionSendChatMessage, LobbyClient_CLobbySession_SendChatMessage)(
        Session(self), nullptr, group, text);
}

S3RE_HOOK(0x005dd500, LobbyClient_CLobbyClient_JoinGroup, decltype(&LobbyClient_CLobbyClient_JoinGroup), Original_LobbyClient_CLobbyClient_JoinGroup,
          LobbyClient_CLobbyClient_JoinGroup);

// Purpose: joins a group (a chat room or a game).
std::uint32_t __fastcall LobbyClient_CLobbyClient_JoinGroup(lobby::LobbyClient* self, void* /*edx*/, const lobby::Group* group, const String* password) {
    return (Session(self))
        ->JoinGroup(group, password);
}

S3RE_HOOK(0x005dd520, LobbyClient_CLobbyClient_LeaveGroup, decltype(&LobbyClient_CLobbyClient_LeaveGroup), Original_LobbyClient_CLobbyClient_LeaveGroup,
          LobbyClient_CLobbyClient_LeaveGroup);

// Purpose: leaves a group.
std::uint32_t __fastcall LobbyClient_CLobbyClient_LeaveGroup(lobby::LobbyClient* self, void* /*edx*/, const lobby::Group* group) {
    return (Session(self))->LeaveGroup(group);
}

S3RE_HOOK(0x005dd530, LobbyClient_CLobbyClient_TakeStatusMessage, decltype(&LobbyClient_CLobbyClient_TakeStatusMessage),
          Original_LobbyClient_CLobbyClient_TakeStatusMessage, LobbyClient_CLobbyClient_TakeStatusMessage);

// Purpose: takes the oldest status message of the session; a message that
// reports the end of the login logs out.
std::uint32_t __fastcall LobbyClient_CLobbyClient_TakeStatusMessage(lobby::LobbyClient* self, void* /*edx*/, s3re::game::lobby::StatusMessage* message) {
    std::uint32_t eax = (Session(self))->TakeStatusMessage(message);
    const auto taken = static_cast<std::uint8_t>(eax);
    if (taken != 0) {
        lobby::StatusMessage* const status = message;
        eax = status->GetKind();
        if (eax == kLogoutStatusKind) {
            eax = status->GetValue();
            if (eax != 0) {
                eax = self->Logout();
            }
        }
    }
    return (eax & 0xFFFFFF00u) | taken;  // AL: the session's result; the rest the last call's
}

S3RE_HOOK(0x005dd570, LobbyClient_CLobbyClient_CreateGameGroup, decltype(&LobbyClient_CLobbyClient_CreateGameGroup),
          Original_LobbyClient_CLobbyClient_CreateGameGroup, LobbyClient_CLobbyClient_CreateGameGroup);

// Purpose: creates a game (a group with a network address and settings).
std::uint32_t __fastcall LobbyClient_CLobbyClient_CreateGameGroup(lobby::LobbyClient* self, void* /*edx*/, const lobby::Group* parent, const String* name, const String* description, std::uint32_t flags, const String* password, std::uint32_t a5, const s3re::game::framework::Guid* guid, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10, std::uint32_t a11, const void* a12, std::uint32_t a13) {
    return (Session(self))
        ->CreateGameGroup(parent, name, description, flags, password, a5, guid, a7, a8, a9, a10, a11, a12, a13);
}

S3RE_HOOK(0x005dd5d0, LobbyClient_CLobbyClient_UpdateGroup,decltype(&LobbyClient_CLobbyClient_UpdateGroup), Original_LobbyClient_CLobbyClient_UpdateGroup,
          LobbyClient_CLobbyClient_UpdateGroup);

// Purpose: changes a group's settings.
void __fastcall LobbyClient_CLobbyClient_UpdateGroup(lobby::LobbyClient* self, void* /*edx*/, const lobby::Group* group, std::uint32_t changes, const String* a2, const String* a3, const String* a4, std::uint32_t flags, std::uint32_t a6, const lobby::GroupRecord* info, const void* data, std::uint32_t size) {
    (Session(self))->UpdateGroup(group, changes, a2, a3, a4, flags, a6, info, data, size);
}

S3RE_HOOK(0x005dd610, LobbyClient_CLobbyClient_CreateGroup,decltype(&LobbyClient_CLobbyClient_CreateGroup), Original_LobbyClient_CLobbyClient_CreateGroup,
          LobbyClient_CLobbyClient_CreateGroup);

// Purpose: creates a group (a chat room).
void __fastcall LobbyClient_CLobbyClient_CreateGroup(lobby::LobbyClient* self, void* /*edx*/, const lobby::Group* group, const lobby::Group* parent) {
    Session(self)->CreateGroup(group, parent);
}

S3RE_HOOK(0x005dd630, LobbyClient_CLobbyClient_RemoveGroup,decltype(&LobbyClient_CLobbyClient_RemoveGroup), Original_LobbyClient_CLobbyClient_RemoveGroup,
          LobbyClient_CLobbyClient_RemoveGroup);

// Purpose: removes a group.
void __fastcall LobbyClient_CLobbyClient_RemoveGroup(lobby::LobbyClient* self, void* /*edx*/, const lobby::Group* group, const lobby::Group* parent) {
    (Session(self))
        ->RemoveGroup(group, parent);
}

S3RE_HOOK(0x005dd650, LobbyClient_CLobbyClient_OpenPrivateChat,decltype(&LobbyClient_CLobbyClient_OpenPrivateChat),
          Original_LobbyClient_CLobbyClient_OpenPrivateChat, LobbyClient_CLobbyClient_OpenPrivateChat);

// Purpose: opens a private chat with a player.
void __fastcall LobbyClient_CLobbyClient_OpenPrivateChat(lobby::LobbyClient* self, void* /*edx*/, const s3re::game::lobby::Group* a0, const s3re::game::lobby::Player* a1, D a2) {
    S3RE_CALL(kSessionOpenPrivateChat, LobbyClient_CLobbySession_OpenPrivateChat)(
        Session(self), nullptr, a0, a1, a2);
}

S3RE_HOOK(0x005dd670, LobbyClient_CLobbyClient_AnswerPrivateChat, decltype(&LobbyClient_CLobbyClient_AnswerPrivateChat),
          Original_LobbyClient_CLobbyClient_AnswerPrivateChat, LobbyClient_CLobbyClient_AnswerPrivateChat);

// Purpose: answers another player's private chat request.
std::uint32_t __fastcall LobbyClient_CLobbyClient_AnswerPrivateChat(lobby::LobbyClient* self, void* /*edx*/, const s3re::game::lobby::PrivateChat* a0, D a1) {
    return (Session(self))->AnswerPrivateChat(a0, a1);
}

S3RE_HOOK(0x005dd690, LobbyClient_CLobbyClient_GetPrivateChats, decltype(&LobbyClient_CLobbyClient_GetPrivateChats),
          Original_LobbyClient_CLobbyClient_GetPrivateChats, LobbyClient_CLobbyClient_GetPrivateChats);

// Purpose: a copy of the open private chats.
lobby::PrivateChatVector* __fastcall LobbyClient_CLobbyClient_GetPrivateChats(lobby::LobbyClient* self, void* /*edx*/, lobby::PrivateChatVector* result) {
    (Session(self))->GetPrivateChats(result);
    return result;
}

S3RE_HOOK(0x005dd6b0, LobbyClient_CLobbyClient_SendPrivateChatMessage,decltype(&LobbyClient_CLobbyClient_SendPrivateChatMessage),
          Original_LobbyClient_CLobbyClient_SendPrivateChatMessage, LobbyClient_CLobbyClient_SendPrivateChatMessage);

// Purpose: sends a message in a private chat.
void __fastcall LobbyClient_CLobbyClient_SendPrivateChatMessage(lobby::LobbyClient* self, void* /*edx*/, const s3re::game::lobby::PrivateChat* a0, const s3re::msvc6::String* a1) {
    (Session(self))->SendPrivateChatMessage(a0, a1);
}

S3RE_HOOK(0x005dd6d0, LobbyClient_CLobbyClient_ClosePrivateChat,decltype(&LobbyClient_CLobbyClient_ClosePrivateChat),
          Original_LobbyClient_CLobbyClient_ClosePrivateChat, LobbyClient_CLobbyClient_ClosePrivateChat);

// Purpose: closes a private chat.
void __fastcall LobbyClient_CLobbyClient_ClosePrivateChat(lobby::LobbyClient* self, void* /*edx*/, const s3re::game::lobby::PrivateChat* a0) {
    (Session(self))->ClosePrivateChat(a0);
}

S3RE_HOOK(0x005dd6e0, LobbyClient_CLobbyClient_GetTextMessage, decltype(&LobbyClient_CLobbyClient_GetTextMessage),
          Original_LobbyClient_CLobbyClient_GetTextMessage, LobbyClient_CLobbyClient_GetTextMessage);

// Purpose: asks the server for a text (probably the message of the day or
// a news text).
std::uint32_t __fastcall LobbyClient_CLobbyClient_GetTextMessage(lobby::LobbyClient* self, void* /*edx*/, std::uint32_t id, String* text, watcom::VectorBase* arguments) {
    return (Session(self))
        ->GetTextMessage(id, text, arguments);
}

S3RE_HOOK(0x005dd700, LobbyClient_CLobbyClient_SendGameStatus,decltype(&LobbyClient_CLobbyClient_SendGameStatus),
          Original_LobbyClient_CLobbyClient_SendGameStatus, LobbyClient_CLobbyClient_SendGameStatus);

// Purpose: reports a game's status (running, results) to the server.
void __fastcall LobbyClient_CLobbyClient_SendGameStatus(lobby::LobbyClient* self, void* /*edx*/, const lobby::Group* game, const msvc6::String* a1, s3re::watcom::VectorBase* a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5) {
    (Session(self))
        ->SendGameStatus(game, a1, a2, a3, a4, a5);
}

S3RE_HOOK(0x005dd730, LobbyClient_CLobbyClient_Forward_5cba60,decltype(&LobbyClient_CLobbyClient_Forward_5cba60),
          Original_LobbyClient_CLobbyClient_Forward_5cba60, LobbyClient_CLobbyClient_Forward_5cba60);

// Purpose: changes the connection timeout of the lobby server, in
// milliseconds (the lobby manager sets one or ten minutes).
void __fastcall LobbyClient_CLobbyClient_Forward_5cba60(lobby::LobbyClient* self, void* /*edx*/, std::uint32_t a0) {
    (Session(self))
        ->AdjustConnectionTimeout(a0);
}

using CallCompareFn = decltype(&Lobby_CallCompare_5ddb60);
S3RE_HOOK(0x005ddb60, Lobby_CallCompare_5ddb60, CallCompareFn, Original_Lobby_CallCompare_5ddb60,
          Lobby_CallCompare_5ddb60);

// Purpose: probably a Watcom container's comparison callback: a->0x5e1cb0(b)
// as a 0/1 value.
std::uint32_t __stdcall Lobby_CallCompare_5ddb60(const s3re::game::lobby::ServerData* a, const s3re::game::lobby::ServerData* b) {
    return S3RE_CALL(kLobbyCompare, Lobby_CServerData_Equal)(a, nullptr, b) & 0xFF;
}

}  // namespace s3re::game
