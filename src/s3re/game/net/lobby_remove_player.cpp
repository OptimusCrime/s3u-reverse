// CLobbySession::OnRemovePlayerFromGroup (0x005d6af0, was vf28_sub48;
// Dirk\lobbyclient.cpp; r21-part3): (sender, message) ret 8 on the
// CLMMessageHandler base (+0x48), the handler of Lobby::CLMRemovePlayerFromGroup
// (GetDword4 0x5e7b60: the group's id, GetDword8 0x5e7db0: the player's id).
// Shared parts: lobby_session_handlers.h.
//
// - ASSERT(lpFrom == lpServer) (line 1978; both strings by _Tidy(false) +
//   two temporaries).
// - The group found inline (FindGroup); ASSERT(index != -1) (line 1981; both
//   strings default-constructed + two temporaries; ThrowSyncError).
// - A local CPlayer_id (0x5d9ec0) of the player id; CGroup::RemovePlayer
//   (0x5db7e0) on the group (base_index_check 0x44d600 (index)); the local
//   destroyed.
// - For i = 0 while i < the private chats' length (+0x138, re-read): the
//   group and the chat i (both through their base_index_check, 0x44d600 /
//   0x44db00; the block read after the check). When the chat's group
//   (+4, GetServiceProvider 0x5bac80) has the group's id (EqualField4
//   0x606ac0, AL) and the chat's partner (+0x120, GetPartner 0x5dc760; the
//   chat taken again) is a local CPlayer_id of the player id (read again),
//   DebugLog("LOB: PrivateChat partner left the group %i %i", GetDword4,
//   GetDword8; read in the order GetDword8, GetDword4) and the chat removed
//   (RemoveAt 0x5e0a30 at base_index_check (i); with no chats the error
//   hook 0x59f200 instead); i stays. Otherwise i + 1.
// - When the player is our own (Folded_GetMember4 0x618250 on +0x5c equals
//   GetDword8): the group removed (CGroup vector RemoveAt 0x5e0730 at
//   base_index_check (index); with no groups the error hook), then for
//   j = 0 while j < the chats' length: the group (index check on the old
//   index) and the chat j as above; a chat of the group is removed
//   (RemoveAtChecked 0x5dfce0 (j)), else j + 1.
// EAX: GetDword8's value when the player is not ours, else the final j.
// Unwinding (EH map 0x686398): the assertion strings and the search's
// objects by stage (as lobby_session_handlers.h's helpers), each local
// CPlayer while it lives (states 0x20 / 0x21).
//
// Known difference (uninitialized stack data): the assertion strings', the
// search strings' and the temporaries' allocator bytes are uninitialized
// frame bytes in the original, 0 in ours (as the other handlers).

#include "game/framework/running_session.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/netsession_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_session_handlers.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "watcom/error_hook.h"
#include "watcom/vector_base.h"
#include "game/net/lobby_group_access.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The functions called here.
namespace s3re::game {
void __cdecl NoOp();  // 0x59f200
std::uint32_t __fastcall Lobby_CLMRemovePlayerFromGroup_GetDword4(s3re::game::framework::CLMGeneric* self, void*);  // 0x5e7b60
std::uint32_t __fastcall Lobby_CLMRemovePlayerFromGroup_GetDword8(s3re::game::framework::CLMGeneric* self, void*);  // 0x5e7db0
}  // namespace s3re::game

namespace s3re::watcom {
std::uint32_t __fastcall LobbyPrivateChatVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                         std::uint32_t index);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall PrivateChatVector_RemoveAt(::s3re::watcom::VectorBase* self, void*,
                                                    std::uint32_t index);  // watcom/lobby_vector_members.cpp
std::uint32_t __fastcall GroupVector_RemoveAt(::s3re::watcom::VectorBase* self, void*,
                                              std::uint32_t index);  // watcom/lobby_vector_members.cpp
std::uint32_t __fastcall LobbyGroupVector_FixIndex(::s3re::watcom::VectorBase* self, void*,
                                                   std::uint32_t index);  // watcom/lobby_record_vectors.cpp
std::uint32_t __fastcall PrivateChatVector_RemoveAtChecked(
    ::s3re::watcom::VectorBase* self, void*, std::uint32_t index);  // watcom/lobby_vector_members.cpp
}  // namespace s3re::watcom
namespace s3re::game {
}  // namespace s3re::game

