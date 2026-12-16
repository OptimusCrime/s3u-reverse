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
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);              // game/framework/folded_getters.cpp
std::uint32_t __fastcall Lobby_CServerData_Equal(const void* self, void*,
                                                 const void* other);  // game/net/lobby_address_compare.cpp
void LobbyClient_CLobbySession_SendChatMessage();  // game/net/lobby_send_chat.cpp (naked)
void LobbyClient_CLobbySession_OpenPrivateChat();  // game/net/lobby_open_private_chat.cpp (naked)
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

void* Session(void* self) {
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(static_cast<LobbyClient*>(self)->session));
}

template <std::uintptr_t Member, typename... Args>
std::uint32_t CallSession(void* self, Args... args) {
    return reinterpret_cast<ThisFn<sizeof...(Args)>>(Member)(Session(self), nullptr, args...);
}

std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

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

std::uint32_t __fastcall LobbyClient_CLobbyClient_GetPatchInfos(lobby::LobbyClient* self, void* edx, D a0, D a1, D a2, D a3, D a4,
                                                                 D a5, D a6);
std::uint32_t __fastcall LobbyClient_CLobbyClient_Logout(lobby::LobbyClient* self, void* edx);
std::uint32_t __fastcall LobbyClient_CLobbyClient_IsLoggedIn(lobby::LobbyClient* self, void* edx);
s3re::game::lobby::Player* __fastcall LobbyClient_CLobbyClient_GetOwnPlayer(lobby::LobbyClient* self, void* edx, s3re::game::lobby::Player* result);
s3re::game::lobby::ChatMessageVector* __fastcall LobbyClient_CLobbyClient_TakeChatMessages(lobby::LobbyClient* self, void* edx, lobby::ChatMessageVector* result);
std::uint32_t __fastcall LobbyClient_CLobbyClient_SendChatMessage(lobby::LobbyClient* self, void* edx, const lobby::Group* group, const String* text);
std::uint32_t __fastcall LobbyClient_CLobbyClient_JoinGroup(lobby::LobbyClient* self, void* edx, const lobby::Group* group, const String* password);
std::uint32_t __fastcall LobbyClient_CLobbyClient_LeaveGroup(lobby::LobbyClient* self, void* edx, const lobby::Group* group);
std::uint32_t __fastcall LobbyClient_CLobbyClient_TakeStatusMessage(lobby::LobbyClient* self, void* edx, s3re::game::lobby::StatusMessage* message);
std::uint32_t __fastcall LobbyClient_CLobbyClient_CreateGameGroup(lobby::LobbyClient* self, void* edx, const lobby::Group* parent, const String* name, const String* description, std::uint32_t flags, const String* password, std::uint32_t a5, std::uint32_t guid, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10, std::uint32_t a11, std::uint32_t a12, std::uint32_t a13);
std::uint32_t __fastcall LobbyClient_CLobbyClient_UpdateGroup(lobby::LobbyClient* self, void* edx, const lobby::Group* group, std::uint32_t changes, const String* a2, const String* a3, const String* a4, std::uint32_t flags, std::uint32_t a6, const lobby::GroupRecord* info, std::uint32_t data, std::uint32_t size);
std::uint32_t __fastcall LobbyClient_CLobbyClient_CreateGroup(lobby::LobbyClient* self, void* edx, const lobby::Group* group, const lobby::Group* parent);
std::uint32_t __fastcall LobbyClient_CLobbyClient_RemoveGroup(lobby::LobbyClient* self, void* edx, const lobby::Group* group, const lobby::Group* parent);
std::uint32_t __fastcall LobbyClient_CLobbyClient_OpenPrivateChat(lobby::LobbyClient* self, void* edx, D a0, D a1, D a2);
std::uint32_t __fastcall LobbyClient_CLobbyClient_AnswerPrivateChat(lobby::LobbyClient* self, void* edx, D a0, D a1);
std::uint32_t __fastcall LobbyClient_CLobbyClient_GetPrivateChats(lobby::LobbyClient* self, void* edx, D result);
std::uint32_t __fastcall LobbyClient_CLobbyClient_SendPrivateChatMessage(lobby::LobbyClient* self, void* edx, D a0, D a1);
std::uint32_t __fastcall LobbyClient_CLobbyClient_ClosePrivateChat(lobby::LobbyClient* self, void* edx, D a0);
std::uint32_t __fastcall LobbyClient_CLobbyClient_GetTextMessage(lobby::LobbyClient* self, void* edx, std::uint32_t id, String* text, watcom::VectorBase* arguments);
std::uint32_t __fastcall LobbyClient_CLobbyClient_SendGameStatus(lobby::LobbyClient* self, void* edx, const lobby::Group* game, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5);
std::uint32_t __fastcall LobbyClient_CLobbyClient_Forward_5cba60(lobby::LobbyClient* self, void* edx, D a0);
std::uint32_t __stdcall Lobby_CallCompare_5ddb60(D a, D b);

