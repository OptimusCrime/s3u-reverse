// The CLobbySession handlers of incoming chat messages (Dirk\lobbyclient.cpp;
// r21-part3): OnChatMessage (0x005d0800, was vf15_sub48; Lobby::CLMMessage11)
// and OnChatMessage2 (0x005d1610, was vf16_sub48; Lobby::CLMChatMessage2),
// each (sender, message) ret 8 on the CLMMessageHandler base (+0x48). The
// two are the same code with other readers:
//   group id: GetDword4 0x5e22f0 / ReadMessageDword 0x5e9b60,
//   player id: GetDword8 0x5e2540 / ReadMessageDword4 0x5eb160,
//   text: GetTextC 0x5e2790 / CLMChatMessage2::GetText 0x5e2b50,
//   the group message's last field: 0 / ReadMessageDword8 0x5eb180,
//   ASSERT lines 1701.. / 1733.. (+0, +2, +13, +15, +16).
// Shared parts: lobby_session_handlers.h, lobby_group_search.h.
//
// - Locals: a CGroup (0x5da750), a CPlayer (0x5d9e20), a CPrivateChat
//   (0x5dc4e0), destroyed in reverse at the end (EAX is ~CGroup's).
// - A group message (group id non-zero):
//   - ASSERT(vJoinedGroups.contains (lpMsg->GetGroupId ())): the group
//     search with mode 0 (strings by _Tidy(false); the entry's host string
//     destroyed inline); both assertion strings by _Tidy(false) + two
//     temporaries; ThrowSyncError.
//   - The local CGroup assigned (0x5db590) the session's group (search mode
//     1; the first string by _Tidy(false), the second default-constructed;
//     the element at data + index * 0x11c, no index check), or a default
//     CGroup (a temporary) when not found.
//   - ASSERT(group.GetMember ().contains (lpMsg->GetPlayerId ())): a local
//     CPlayer_id (0x5d9ec0) of the player id looked up in the group's
//     players (GetVector9c 0x5db530, slot 3 mode 0; with players);
//     strings default-constructed + temporaries; ThrowSyncError.
//   - The local CPlayer assigned (0x5da500) the group's record of the
//     player (slot 3 mode 1 with a second CPlayer_id; data + index * 0x54)
//     or a default CPlayer (a temporary).
//   - The player's id (Folded_GetMember4) in the session's ignore list
//     (+0x170, slot 3 mode 0; with entries): DebugLog("LOBBY: Dropping
//     chatmessage from %i", player id). Otherwise the text read (result
//     string), a CChatMessage (0x5dc210) of (group id, player id, text,
//     last field) (read in the order text, last field, player, group)
//     handed to AddChatMessage (0x5cbd00), destroyed (0x5dc350), the text
//     destroyed inline.
// - A private message (group id 0):
//   - ASSERT(vPrivateChats.contains (lpMsg->GetPlayerId ())): a temporary
//     CPrivateChat (0x5dc5f0) of the player id looked up in the private
//     chats (+0x138, slot 3 mode 0); the file string default-constructed +
//     temporaries, the condition by string(text, -1); ThrowSyncError.
//   - The chat copied out (Find 0x5dfbe0 with a second temporary).
//   - ASSERT(chat.GetAddress () == lpFrom) (GetAddress 0x5dc770) and
//     ASSERT(chat.GetPlayer ().GetPlayerId () == lpMsg->GetPlayerId ())
//     (the partner, GetPartner 0x5dc760); strings by string(text, -1);
//     ThrowDataError.
//   - The text read, a CChatMessage of (the partner's id, player id, text,
//     1) (read in the order text, player, partner) to AddChatMessage; the
//     message and the text (~string) destroyed.
// Unwinding (EH maps 0x685240 / its twin): every local and temporary by
// stage, as the original's states.
//
// Known difference (uninitialized stack data): the assertion strings', the
// search strings' and the temporaries' allocator bytes are uninitialized
// frame bytes in the original, 0 in ours (as the other handlers).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_group_search.h"
#include "game/net/lobby_message_fields.h"
#include "game/net/lobby_session_handlers.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"
#include "game/net/lobby_group_access.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
lobby::PlayerVector* __fastcall LobbyClient_CGroup_GetPlayers(lobby::Group* self, void*);  // game/net/lobby_client_records.cpp
lobby::ChatMessage* __fastcall LobbyClient_CChatMessage_ConstructFull(
    s3re::game::lobby::ChatMessage* self, void*, std::uint32_t unk04, std::uint32_t unk08, const ::s3re::msvc6::String* text,
    std::uint32_t unk1c);  // game/net/lobby_chat_message.cpp