namespace s3re::game {

namespace {

using namespace lobby_handlers;

S3RE_CODE_CONSTANT std::uintptr_t kReadGroupId = S3RE_CODE(0x005e7b60, Lobby_CLMRemovePlayerFromGroup_GetDword4);   // CLMRemovePlayerFromGroup::GetDword4
S3RE_CODE_CONSTANT std::uintptr_t kReadPlayerId = S3RE_CODE(0x005e7db0, Lobby_CLMRemovePlayerFromGroup_GetDword8);  // CLMRemovePlayerFromGroup::GetDword8
constexpr std::uintptr_t kPlayerFromId = 0x005d9ec0;  // LobbyClient::CPlayer::CPlayer_id
constexpr std::uintptr_t kGroupRemovePlayer = 0x005db7e0;    // LobbyClient::CGroup::RemovePlayer
constexpr std::uintptr_t kChatIndexCheck = 0x0044db00;       // WCValOrderedVector<CPrivateChat>::base_index_check
constexpr std::uintptr_t kEqualId = 0x00606ac0;              // Lobby::EqualField4 (AL)
constexpr std::uintptr_t kChatRemoveAt = 0x005e0a30;         // WCValOrderedVector<CPrivateChat>::RemoveAt
constexpr std::uintptr_t kChatRemoveAtChecked = 0x005dfce0;  // WCValOrderedVector<CPrivateChat>::RemoveAtChecked
constexpr std::uintptr_t kGroupRemoveAt = 0x005e0730;        // WCValOrderedVector<CGroup>::RemoveAt
constexpr std::uint32_t kPrivateChatBytes = 0x17c;
constexpr std::int32_t kFromServerLine = 1978;
constexpr std::int32_t kIndexFoundLine = 1981;

lobby::PrivateChatVector* ChatsOf(LobbySession* session) { return &session->privateChats; }

// The chat `i` after the vector's index check (0x44db00).
lobby::PrivateChat* ChatAt(lobby::PrivateChatVector* chats, std::uint32_t i) {
    const std::uint32_t at = S3RE_CALL(kChatIndexCheck, watcom::LobbyPrivateChatVector_FixIndex)(chats, nullptr, i);
    return &(*chats)[at];
}

bool ChatOfGroup(LobbySession* session, lobby::PrivateChatVector* chats, std::uint32_t index, std::uint32_t i) {
    lobby::Group* const group = GroupAt(session, index);
    lobby::PrivateChat* const chat = ChatAt(chats, i);
    return (S3RE_CALL(kEqualId, LobbyClient_CGroup_IsSame)(chat->GetGroup(), nullptr, group) & 0xff) != 0;
}

struct Options {
    bool swapLogArguments = false;  // the wrong implementation of the tests
};

// The private chats of the group whose partner is the removed player are
// closed.
void ClosePartnerChats(Cleanups& c, LobbySession* session, s3re::game::framework::CLMGeneric* message, std::uint32_t index,
                       const Options& options) {
    lobby::PrivateChatVector* const chats = ChatsOf(session);
    msvc6::ObjectBytes<lobby::Player> partner{};
    std::uint32_t i = 0;
    while (i < chats->length) {
        if (ChatOfGroup(session, chats, index, i)) {
            partner->ConstructWithId(
                S3RE_CALL(kReadPlayerId, Lobby_CLMRemovePlayerFromGroup_GetDword8)(message, nullptr));
            c.Push(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), partner.get());
            lobby::PrivateChat* const chat = ChatAt(chats, i);
            const bool samePlayer =
                (S3RE_CALL(kEqualId, LobbyClient_CPlayer_IsSame)(chat->GetPartner(), nullptr, partner.get()) & 0xff) !=
                0;
            c.Pop();
            partner->Destroy();
            if (samePlayer) {
                const std::uint32_t playerId = S3RE_CALL(kReadPlayerId, Lobby_CLMRemovePlayerFromGroup_GetDword8)(message, nullptr);
                const std::uint32_t groupId = S3RE_CALL(kReadGroupId, Lobby_CLMRemovePlayerFromGroup_GetDword4)(message, nullptr);
                if (options.swapLogArguments) {
                    GameDebugLog(texts::kLogChatPartnerLeftGroup, playerId, groupId);
                } else {
                    GameDebugLog(texts::kLogChatPartnerLeftGroup, groupId, playerId);
                }
                if (chats->length == 0) {
                    watcom::ErrorHook(chats);
                } else {
                    S3RE_CALL(kChatRemoveAt, watcom::PrivateChatVector_RemoveAt)(chats, nullptr, S3RE_CALL(kChatIndexCheck, watcom::LobbyPrivateChatVector_FixIndex)(chats, nullptr, i));
                }
                continue;
            }
        }
        ++i;
    }
}

// We left the group ourselves: the group and all its private chats go.
std::uint32_t DropOwnGroup(LobbySession* session, std::uint32_t index) {
    VectorBase* const groups = GroupsOf(session);
    if (groups->length == 0) {
        watcom::ErrorHook(groups);
    } else {
        S3RE_CALL(kGroupRemoveAt, watcom::GroupVector_RemoveAt)(groups, nullptr, S3RE_CALL(kGroupIndexCheck, watcom::LobbyGroupVector_FixIndex)(groups, nullptr, index));
    }
    lobby::PrivateChatVector* const chats = ChatsOf(session);
    std::uint32_t j = 0;
    while (j < chats->length) {
        if (ChatOfGroup(session, chats, index, j)) {
            S3RE_CALL(kChatRemoveAtChecked, watcom::PrivateChatVector_RemoveAtChecked)(chats, nullptr, j);
        } else {
            ++j;
        }
    }
    return j;
}

void HandleRemovePlayer(s3re::game::lobby::CLMMessageHandler* self, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message, const Options& options) {
    LobbySession* const session = self->Session();
    Cleanups c;
    msvc6::ObjectBytes<lobby::Player> player{};
    Guarded(c, [&] {
        if (sender != session->server) {
            AssertFromServer(kTidyTemps, kFromServerLine);
        }
        const std::uint32_t index = FindGroup(c, session, message, S3RE_CALL(kReadGroupId, Lobby_CLMRemovePlayerFromGroup_GetDword4));
        if (index == kNotFound) {
            AssertFailed({texts::kLobbyClientSourceFile.c_str(), kDefaultTemps, texts::kIndexFound.c_str(),
                          kDefaultTemps, S3RE_CALL(kThrowSyncError, Lobby_ThrowSyncError), kIndexFoundLine});
        }
        lobby::Player* const made = player->ConstructWithId(
            S3RE_CALL(kReadPlayerId, Lobby_CLMRemovePlayerFromGroup_GetDword8)(message, nullptr));
        c.Push(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), player.get());
        GroupAt(session, index)->RemovePlayer(made);
        c.Pop();
        player->Destroy();
        ClosePartnerChats(c, session, message, index, options);
        const std::uint32_t ownId = session->ownPlayer->GetId();
        const std::uint32_t playerId = S3RE_CALL(kReadPlayerId, Lobby_CLMRemovePlayerFromGroup_GetDword8)(message, nullptr);
        if (playerId == ownId) {
            DropOwnGroup(session, index);
        }
    });
}

}  // namespace