using CallCompareFn = std::uint32_t(__stdcall*)(D a, D b);

S3RE_HOOK(0x005dcc70, LobbyClient_CLobbyClient_GetPatchInfos, decltype(&LobbyClient_CLobbyClient_GetPatchInfos),
          Original_LobbyClient_CLobbyClient_GetPatchInfos, LobbyClient_CLobbyClient_GetPatchInfos);

// Purpose: asks the lobby's index servers for the patch infos of this
// game version (CheckFileVersion), and collects their answer on a later
// call; remembers the second argument.
std::uint32_t __fastcall LobbyClient_CLobbyClient_GetPatchInfos(lobby::LobbyClient* self, void* /*edx*/, D a0, D a1, D a2, D a3, D a4,
                                                                 D a5, D a6) {
    reinterpret_cast<LobbyClient*>(self)->loginArg = a1;
    return reinterpret_cast<lobby::LobbySession*>(Session(self))->GetPatchInfos(a0, a1, a2, a3, a4, a5, a6);
}

S3RE_HOOK(0x005dd380, LobbyClient_CLobbyClient_Logout, decltype(&LobbyClient_CLobbyClient_Logout), Original_LobbyClient_CLobbyClient_Logout,
          LobbyClient_CLobbyClient_Logout);

// Purpose: logs out of the lobby server.
std::uint32_t __fastcall LobbyClient_CLobbyClient_Logout(lobby::LobbyClient* self, void* /*edx*/) {
    const std::uint32_t result =
        (reinterpret_cast<lobby::LobbySession*>(Session(self)))->Logout();
    reinterpret_cast<LobbyClient*>(self)->loggedIn = 0;
    return result;
}

S3RE_HOOK(0x005dd3a0, LobbyClient_CLobbyClient_IsLoggedIn, decltype(&LobbyClient_CLobbyClient_IsLoggedIn), Original_LobbyClient_CLobbyClient_IsLoggedIn,
          LobbyClient_CLobbyClient_IsLoggedIn);

// Purpose: whether the client is logged in to a lobby server.
std::uint32_t __fastcall LobbyClient_CLobbyClient_IsLoggedIn(lobby::LobbyClient* self, void* /*edx*/) {
    return reinterpret_cast<LobbyClient*>(self)->loggedIn;  // AL; callers test AL only
}

S3RE_HOOK(0x005dd3b0, LobbyClient_CLobbyClient_GetOwnPlayer, decltype(&LobbyClient_CLobbyClient_GetOwnPlayer), Original_LobbyClient_CLobbyClient_GetOwnPlayer,
          LobbyClient_CLobbyClient_GetOwnPlayer);

// Purpose: a copy of the own player's record (an empty one when there is none).
s3re::game::lobby::Player* __fastcall LobbyClient_CLobbyClient_GetOwnPlayer(lobby::LobbyClient* self, void* /*edx*/, s3re::game::lobby::Player* result) {
    (reinterpret_cast<lobby::LobbySession*>(Session(self)))
        ->GetOwnPlayer(result);
    return result;
}

S3RE_HOOK(0x005dd4c0, LobbyClient_CLobbyClient_TakeChatMessages, decltype(&LobbyClient_CLobbyClient_TakeChatMessages),
          Original_LobbyClient_CLobbyClient_TakeChatMessages, LobbyClient_CLobbyClient_TakeChatMessages);

// Purpose: the chat messages received since the last call.
s3re::game::lobby::ChatMessageVector* __fastcall LobbyClient_CLobbyClient_TakeChatMessages(lobby::LobbyClient* self, void* /*edx*/, lobby::ChatMessageVector* result) {
    (reinterpret_cast<lobby::LobbySession*>(Session(self)))->TakeChatMessages(lobby::detail::Word(result));
    return result;
}