void __fastcall LobbyClient_CChatMessage_Destroy(s3re::game::lobby::ChatMessage* self, void*);  // game/net/lobby_chat_message.cpp
void __fastcall LobbyClient_CPrivateChat_Destroy(s3re::game::lobby::PrivateChat* self, void*);  // game/net/lobby_private_chat.cpp
s3re::game::lobby::Group* __fastcall LobbyClient_CGroup_Construct(s3re::game::lobby::Group* self, void*);   // game/net/lobby_group.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall PrivateChatVector_Find(::s3re::watcom::VectorBase* self, void*,
                                                const s3re::game::lobby::PrivateChat* value,
                                                s3re::game::lobby::PrivateChat* result);  // watcom/lobby_vector_members.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using namespace lobby_handlers;

S3RE_CODE_CONSTANT std::uintptr_t kGroupDefault = S3RE_CODE(0x005da750, LobbyClient_CGroup_Construct);         // LobbyClient::CGroup::CGroup
S3RE_CODE_CONSTANT std::uintptr_t kGroupAssign = S3RE_CODE(0x005db590, LobbyClient_CGroup_Assign);          // CGroup::operator=
constexpr std::uintptr_t kGroupPlayers = 0x005db530;         // CGroup::GetPlayers (its players)
constexpr std::uintptr_t kPlayerFromId = 0x005d9ec0;         // LobbyClient::CPlayer::CPlayer_id
S3RE_CODE_CONSTANT std::uintptr_t kPlayerAssign = S3RE_CODE(0x005da500, LobbyClient_CPlayer_Assign);         // CPlayer::operator=
constexpr std::uintptr_t kChatDefault = 0x005dc4e0;          // LobbyClient::CPrivateChat::CPrivateChat
constexpr std::uintptr_t kChatFromId = 0x005dc5f0;           // CPrivateChat(id)
S3RE_CODE_CONSTANT std::uintptr_t kChatDestroy = S3RE_CODE(0x005dc6f0, LobbyClient_CPrivateChat_Destroy);          // ~CPrivateChat
constexpr std::uintptr_t kChatFind = 0x005dfbe0;             // WCValSortedVector<CPrivateChat>::Find
constexpr std::uintptr_t kMessageConstruct = 0x005dc210;     // LobbyClient::CChatMessage::CChatMessage
S3RE_CODE_CONSTANT std::uintptr_t kMessageDestroy = S3RE_CODE(0x005dc350, LobbyClient_CChatMessage_Destroy);       // ~CChatMessage
constexpr std::uintptr_t kAddChatMessage = 0x005cbd00;       // CLobbySession::AddChatMessage
constexpr std::uint32_t kContainsMode = 0;  // slot 3: whether the value is there

struct ChatHandler {
    ReadMessageDwordFn readGroupId;
    ReadMessageDwordFn readPlayerId;
    ReadMessageTextFn readText;   // (result string)
    ReadMessageDwordFn readLast;  // the group message's last field (null: none, the constant 0)
    std::int32_t firstLine;    // the first ASSERT's line; the others follow at +2, +13, +15, +16
    bool swapIds = false;      // the wrong implementation of the tests
};

ChatHandler ChatMessageReaders() {
    return {S3RE_CALL(0x005e22f0, Lobby_CLMMessage11_GetDword4), S3RE_CALL(0x005e2540, Lobby_CLMMessage11_GetDword8),
            S3RE_CALL(0x005e2790, Lobby_CLMMessage11_GetTextC), nullptr, 1701};
}
ChatHandler ChatMessage2Readers() {
    return {S3RE_CALL(0x005e9b60, Lobby_ReadMessageDword), S3RE_CALL(0x005eb160, Lobby_ReadMessageDword4),
            S3RE_CALL(0x005e2b50, Lobby_CLMChatMessage2_GetText), S3RE_CALL(0x005eb180, Lobby_ReadMessageDword8), 1733};
}

constexpr GroupSearch kJoinedSearch{kTidyTemps, kTidyTemps, kContainsMode, true};
constexpr GroupSearch kCopySearch{kTidyTemps, kDefaultTemps, kFindGroupMode, false};

// Slot 3 of a Watcom vector (`mode`), when it has entries.
bool VectorFind(VectorBase* vector, const void* value, std::uint32_t mode, std::uint32_t* index) {
    if (vector->length == 0) {
        return false;
    }
    return vector->Find(value, mode, index) != 0;
}

void Assert(const StringRecipe& fileRecipe, const GameText& condition, const StringRecipe& conditionRecipe,
            ThrowFn thrower, std::int32_t line) {
    AssertFailed({texts::kLobbyClientSourceFile.c_str(), fileRecipe, condition.c_str(), conditionRecipe, thrower,
                  line});
}