using HandlerFn = std::uint32_t(__fastcall*)(s3re::game::lobby::CLMMessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message);

void __fastcall LobbyClient_CLobbySession_OnRemovePlayerFromGroup(s3re::game::lobby::CLMMessageHandler* self, void* edx,
                                                                           s3re::game::lobby::SocketAddress* sender,
                                                                           s3re::game::framework::CLMGeneric* message);

S3RE_HOOK(0x005d6af0, LobbyClient_CLobbySession_OnRemovePlayerFromGroup, decltype(&LobbyClient_CLobbySession_OnRemovePlayerFromGroup),
          Original_LobbyClient_CLobbySession_OnRemovePlayerFromGroup,
          LobbyClient_CLobbySession_OnRemovePlayerFromGroup);

// Purpose: the lobby server removed a player from a group: the session's
// copy of the group loses the player, private chats with that player in
// the group are closed, and when the player is us, the group and all its
// private chats are dropped.
void __fastcall LobbyClient_CLobbySession_OnRemovePlayerFromGroup(s3re::game::lobby::CLMMessageHandler* self, void* /*edx*/,
                                                                           s3re::game::lobby::SocketAddress* sender,
                                                                           s3re::game::framework::CLMGeneric* message) {
    HandleRemovePlayer(self, sender, message, Options{});
}

}  // namespace s3re::game