S3RE_HOOK(0x005dd4e0, LobbyClient_CLobbyClient_SendChatMessage, decltype(&LobbyClient_CLobbyClient_SendChatMessage),
          Original_LobbyClient_CLobbyClient_SendChatMessage, LobbyClient_CLobbyClient_SendChatMessage);

// Purpose: sends a chat message to the players of a group.
std::uint32_t __fastcall LobbyClient_CLobbyClient_SendChatMessage(lobby::LobbyClient* self, void* /*edx*/, const lobby::Group* group, const String* text) {
    return S3RE_CALL_AS(kSessionSendChatMessage, LobbyClient_CLobbySession_SendChatMessage, ThisFn<2>)(
        Session(self), nullptr, lobby::detail::Word(group), lobby::detail::Word(text));
}

S3RE_HOOK(0x005dd500, LobbyClient_CLobbyClient_JoinGroup, decltype(&LobbyClient_CLobbyClient_JoinGroup), Original_LobbyClient_CLobbyClient_JoinGroup,
          LobbyClient_CLobbyClient_JoinGroup);

// Purpose: joins a group (a chat room or a game).
std::uint32_t __fastcall LobbyClient_CLobbyClient_JoinGroup(lobby::LobbyClient* self, void* /*edx*/, const lobby::Group* group, const String* password) {
    return (reinterpret_cast<lobby::LobbySession*>(Session(self)))
        ->JoinGroup(lobby::detail::Word(group), lobby::detail::Word(password));
}

S3RE_HOOK(0x005dd520, LobbyClient_CLobbyClient_LeaveGroup, decltype(&LobbyClient_CLobbyClient_LeaveGroup), Original_LobbyClient_CLobbyClient_LeaveGroup,
          LobbyClient_CLobbyClient_LeaveGroup);

// Purpose: leaves a group.
std::uint32_t __fastcall LobbyClient_CLobbyClient_LeaveGroup(lobby::LobbyClient* self, void* /*edx*/, const lobby::Group* group) {
    return (reinterpret_cast<lobby::LobbySession*>(Session(self)))->LeaveGroup(lobby::detail::Word(group));
}

S3RE_HOOK(0x005dd530, LobbyClient_CLobbyClient_TakeStatusMessage, decltype(&LobbyClient_CLobbyClient_TakeStatusMessage),
          Original_LobbyClient_CLobbyClient_TakeStatusMessage, LobbyClient_CLobbyClient_TakeStatusMessage);