// `target` = the element at `at` when found, else a default object (a
// temporary made by `makeDefault`, destroyed by `destroy`).
// *target = the record found (*at), or a default-constructed one (a CGroup
// or CPlayer: Construct, operator= (Assign), the destructor `destroy`).
template <class Record>
void AssignOrDefault(Cleanups& c, Record* target, bool found, const Record* at,
                     void(__fastcall* destroy)(Record*, void*)) {
    if (found) {
        target->Assign(at);
        return;
    }
    msvc6::ObjectBytes<Record> temporary{};
    temporary->Construct();
    c.Push(destroy, temporary.get());
    target->Assign(temporary.get());
    c.Pop();
    temporary->Destroy();
}

void OnGroupMessage(Cleanups& c, LobbySession* session, s3re::game::framework::CLMGeneric* message, const ChatHandler& h,
                    lobby::Group* group, lobby::Player* player) {
    const bool joined = SearchGroup(c, session, message, h.readGroupId, kJoinedSearch, [](bool, std::uint32_t) {});
    if (!joined) {
        Assert(kTidyTemps, texts::kJoinedGroupsContain, kTidyTemps, S3RE_CALL(kThrowSyncError, Lobby_ThrowSyncError), h.firstLine);
    }
    SearchGroup(c, session, message, h.readGroupId, kCopySearch, [&](bool hit, std::uint32_t index) {
        const lobby::Group* const at = hit ? &(*GroupsOf(session))[index] : nullptr;
        AssignOrDefault(c, group, hit, at, S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy));
    });

    // The sender must be a member of the group.
    msvc6::ObjectBytes<lobby::Player> key{};
    key->ConstructWithId(h.readPlayerId(message, nullptr));
    c.Push(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), key.get());
    std::uint32_t index = 0;
    const bool member = VectorFind(
        group->GetPlayers(),
        key.get(), kContainsMode, &index);
    c.Pop();
    key->Destroy();
    if (!member) {
        Assert(kDefaultTemps, texts::kGroupMemberContains, kDefaultTemps, S3RE_CALL(kThrowSyncError, Lobby_ThrowSyncError), h.firstLine + 2);
    }

    // The group's record of the sender.
    msvc6::ObjectBytes<lobby::Player> key2{};
    key2->ConstructWithId(h.readPlayerId(message, nullptr));
    c.Push(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), key2.get());
    auto* const players =
        group->GetPlayers();
    const bool hit = VectorFind(players, key2.get(), kFindGroupMode, &index);
    const lobby::Player* const at = hit ? &(*players)[index] : nullptr;
    AssignOrDefault(c, player, hit, at, S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy));
    c.Pop();
    key2->Destroy();

    std::uint32_t senderId = player->GetId();
    index = 0;
    if (VectorFind(&session->ignoredPlayers, &senderId, kContainsMode, &index)) {
        GameDebugLog(texts::kLogDroppingChat, h.readPlayerId(message, nullptr));
        return;
    }
    String text{};
    const String* const textRead = h.readText(message, nullptr, &text);
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &text);
    const std::uint32_t last = h.readLast != nullptr ? h.readLast(message, nullptr) : 0;
    std::uint32_t playerId = h.readPlayerId(message, nullptr);
    std::uint32_t groupId = h.readGroupId(message, nullptr);
    if (h.swapIds) {
        std::swap(playerId, groupId);
    }
    msvc6::ObjectBytes<lobby::ChatMessage> chatMessage{};
    lobby::ChatMessage* const made = S3RE_CALL(kMessageConstruct, LobbyClient_CChatMessage_ConstructFull)(
        chatMessage.get(), nullptr, groupId, playerId, textRead, last);
    c.Push(S3RE_CALL(kMessageDestroy, LobbyClient_CChatMessage_Destroy), chatMessage.get());
    session->AddChatMessage(made);
    c.Pop();
    chatMessage->Destroy();
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    text.Erase(0, Npos());
    c.Pop();
    text.Tidy(1);
}