// Purpose: takes the oldest status message of the session; a message that
// reports the end of the login logs out.
std::uint32_t __fastcall LobbyClient_CLobbyClient_TakeStatusMessage(lobby::LobbyClient* self, void* /*edx*/, s3re::game::lobby::StatusMessage* message) {
    std::uint32_t eax = (reinterpret_cast<lobby::LobbySession*>(Session(self)))->TakeStatusMessage(message);
    const auto taken = static_cast<std::uint8_t>(eax);
    if (taken != 0) {
        void* const status = reinterpret_cast<void*>(message);
        eax = (reinterpret_cast<DirkPlayer*>(status))->NetPlayer();
        if (eax == kLogoutStatusKind) {
            eax = static_cast<lobby::StatusMessage*>(status)->GetValue();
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
std::uint32_t __fastcall LobbyClient_CLobbyClient_CreateGameGroup(lobby::LobbyClient* self, void* /*edx*/, const lobby::Group* parent, const String* name, const String* description, std::uint32_t flags, const String* password, std::uint32_t a5, std::uint32_t guid, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9, std::uint32_t a10, std::uint32_t a11, std::uint32_t a12, std::uint32_t a13) {
    return (reinterpret_cast<lobby::LobbySession*>(Session(self)))
        ->CreateGameGroup(lobby::detail::Word(parent), lobby::detail::Word(name), lobby::detail::Word(description),
                          flags, lobby::detail::Word(password), a5, guid, a7, a8, a9, a10, a11, a12, a13);
}

S3RE_HOOK(0x005dd5d0, LobbyClient_CLobbyClient_UpdateGroup, decltype(&LobbyClient_CLobbyClient_UpdateGroup), Original_LobbyClient_CLobbyClient_UpdateGroup,
          LobbyClient_CLobbyClient_UpdateGroup);

// Purpose: changes a group's settings.
std::uint32_t __fastcall LobbyClient_CLobbyClient_UpdateGroup(lobby::LobbyClient* self, void* /*edx*/, const lobby::Group* group, std::uint32_t changes, const String* a2, const String* a3, const String* a4, std::uint32_t flags, std::uint32_t a6, const lobby::GroupRecord* info, std::uint32_t data, std::uint32_t size) {
    return (reinterpret_cast<lobby::LobbySession*>(Session(self)))
        ->UpdateGroup(lobby::detail::Word(group), changes, lobby::detail::Word(a2), lobby::detail::Word(a3),
                      lobby::detail::Word(a4), flags, a6, lobby::detail::Word(info), data, size);
}

S3RE_HOOK(0x005dd610, LobbyClient_CLobbyClient_CreateGroup, decltype(&LobbyClient_CLobbyClient_CreateGroup), Original_LobbyClient_CLobbyClient_CreateGroup,
          LobbyClient_CLobbyClient_CreateGroup);

// Purpose: creates a group (a chat room).
std::uint32_t __fastcall LobbyClient_CLobbyClient_CreateGroup(lobby::LobbyClient* self, void* /*edx*/, const lobby::Group* group, const lobby::Group* parent) {
    return reinterpret_cast<lobby::LobbySession*>(Session(self))
        ->CreateGroup(lobby::detail::Word(group), lobby::detail::Word(parent));
}

S3RE_HOOK(0x005dd630, LobbyClient_CLobbyClient_RemoveGroup, decltype(&LobbyClient_CLobbyClient_RemoveGroup), Original_LobbyClient_CLobbyClient_RemoveGroup,
          LobbyClient_CLobbyClient_RemoveGroup);

// Purpose: removes a group.
std::uint32_t __fastcall LobbyClient_CLobbyClient_RemoveGroup(lobby::LobbyClient* self, void* /*edx*/, const lobby::Group* group, const lobby::Group* parent) {
    return (reinterpret_cast<lobby::LobbySession*>(Session(self)))
        ->RemoveGroup(lobby::detail::Word(group), lobby::detail::Word(parent));
}

S3RE_HOOK(0x005dd650, LobbyClient_CLobbyClient_OpenPrivateChat, decltype(&LobbyClient_CLobbyClient_OpenPrivateChat),
          Original_LobbyClient_CLobbyClient_OpenPrivateChat, LobbyClient_CLobbyClient_OpenPrivateChat);

// Purpose: opens a private chat with a player.
std::uint32_t __fastcall LobbyClient_CLobbyClient_OpenPrivateChat(lobby::LobbyClient* self, void* /*edx*/, D a0, D a1, D a2) {
    return S3RE_CALL_AS(kSessionOpenPrivateChat, LobbyClient_CLobbySession_OpenPrivateChat, ThisFn<3>)(
        Session(self), nullptr, a0, a1, a2);
}

S3RE_HOOK(0x005dd670, LobbyClient_CLobbyClient_AnswerPrivateChat, decltype(&LobbyClient_CLobbyClient_AnswerPrivateChat),
          Original_LobbyClient_CLobbyClient_AnswerPrivateChat, LobbyClient_CLobbyClient_AnswerPrivateChat);

// Purpose: answers another player's private chat request.
std::uint32_t __fastcall LobbyClient_CLobbyClient_AnswerPrivateChat(lobby::LobbyClient* self, void* /*edx*/, D a0, D a1) {
    return (reinterpret_cast<lobby::LobbySession*>(Session(self)))->AnswerPrivateChat(a0, a1);
}

S3RE_HOOK(0x005dd690, LobbyClient_CLobbyClient_GetPrivateChats, decltype(&LobbyClient_CLobbyClient_GetPrivateChats),
          Original_LobbyClient_CLobbyClient_GetPrivateChats, LobbyClient_CLobbyClient_GetPrivateChats);

// Purpose: a copy of the open private chats.
std::uint32_t __fastcall LobbyClient_CLobbyClient_GetPrivateChats(lobby::LobbyClient* self, void* /*edx*/, D result) {
    (reinterpret_cast<lobby::LobbySession*>(Session(self)))->GetPrivateChats(result);
    return result;
}

S3RE_HOOK(0x005dd6b0, LobbyClient_CLobbyClient_SendPrivateChatMessage, decltype(&LobbyClient_CLobbyClient_SendPrivateChatMessage),
          Original_LobbyClient_CLobbyClient_SendPrivateChatMessage, LobbyClient_CLobbyClient_SendPrivateChatMessage);

// Purpose: sends a message in a private chat.
std::uint32_t __fastcall LobbyClient_CLobbyClient_SendPrivateChatMessage(lobby::LobbyClient* self, void* /*edx*/, D a0, D a1) {
    return (reinterpret_cast<lobby::LobbySession*>(Session(self)))->SendPrivateChatMessage(a0, a1);
}

S3RE_HOOK(0x005dd6d0, LobbyClient_CLobbyClient_ClosePrivateChat, decltype(&LobbyClient_CLobbyClient_ClosePrivateChat),
          Original_LobbyClient_CLobbyClient_ClosePrivateChat, LobbyClient_CLobbyClient_ClosePrivateChat);

// Purpose: closes a private chat.
std::uint32_t __fastcall LobbyClient_CLobbyClient_ClosePrivateChat(lobby::LobbyClient* self, void* /*edx*/, D a0) {
    return (reinterpret_cast<lobby::LobbySession*>(Session(self)))->ClosePrivateChat(a0);
}

S3RE_HOOK(0x005dd6e0, LobbyClient_CLobbyClient_GetTextMessage, decltype(&LobbyClient_CLobbyClient_GetTextMessage),
          Original_LobbyClient_CLobbyClient_GetTextMessage, LobbyClient_CLobbyClient_GetTextMessage);

// Purpose: asks the server for a text (probably the message of the day or
// a news text).
std::uint32_t __fastcall LobbyClient_CLobbyClient_GetTextMessage(lobby::LobbyClient* self, void* /*edx*/, std::uint32_t id, String* text, watcom::VectorBase* arguments) {
    return (reinterpret_cast<lobby::LobbySession*>(Session(self)))
        ->GetTextMessage(id, lobby::detail::Word(text), lobby::detail::Word(arguments));
}

S3RE_HOOK(0x005dd700, LobbyClient_CLobbyClient_SendGameStatus, decltype(&LobbyClient_CLobbyClient_SendGameStatus),
          Original_LobbyClient_CLobbyClient_SendGameStatus, LobbyClient_CLobbyClient_SendGameStatus);

// Purpose: reports a game's status (running, results) to the server.
std::uint32_t __fastcall LobbyClient_CLobbyClient_SendGameStatus(lobby::LobbyClient* self, void* /*edx*/, const lobby::Group* game, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5) {
    return (reinterpret_cast<lobby::LobbySession*>(Session(self)))
        ->SendGameStatus(lobby::detail::Word(game), a1, a2, a3, a4, a5);
}

S3RE_HOOK(0x005dd730, LobbyClient_CLobbyClient_Forward_5cba60, decltype(&LobbyClient_CLobbyClient_Forward_5cba60),
          Original_LobbyClient_CLobbyClient_Forward_5cba60, LobbyClient_CLobbyClient_Forward_5cba60);

// Purpose: passes a value to the session's protocol object (meaning
// unknown).
std::uint32_t __fastcall LobbyClient_CLobbyClient_Forward_5cba60(lobby::LobbyClient* self, void* /*edx*/, D a0) {
    return (reinterpret_cast<lobby::LobbySession*>(Session(self)))
        ->SendLocked(reinterpret_cast<s3re::game::framework::CLMMessageBlock*>(a0));
}

S3RE_HOOK(0x005ddb60, Lobby_CallCompare_5ddb60, CallCompareFn, Original_Lobby_CallCompare_5ddb60,
          Lobby_CallCompare_5ddb60);

// Purpose: probably a Watcom container's comparison callback: a->0x5e1cb0(b)
// as a 0/1 value.
std::uint32_t __stdcall Lobby_CallCompare_5ddb60(D a, D b) {
    void* const object = reinterpret_cast<void*>(static_cast<std::uintptr_t>(a));
    return S3RE_CALL(kLobbyCompare, Lobby_CServerData_Equal)(
               object, nullptr, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(b))) &
           0xFF;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyClientForwarders: each forwarder on a client (world + 0) whose
// session pointer is world + 0x400, with random arguments; the session
// member is a recording stub returning a random value (the 14-argument one
// a stub of our own). TakeStatusMessage: all four callees stubbed with
// results that reach every path. Compared: EAX (AL for IsLoggedIn and
// TakeStatusMessage), the calls (ECX relative to the world, arguments),
// the world bytes.

namespace {

constexpr std::uint32_t kWorldBytes = 0x1000;
constexpr std::uint32_t kSessionOffset = 0x400;
constexpr std::uint32_t kMessageOffset = 0x800;

std::uint32_t g_results[4];

struct Run {
    std::uint32_t eax = 0;
    std::vector<test::StubCall> calls;
    std::vector<std::uint8_t> world;
};

template <std::size_t N, std::size_t... I>
std::uint32_t CallWith(ThisFn<N> fn, void* self, const std::uint32_t* args, std::index_sequence<I...>) {
    return fn(self, nullptr, args[I]...);
}

void FillWorld(std::vector<std::uint8_t>& world, const std::vector<std::uint8_t>& start) {
    world = start;
    const std::uint32_t session = Word(world.data() + kSessionOffset);
    std::memcpy(world.data() + 4, &session, 4);
}

template <std::size_t N, std::uintptr_t Callee>
Run RunForwarder(ThisFn<N> fn, const std::vector<std::uint8_t>& start, const std::uint32_t* args) {
    Run run;
    FillWorld(run.world, start);
    test::CalleeStubs stubs;
    stubs.SetWorld(reinterpret_cast<CGameData*>(run.world.data()));
    stubs.Install<N, Callee>([](CGameData*, std::uint32_t, const std::uint32_t*) { return g_results[0]; });
    run.eax = CallWith<N>(fn, run.world.data(), args, std::make_index_sequence<N>{});
    run.calls = stubs.Take();
    return run;
}

bool Same(test::Context& ctx, const Run& a, const Run& b, std::uint32_t eaxMask, const char* name, int n) {
    bool same = S3RE_EXPECT_EQ(a.eax & eaxMask, b.eax & eaxMask);
    same &= S3RE_EXPECT(a.calls == b.calls);
    same &= S3RE_EXPECT_MEM_EQ(a.world.data() + 8, b.world.data() + 8, kWorldBytes - 8);
    if (!same) {
        ctx.Fail(__FILE__, __LINE__, "  %s case %d", name, n);
    }
    return same;
}

template <std::size_t N, std::uintptr_t Callee>
bool CompareForwarder(test::Context& ctx, const char* name, ThisFn<N> original, ThisFn<N> ours, int cases,
                      std::uint32_t eaxMask = ~0u) {
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        std::uint32_t args[N + 1];
        for (auto& arg : args) {
            arg = rng.Next32();
        }
        g_results[0] = rng.Next32();
        const Run a = RunForwarder<N, Callee>(original, start, args);
        const Run b = RunForwarder<N, Callee>(ours, start, args);
        if (!Same(ctx, a, b, eaxMask, name, n)) {
            return false;
        }
    }
    return true;
}

// The 14-argument session member (CalleeStubs takes at most 10).
std::vector<std::vector<std::uint32_t>> g_calls14;

std::uint32_t __fastcall Stub14(void* self, void*, D a0, D a1, D a2, D a3, D a4, D a5, D a6, D a7, D a8, D a9,
                                D a10, D a11, D a12, D a13) {
    g_calls14.push_back({Word(self), a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13});
    return g_results[0];
}

bool CompareCreateGameGroup(test::Context& ctx, ThisFn<14> original, ThisFn<14> ours, int cases) {
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        std::uint32_t args[14];
        for (auto& arg : args) {
            arg = rng.Next32();
        }
        g_results[0] = rng.Next32();
        Run runs[2];
        std::vector<std::vector<std::uint32_t>> calls[2];
        const ThisFn<14> fns[2] = {original, ours};
        for (int side = 0; side < 2; ++side) {
            FillWorld(runs[side].world, start);
            test::ScopedJump jump(kSessionCreateGameGroup, reinterpret_cast<const void*>(&Stub14));
            g_calls14.clear();
            runs[side].eax = CallWith<14>(fns[side], runs[side].world.data(), args, std::make_index_sequence<14>{});
            calls[side] = g_calls14;
            for (auto& call : calls[side]) {
                call[0] -= Word(runs[side].world.data());
            }
        }
        bool same = S3RE_EXPECT(calls[0] == calls[1]);
        same &= Same(ctx, runs[0], runs[1], ~0u, "CreateGameGroup", n);
        if (!same) {
            return false;
        }
    }
    return true;
}

Run RunTakeStatus(ThisFn<1> fn, const std::vector<std::uint8_t>& start) {
    Run run;
    FillWorld(run.world, start);
    test::CalleeStubs stubs;
    stubs.SetWorld(reinterpret_cast<CGameData*>(run.world.data()));
    stubs.Install<1, kSessionTakeStatusMessage>(
        [](CGameData*, std::uint32_t, const std::uint32_t*) { return g_results[0]; });
    stubs.Install<0, kStatusMessageKind>([](CGameData*, std::uint32_t, const std::uint32_t*) { return g_results[1]; });
    stubs.Install<0, kFoldedGetMember4>([](CGameData*, std::uint32_t, const std::uint32_t*) { return g_results[2]; });
    stubs.Install<0, kClientLogout>([](CGameData*, std::uint32_t, const std::uint32_t*) { return g_results[3]; });
    run.eax = fn(run.world.data(), nullptr, Word(run.world.data() + kMessageOffset));
    run.calls = stubs.Take();
    for (auto& call : run.calls) {
        if (call.callee == kSessionTakeStatusMessage) {
            call.args[0] -= Word(run.world.data());
        }
    }
    return run;
}

bool CompareTakeStatus(test::Context& ctx, ThisFn<1> original, ThisFn<1> ours, int cases) {
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        g_results[0] = rng.Next32() & (rng.Chance(1, 3) ? 0xFFFFFF00u : 0xFFFFFFFFu);
        g_results[1] = rng.Chance(1, 2) ? kLogoutStatusKind : rng.Below(10);
        g_results[2] = rng.Chance(1, 2) ? 0 : rng.Next32();
        g_results[3] = rng.Next32();
        const Run a = RunTakeStatus(original, start);
        const Run b = RunTakeStatus(ours, start);
        if (!Same(ctx, a, b, 0xFF, "TakeStatusMessage", n)) {
            return false;
        }
    }
    return true;
}

Run RunCallCompare(CallCompareFn fn, const std::vector<std::uint8_t>& start, std::uint32_t b) {
    Run run;
    run.world = start;
    test::CalleeStubs stubs;
    stubs.SetWorld(reinterpret_cast<CGameData*>(run.world.data()));
    stubs.Install<1, kLobbyCompare>([](CGameData*, std::uint32_t, const std::uint32_t*) { return g_results[0]; });
    run.eax = fn(Word(run.world.data() + 0x100), b);
    run.calls = stubs.Take();
    return run;
}

// Wrong: Logout clears the flag before the session call... and the wrong byte.
std::uint32_t __fastcall WrongLogout(void* self, void* /*edx*/) {
    reinterpret_cast<std::uint8_t*>(self)[0xb1] = 0;
    return CallSession<kSessionLogout>(self);
}

// Wrong: swaps two arguments.
std::uint32_t __fastcall WrongOpenPrivateChat(void* self, void* /*edx*/, D a0, D a1, D a2) {
    return CallSession<kSessionOpenPrivateChat>(self, a1, a0, a2);
}

#define S3RE_FORWARDER(N, callee, fn) \
    CompareForwarder<N, callee>(ctx, #fn, reinterpret_cast<ThisFn<N>>(Original_##fn), \
                                reinterpret_cast<ThisFn<N>>(&fn), kCases)

}  // namespace