void OnPrivateMessage(Cleanups& c, LobbySession* session, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message,
                      const ChatHandler& h, lobby::PrivateChat* chat) {
    VectorBase* const chats = &session->privateChats;
    msvc6::ObjectBytes<lobby::PrivateChat> key{};
    key->ConstructWithId(h.readPlayerId(message, nullptr));
    c.Push(S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy), key.get());
    std::uint32_t index = 0;
    const bool known = VectorFind(chats, key.get(), kContainsMode, &index);
    c.Pop();
    key->Destroy();
    if (!known) {
        Assert(kDefaultTemps, texts::kPrivateChatsContain, kFromChars, S3RE_CALL(kThrowSyncError, Lobby_ThrowSyncError), h.firstLine + 13);
    }
    key->ConstructWithId(h.readPlayerId(message, nullptr));
    c.Push(S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy), key.get());
    S3RE_CALL(kChatFind, watcom::PrivateChatVector_Find)(chats, nullptr, key.get(), chat);
    c.Pop();
    key->Destroy();
    if (*chat->GetAddress() != sender) {
        Assert(kFromChars, texts::kChatAddressIsSender, kFromChars, S3RE_CALL(kThrowDataError, Lobby_ThrowDataError), h.firstLine + 15);
    }
    const std::uint32_t partnerId = chat->GetPartner()->GetId();
    if (partnerId != h.readPlayerId(message, nullptr)) {
        Assert(kFromChars, texts::kChatPartnerIsSender, kFromChars, S3RE_CALL(kThrowDataError, Lobby_ThrowDataError), h.firstLine + 16);
    }
    String text{};
    const String* const textRead = h.readText(message, nullptr, &text);
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &text);
    std::uint32_t playerId = h.readPlayerId(message, nullptr);
    std::uint32_t partner = chat->GetPartner()->GetId();
    if (h.swapIds) {
        std::swap(playerId, partner);
    }
    msvc6::ObjectBytes<lobby::ChatMessage> chatMessage{};
    lobby::ChatMessage* const made = S3RE_CALL(kMessageConstruct, LobbyClient_CChatMessage_ConstructFull)(
        chatMessage.get(), nullptr, partner, playerId, textRead, 1);
    c.Push(S3RE_CALL(kMessageDestroy, LobbyClient_CChatMessage_Destroy), chatMessage.get());
    session->AddChatMessage(made);
    c.Pop();
    chatMessage->Destroy();
    c.Pop();
    text.Destroy();
}

void HandleChat(s3re::game::lobby::CLMMessageHandler* self, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message, const ChatHandler& h) {
    LobbySession* const session = self->Session();
    Cleanups c;
    msvc6::ObjectBytes<lobby::Group> group{};
    msvc6::ObjectBytes<lobby::Player> player{};
    msvc6::ObjectBytes<lobby::PrivateChat> chat{};
    Guarded(c, [&] {
        group->Construct();
        c.Push(S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy), group.get());
        player->Construct();
        c.Push(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), player.get());
        chat->Construct();
        c.Push(S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy), chat.get());
        if (h.readGroupId(message, nullptr) != 0) {
            OnGroupMessage(c, session, message, h, group.get(), player.get());
        } else {
            OnPrivateMessage(c, session, sender, message, h, chat.get());
        }
        c.Pop();
        chat->Destroy();
        c.Pop();
        player->Destroy();
        c.Pop();
        group->Destroy();
    });
}

}  // namespace

using HandlerFn = std::uint32_t(__fastcall*)(s3re::game::lobby::CLMMessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message);

void __fastcall LobbyClient_CLobbySession_OnChatMessage(s3re::game::lobby::CLMMessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender,
                                                                 s3re::game::framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnChatMessage2(s3re::game::lobby::CLMMessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender,
                                                                  s3re::game::framework::CLMGeneric* message);

S3RE_HOOK(0x005d0800, LobbyClient_CLobbySession_OnChatMessage, decltype(&LobbyClient_CLobbySession_OnChatMessage), Original_LobbyClient_CLobbySession_OnChatMessage,
          LobbyClient_CLobbySession_OnChatMessage);
S3RE_HOOK(0x005d1610, LobbyClient_CLobbySession_OnChatMessage2, decltype(&LobbyClient_CLobbySession_OnChatMessage2),
          Original_LobbyClient_CLobbySession_OnChatMessage2, LobbyClient_CLobbySession_OnChatMessage2);

// Purpose: a chat message arrived from the lobby server, either to a group
// we joined or in a private chat: after checking it is consistent with the
// session's groups and private chats, it is added to the session's chat
// (unless the sender is on the ignore list).
void __fastcall LobbyClient_CLobbySession_OnChatMessage(s3re::game::lobby::CLMMessageHandler* self, void* /*edx*/, s3re::game::lobby::SocketAddress* sender,
                                                                 s3re::game::framework::CLMGeneric* message) {
    HandleChat(self, sender, message, ChatMessageReaders());
}

// Purpose: as OnChatMessage for the second chat message class (its group
// messages carry one more field).
void __fastcall LobbyClient_CLobbySession_OnChatMessage2(s3re::game::lobby::CLMMessageHandler* self, void* /*edx*/, s3re::game::lobby::SocketAddress* sender,
                                                                  s3re::game::framework::CLMGeneric* message) {
    HandleChat(self, sender, message, ChatMessage2Readers());
}

}  // namespace s3re::game