S3RE_TEST(LobbyClientForwarders_MatchOriginal) {
    constexpr int kCases = 300;
    bool ok = S3RE_FORWARDER(7, kSessionGetPatchInfos, LobbyClient_CLobbyClient_GetPatchInfos) &&
              S3RE_FORWARDER(0, kSessionLogout, LobbyClient_CLobbyClient_Logout) &&
              S3RE_FORWARDER(1, kSessionGetOwnPlayer, LobbyClient_CLobbyClient_GetOwnPlayer) &&
              S3RE_FORWARDER(1, kSessionTakeChatMessages, LobbyClient_CLobbyClient_TakeChatMessages) &&
              S3RE_FORWARDER(2, kSessionSendChatMessage, LobbyClient_CLobbyClient_SendChatMessage) &&
              S3RE_FORWARDER(2, kSessionJoinGroup, LobbyClient_CLobbyClient_JoinGroup) &&
              S3RE_FORWARDER(1, kSessionLeaveGroup, LobbyClient_CLobbyClient_LeaveGroup) &&
              S3RE_FORWARDER(10, kSessionUpdateGroup, LobbyClient_CLobbyClient_UpdateGroup) &&
              S3RE_FORWARDER(2, kSessionCreateGroup, LobbyClient_CLobbyClient_CreateGroup) &&
              S3RE_FORWARDER(2, kSessionRemoveGroup, LobbyClient_CLobbyClient_RemoveGroup) &&
              S3RE_FORWARDER(3, kSessionOpenPrivateChat, LobbyClient_CLobbyClient_OpenPrivateChat) &&
              S3RE_FORWARDER(2, kSessionAnswerPrivateChat, LobbyClient_CLobbyClient_AnswerPrivateChat) &&
              S3RE_FORWARDER(1, kSessionGetPrivateChats, LobbyClient_CLobbyClient_GetPrivateChats) &&
              S3RE_FORWARDER(2, kSessionSendPrivateChatMessage, LobbyClient_CLobbyClient_SendPrivateChatMessage) &&
              S3RE_FORWARDER(1, kSessionClosePrivateChat, LobbyClient_CLobbyClient_ClosePrivateChat) &&
              S3RE_FORWARDER(3, kSessionGetTextMessage, LobbyClient_CLobbyClient_GetTextMessage) &&
              S3RE_FORWARDER(6, kSessionSendGameStatus, LobbyClient_CLobbyClient_SendGameStatus) &&
              S3RE_FORWARDER(1, kSession5cba60, LobbyClient_CLobbyClient_Forward_5cba60);
    // IsLoggedIn: no callee (a stub of an unused address keeps the shape).
    ok = ok && CompareForwarder<0, kSessionLogout>(ctx, "IsLoggedIn", reinterpret_cast<ThisFn<0>>(Original_LobbyClient_CLobbyClient_IsLoggedIn),
                                                   reinterpret_cast<ThisFn<0>>(&LobbyClient_CLobbyClient_IsLoggedIn), kCases, 0xFF);
    ok = ok && CompareCreateGameGroup(ctx, test::AnyFunction(Original_LobbyClient_CLobbyClient_CreateGameGroup),
                                      test::AnyFunction(&LobbyClient_CLobbyClient_CreateGameGroup), kCases);
    ok = ok && CompareTakeStatus(ctx, test::AnyFunction(Original_LobbyClient_CLobbyClient_TakeStatusMessage),
                                 test::AnyFunction(&LobbyClient_CLobbyClient_TakeStatusMessage), 2000);
    if (!ok) {
        return;
    }
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < kCases; ++n) {
        ctx.rng().Fill(start.data(), start.size());
        g_results[0] = ctx.rng().Next32();
        const std::uint32_t b = ctx.rng().Next32();
        const Run x = RunCallCompare(Original_Lobby_CallCompare_5ddb60, start, b);
        const Run y = RunCallCompare(&Lobby_CallCompare_5ddb60, start, b);
        if (!Same(ctx, x, y, ~0u, "CallCompare", n)) {
            return;
        }
    }
}

S3RE_TEST(LobbyClientForwarders_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareForwarder<0, kSessionLogout>(probe, "WrongLogout", reinterpret_cast<ThisFn<0>>(Original_LobbyClient_CLobbyClient_Logout),
                                            reinterpret_cast<ThisFn<0>>(&WrongLogout), 100);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        CompareForwarder<3, kSessionOpenPrivateChat>(probe, "WrongOpenPrivateChat",
                                                     reinterpret_cast<ThisFn<3>>(Original_LobbyClient_CLobbyClient_OpenPrivateChat),
                                                     reinterpret_cast<ThisFn<3>>(&WrongOpenPrivateChat), 100);
        S3RE_EXPECT(probe.failures() > 0);
    }
}

#undef S3RE_FORWARDER
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
