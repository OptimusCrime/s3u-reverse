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
//   - ASSERT(chat.GetAddress () == lpFrom) (GetUnk178Address 0x5dc770) and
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
#include "game/net/lobby_handlers_test.h"
#include "game/net/lobby_session_handlers.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall LobbyClient_CPlayer_ConstructWithId(
    void* self, void*, std::uint32_t id);                                    // game/net/lobby_client_objects.cpp
std::uint32_t __fastcall LobbyClient_CGroup_GetVector9c(lobby::Group* self, void*);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Destroy(void* self, void*);     // game/net/lobby_player_records.cpp
std::uint32_t __fastcall Folded_GetMember4(void* self, void*);               // game/framework/folded_getters.cpp
std::uint32_t __fastcall LobbyClient_CChatMessage_ConstructFull(
    void* self, void*, std::uint32_t unk04, std::uint32_t unk08, const ::s3re::msvc6::String* text,
    std::uint32_t unk1c);  // game/net/lobby_chat_message.cpp
std::uint32_t __fastcall LobbyClient_CLobbySession_AddChatMessage(
    ::s3re::game::lobby::LobbySession* self, void*, std::uint32_t message);    // game/net/lobby_chat_log.cpp
std::uint32_t __fastcall LobbyClient_CChatMessage_Destroy(void* self, void*);  // game/net/lobby_chat_message.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_ConstructWithId(
    void* self, void*, std::uint32_t id);                                      // game/net/lobby_private_chat.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_Destroy(void* self, void*);  // game/net/lobby_private_chat.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_GetUnk178Address(lobby::PrivateChat* self,
                                                                   void*);  // game/net/lobby_client_records.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_GetPartner(lobby::PrivateChat* self,
                                                             void*);        // game/net/lobby_client_records.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Construct(void* self, void*);   // game/net/lobby_group.cpp
std::uint32_t __fastcall LobbyClient_CPlayer_Construct(void* self, void*);  // game/net/lobby_client_objects.cpp
std::uint32_t __fastcall LobbyClient_CPrivateChat_Construct(void* self, void*);  // game/net/lobby_private_chat.cpp
std::uint32_t __fastcall LobbyClient_CGroup_Destroy(void* self, void*);          // game/net/lobby_group.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall PrivateChatVector_Find(::s3re::watcom::VectorBase* self, void*, std::uint32_t value,
                                                std::uint32_t result);  // watcom/lobby_vector_members.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using namespace lobby_handlers;

S3RE_CODE_CONSTANT std::uintptr_t kGroupDefault = S3RE_CODE(0x005da750, LobbyClient_CGroup_Construct);         // LobbyClient::CGroup::CGroup
S3RE_CODE_CONSTANT std::uintptr_t kGroupAssign = S3RE_CODE(0x005db590, LobbyClient_CGroup_Assign);          // CGroup::operator=
constexpr std::uintptr_t kGroupPlayers = 0x005db530;         // CGroup::GetVector9c (its players)
constexpr std::uintptr_t kPlayerFromId = 0x005d9ec0;         // LobbyClient::CPlayer::CPlayer_id
S3RE_CODE_CONSTANT std::uintptr_t kPlayerAssign = S3RE_CODE(0x005da500, LobbyClient_CPlayer_Assign);         // CPlayer::operator=
constexpr std::uintptr_t kChatDefault = 0x005dc4e0;          // LobbyClient::CPrivateChat::CPrivateChat
constexpr std::uintptr_t kChatFromId = 0x005dc5f0;           // CPrivateChat(id)
S3RE_CODE_CONSTANT std::uintptr_t kChatDestroy = S3RE_CODE(0x005dc6f0, LobbyClient_CPrivateChat_Destroy);          // ~CPrivateChat
constexpr std::uintptr_t kChatFind = 0x005dfbe0;             // WCValSortedVector<CPrivateChat>::Find
constexpr std::uintptr_t kChatAddress = 0x005dc770;          // CPrivateChat::GetUnk178Address
constexpr std::uintptr_t kChatPartner = 0x005dc760;          // CPrivateChat::GetPartner (+0x120)
constexpr std::uintptr_t kMessageConstruct = 0x005dc210;     // LobbyClient::CChatMessage::CChatMessage
S3RE_CODE_CONSTANT std::uintptr_t kMessageDestroy = S3RE_CODE(0x005dc350, LobbyClient_CChatMessage_Destroy);       // ~CChatMessage
constexpr std::uintptr_t kAddChatMessage = 0x005cbd00;       // CLobbySession::AddChatMessage
constexpr std::uintptr_t kGetMember4 = 0x00618250;           // Folded_GetMember4 (a player's id)
constexpr std::uint32_t kPlayerBytes = 0x54;
constexpr std::uint32_t kPrivateChatBytes = 0x17c;
constexpr std::uint32_t kChatMessageBytes = 0x20;
constexpr std::uint32_t kContainsMode = 0;  // slot 3: whether the value is there

struct ChatHandler {
    std::uintptr_t readGroupId;
    std::uintptr_t readPlayerId;
    std::uintptr_t readText;   // (result string)
    std::uintptr_t readLast;   // the group message's last field (0: none, the constant 0)
    std::int32_t firstLine;    // the first ASSERT's line; the others follow at +2, +13, +15, +16
    bool swapIds = false;      // the wrong implementation of the tests
};

S3RE_CODE_CONSTANT ChatHandler kChatMessage{S3RE_CODE(0x005e22f0, Lobby_CLMMessage11_GetDword4), S3RE_CODE(0x005e2540, Lobby_CLMMessage11_GetDword8), S3RE_CODE(0x005e2790, Lobby_CLMMessage11_GetTextC), 0, 1701};
S3RE_CODE_CONSTANT ChatHandler kChatMessage2{S3RE_CODE(0x005e9b60, Lobby_ReadMessageDword), S3RE_CODE(0x005eb160, Lobby_ReadMessageDword4), S3RE_CODE(0x005e2b50, Lobby_CLMChatMessage2_GetText), S3RE_CODE(0x005eb180, Lobby_ReadMessageDword8), 1733};

constexpr GroupSearch kJoinedSearch{kTidyTemps, kTidyTemps, kContainsMode, true};
constexpr GroupSearch kCopySearch{kTidyTemps, kDefaultTemps, kFindGroupMode, false};

// Slot 3 of a Watcom vector (`mode`), when it has entries.
bool VectorFind(VectorBase* vector, const void* value, std::uint32_t mode, std::uint32_t* index) {
    if (vector->length == 0) {
        return false;
    }
    const auto* const vtable = static_cast<const std::uintptr_t*>(Pointer(vector->vtable));
    return reinterpret_cast<FindFn>(vtable[kFindSlot])(vector, nullptr, value, mode, index) != 0;
}

void Assert(const StringRecipe& fileRecipe, const GameText& condition, const StringRecipe& conditionRecipe,
            std::uintptr_t thrower, std::int32_t line) {
    AssertFailed({texts::kLobbyClientSourceFile.c_str(), fileRecipe, condition.c_str(), conditionRecipe, thrower,
                  line});
}

// `target` = the element at `at` when found, else a default object (a
// temporary made by `makeDefault`, destroyed by `destroy`).
template <std::size_t Bytes>
void AssignOrDefault(Cleanups& c, std::uint8_t* target, bool found, std::uint32_t at, std::uintptr_t assign,
                     std::uintptr_t makeDefault, std::uintptr_t destroy) {
    if (found) {
        Call(assign, target, at);
        return;
    }
    std::uint8_t temporary[Bytes] = {};
    Call(makeDefault, temporary);
    c.Push(destroy, temporary);
    Call(assign, target, Address(temporary));
    c.Pop();
    Call(destroy, temporary);
}

void OnGroupMessage(Cleanups& c, LobbySession* session, std::uint32_t message, const ChatHandler& h,
                    std::uint8_t* group, std::uint8_t* player) {
    const bool joined = SearchGroup(c, session, message, h.readGroupId, kJoinedSearch, [](bool, std::uint32_t) {});
    if (!joined) {
        Assert(kTidyTemps, texts::kJoinedGroupsContain, kTidyTemps, kThrowSyncError, h.firstLine);
    }
    SearchGroup(c, session, message, h.readGroupId, kCopySearch, [&](bool hit, std::uint32_t index) {
        const std::uint32_t at = hit ? GroupsOf(session)->data + index * kGroupBytes : 0;
        AssignOrDefault<kGroupBytes>(c, group, hit, at, kGroupAssign, kGroupDefault, kGroupDestroy);
    });

    // The sender must be a member of the group.
    std::uint8_t key[kPlayerBytes] = {};
    Call(S3RE_CALL(kPlayerFromId, LobbyClient_CPlayer_ConstructWithId), key, Call(h.readPlayerId, message));
    c.Push(kPlayerDestroy, key);
    std::uint32_t index = 0;
    const bool member = VectorFind(
        static_cast<VectorBase*>(Pointer(Call(S3RE_CALL(kGroupPlayers, LobbyClient_CGroup_GetVector9c), group))),
        key, kContainsMode, &index);
    c.Pop();
    Call(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), key);
    if (!member) {
        Assert(kDefaultTemps, texts::kGroupMemberContains, kDefaultTemps, kThrowSyncError, h.firstLine + 2);
    }

    // The group's record of the sender.
    std::uint8_t key2[kPlayerBytes] = {};
    Call(S3RE_CALL(kPlayerFromId, LobbyClient_CPlayer_ConstructWithId), key2, Call(h.readPlayerId, message));
    c.Push(kPlayerDestroy, key2);
    auto* const players =
        static_cast<VectorBase*>(Pointer(Call(S3RE_CALL(kGroupPlayers, LobbyClient_CGroup_GetVector9c), group)));
    const bool hit = VectorFind(players, key2, kFindGroupMode, &index);
    const std::uint32_t at = hit ? players->data + index * kPlayerBytes : 0;
    AssignOrDefault<kPlayerBytes>(c, player, hit, at, kPlayerAssign, kPlayerDefault, kPlayerDestroy);
    c.Pop();
    Call(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), key2);

    std::uint32_t senderId = Call(S3RE_CALL(kGetMember4, Folded_GetMember4), player);
    index = 0;
    if (VectorFind(reinterpret_cast<VectorBase*>(session->ignoredPlayers), &senderId, kContainsMode, &index)) {
        GameDebugLog(texts::kLogDroppingChat, Call(h.readPlayerId, message));
        return;
    }
    String text{};
    const std::uint32_t textAddress = Call(h.readText, message, Address(&text));
    c.Push(kStringDestroy, &text);
    const std::uint32_t last = h.readLast != 0 ? Call(h.readLast, message) : 0;
    std::uint32_t playerId = Call(h.readPlayerId, message);
    std::uint32_t groupId = Call(h.readGroupId, message);
    if (h.swapIds) {
        std::swap(playerId, groupId);
    }
    std::uint8_t chatMessage[kChatMessageBytes] = {};
    const std::uint32_t made = Call(S3RE_CALL(kMessageConstruct, LobbyClient_CChatMessage_ConstructFull),
                                    chatMessage, groupId, playerId, textAddress, last);
    c.Push(kMessageDestroy, chatMessage);
    Call(S3RE_CALL(kAddChatMessage, LobbyClient_CLobbySession_AddChatMessage), session, made);
    c.Pop();
    Call(S3RE_CALL(kMessageDestroy, LobbyClient_CChatMessage_Destroy), chatMessage);
    c.Retarget(kStringTidyFree);
    Call(S3RE_CALL(kStringErase, msvc6::String_Erase), &text, 0, Npos());
    c.Pop();
    Call(S3RE_CALL(kStringTidy, msvc6::String_Tidy), &text, 1);
}

void OnPrivateMessage(Cleanups& c, LobbySession* session, std::uint32_t sender, std::uint32_t message,
                      const ChatHandler& h, std::uint8_t* chat) {
    VectorBase* const chats = reinterpret_cast<VectorBase*>(session->privateChats);
    std::uint8_t key[kPrivateChatBytes] = {};
    Call(S3RE_CALL(kChatFromId, LobbyClient_CPrivateChat_ConstructWithId), key, Call(h.readPlayerId, message));
    c.Push(kChatDestroy, key);
    std::uint32_t index = 0;
    const bool known = VectorFind(chats, key, kContainsMode, &index);
    c.Pop();
    Call(S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy), key);
    if (!known) {
        Assert(kDefaultTemps, texts::kPrivateChatsContain, kFromChars, kThrowSyncError, h.firstLine + 13);
    }
    Call(S3RE_CALL(kChatFromId, LobbyClient_CPrivateChat_ConstructWithId), key, Call(h.readPlayerId, message));
    c.Push(kChatDestroy, key);
    Call(S3RE_CALL(kChatFind, watcom::PrivateChatVector_Find), chats, Address(key), Address(chat));
    c.Pop();
    Call(S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy), key);
    if (*static_cast<const std::uint32_t*>(
            Pointer(Call(S3RE_CALL(kChatAddress, LobbyClient_CPrivateChat_GetUnk178Address), chat))) != sender) {
        Assert(kFromChars, texts::kChatAddressIsSender, kFromChars, kThrowDataError, h.firstLine + 15);
    }
    const std::uint32_t partnerId = Call(S3RE_CALL(kGetMember4, Folded_GetMember4),
                                         Call(S3RE_CALL(kChatPartner, LobbyClient_CPrivateChat_GetPartner), chat));
    if (partnerId != Call(h.readPlayerId, message)) {
        Assert(kFromChars, texts::kChatPartnerIsSender, kFromChars, kThrowDataError, h.firstLine + 16);
    }
    String text{};
    const std::uint32_t textAddress = Call(h.readText, message, Address(&text));
    c.Push(kStringDestroy, &text);
    std::uint32_t playerId = Call(h.readPlayerId, message);
    std::uint32_t partner = Call(S3RE_CALL(kGetMember4, Folded_GetMember4),
                                 Call(S3RE_CALL(kChatPartner, LobbyClient_CPrivateChat_GetPartner), chat));
    if (h.swapIds) {
        std::swap(playerId, partner);
    }
    std::uint8_t chatMessage[kChatMessageBytes] = {};
    const std::uint32_t made = Call(S3RE_CALL(kMessageConstruct, LobbyClient_CChatMessage_ConstructFull),
                                    chatMessage, partner, playerId, textAddress, 1);
    c.Push(kMessageDestroy, chatMessage);
    Call(S3RE_CALL(kAddChatMessage, LobbyClient_CLobbySession_AddChatMessage), session, made);
    c.Pop();
    Call(S3RE_CALL(kMessageDestroy, LobbyClient_CChatMessage_Destroy), chatMessage);
    c.Pop();
    Call(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &text);
}

std::uint32_t HandleChat(void* self, std::uint32_t sender, std::uint32_t message, const ChatHandler& h) {
    LobbySession* const session = SessionOf(self);
    Cleanups c;
    std::uint8_t group[kGroupBytes] = {};
    std::uint8_t player[kPlayerBytes] = {};
    std::uint8_t chat[kPrivateChatBytes] = {};
    std::uint32_t eax = 0;
    Guarded(c, [&] {
        Call(S3RE_CALL(kGroupDefault, LobbyClient_CGroup_Construct), group);
        c.Push(kGroupDestroy, group);
        Call(S3RE_CALL(kPlayerDefault, LobbyClient_CPlayer_Construct), player);
        c.Push(kPlayerDestroy, player);
        Call(S3RE_CALL(kChatDefault, LobbyClient_CPrivateChat_Construct), chat);
        c.Push(kChatDestroy, chat);
        if (Call(h.readGroupId, message) != 0) {
            OnGroupMessage(c, session, message, h, group, player);
        } else {
            OnPrivateMessage(c, session, sender, message, h, chat);
        }
        c.Pop();
        Call(S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy), chat);
        c.Pop();
        Call(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), player);
        c.Pop();
        eax = Call(S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy), group);
    });
    return eax;
}

}  // namespace

using HandlerFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t sender, std::uint32_t message);

std::uint32_t __fastcall LobbyClient_CLobbySession_OnChatMessage(void* self, void* edx, std::uint32_t sender,
                                                                 std::uint32_t message);
std::uint32_t __fastcall LobbyClient_CLobbySession_OnChatMessage2(void* self, void* edx, std::uint32_t sender,
                                                                  std::uint32_t message);

S3RE_HOOK(0x005d0800, LobbyClient_CLobbySession_OnChatMessage, HandlerFn, Original_LobbyClient_CLobbySession_OnChatMessage,
          LobbyClient_CLobbySession_OnChatMessage);
S3RE_HOOK(0x005d1610, LobbyClient_CLobbySession_OnChatMessage2, HandlerFn,
          Original_LobbyClient_CLobbySession_OnChatMessage2, LobbyClient_CLobbySession_OnChatMessage2);

// Purpose: a chat message arrived from the lobby server, either to a group
// we joined or in a private chat: after checking it is consistent with the
// session's groups and private chats, it is added to the session's chat
// (unless the sender is on the ignore list).
std::uint32_t __fastcall LobbyClient_CLobbySession_OnChatMessage(void* self, void* /*edx*/, std::uint32_t sender,
                                                                 std::uint32_t message) {
    return HandleChat(self, sender, message, kChatMessage);
}

// Purpose: as OnChatMessage for the second chat message class (its group
// messages carry one more field).
std::uint32_t __fastcall LobbyClient_CLobbySession_OnChatMessage2(void* self, void* /*edx*/, std::uint32_t sender,
                                                                  std::uint32_t message) {
    return HandleChat(self, sender, message, kChatMessage2);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the handler on a random session in the scene kit's scene (self =
// scene +0x48). The groups (+0x11c), the private chats (+0x138), the ignore
// list (+0x170) and the group's players (GetVector9c's stub returns a
// vector at kPlayersAt) use the kit's logging vtable (slot 3 finds 1 time
// in 2 and writes a random index). Stubs: the CGroup / CPlayer /
// CPrivateChat / CChatMessage / CGroupEntry members (CPlayer::operator=
// writes a small id, the private chats' Find writes the chat's address and
// partner id, often the expected ones), the message readers (small ids,
// the group id 0 half the time; texts as random strings over scene
// buffers), AddChatMessage, both throwers (always throw). The string
// members, GetUnk178Address, GetPartner and Folded_GetMember4 run for
// real. Any stub may throw (one throw per run). Compared: EAX, the
// exception, the stub calls, the DebugLog calls, the heap log and arena,
// the scene.
// ---------------------------------------------------------------------------

namespace {

using namespace lobby_handlers::testing;

constexpr std::size_t kPlayersAt = 0x2400;
std::uint32_t g_sender = 0;

std::uint32_t SmallId() { return test::scene::Current().rng.Below(3); }

void InstallStubs(test::CalleeStubs& stubs, const ChatHandler& h) {
    using A = const std::uint32_t*;
    auto plain = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Next32();
    };
    auto self = [](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        return Address(w) + s;
    };
    auto thrower = [](CGameData*, std::uint32_t, A) -> std::uint32_t {
        ++g_calls;
        ThrowGameException();
        return 0;
    };
    auto groupId = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return rng.Chance(1, 2) ? 0u : 1 + rng.Below(2);
    };
    auto id = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return SmallId();
    };
    auto text = [](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        PutRandomString(static_cast<msvc6::String*>(Pointer(a[0])), 0x3200);
        return a[0];
    };
    stubs.Install<1, kThrowDataErrorAddress>(thrower);
    stubs.Install<1, kThrowSyncErrorAddress>(thrower);
    stubs.Install<0, kGroupDefault>(self);
    stubs.Install<0, kGroupDestroy>(plain);
    stubs.Install<1, kGroupAssign>(self);
    stubs.Install<0, kGroupPlayers>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::SceneAt(kPlayersAt);
    });
    stubs.Install<0, kPlayerDefault>(self);
    stubs.Install<0, kPlayerDestroy>(plain);
    stubs.Install<1, kPlayerFromId>(self);
    stubs.Install<1, kPlayerAssign>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        static_cast<std::uint32_t*>(Pointer(Address(w) + s))[1] = SmallId();
        return Address(w) + s;
    });
    stubs.Install<0, kChatDefault>(self);
    stubs.Install<1, kChatFromId>(self);
    stubs.Install<0, kChatDestroy>(plain);
    stubs.Install<2, kChatFind>([](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        auto* const chat = static_cast<lobby::PrivateChat*>(Pointer(a[1]));
        chat->unk178 = rng.Chance(3, 4) ? g_sender : rng.Next32();
        chat->partner.id = SmallId();
        return rng.Next32();
    });
    stubs.Install<4, kMessageConstruct>(self);
    stubs.Install<0, kMessageDestroy>(plain);
    stubs.Install<1, kAddChatMessage>(plain);
    stubs.Install<0, kEntryConstruct>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        const std::uint32_t entry = Address(w) + s;
        PutRandomString(static_cast<msvc6::String*>(Pointer(entry + kEntryHostOffset)), 0x3100);
        return entry;
    });
    stubs.Install<0, kEntryDestroy>(plain);
    stubs.Install<8, kGroupConstruct>(self);
    if (h.readLast == 0) {
        stubs.Install<0, kChatMessage.readGroupId>(groupId);
        stubs.Install<0, kChatMessage.readPlayerId>(id);
        stubs.Install<1, kChatMessage.readText>(text);
    } else {
        stubs.Install<0, kChatMessage2.readGroupId>(groupId);
        stubs.Install<0, kChatMessage2.readPlayerId>(id);
        stubs.Install<1, kChatMessage2.readText>(text);
        stubs.Install<0, kChatMessage2.readLast>(plain);
    }
}

void PutVector(VectorBase* vector, test::Rng& rng, std::size_t dataAt) {
    vector->vtable = test::scene::ThisVtableAddress();
    vector->data = test::scene::SceneAt(dataAt);
    vector->length = rng.Chance(1, 5) ? 0 : 1 + rng.Below(4);
}

void Compare(test::Context& ctx, HandlerFn original, HandlerFn ours, const ChatHandler& h, int cases) {
    test::scene::ThisSlot(kFindSlot * 4, 3);
    test::scene::Current().thisResult = [](int, std::uint32_t, std::uint32_t* args) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        *static_cast<std::uint32_t*>(Pointer(args[2])) = rng.Below(4);
        return rng.Chance(2, 3) ? (rng.Next32() | 1) : 0u;
    };
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        rng.Fill(initial.data(), initial.size());
        auto* const session = reinterpret_cast<LobbySession*>(initial.data());
        PutVector(reinterpret_cast<VectorBase*>(session->groups11c), rng, 0x1000);
        PutVector(reinterpret_cast<VectorBase*>(session->privateChats), rng, 0x1800);
        PutVector(reinterpret_cast<VectorBase*>(session->ignoredPlayers), rng, 0x2000);
        PutVector(reinterpret_cast<VectorBase*>(initial.data() + kPlayersAt), rng, 0x2500);
        const std::uint32_t sender = rng.Next32();
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(60) : 0;
        auto run = [&](HandlerFn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            g_sender = sender;
            test::CalleeStubs stubs;
            InstallStubs(stubs, h);
            return test::scene::Run(initial.data(), options, [&] {
                test::ZeroStackBelow();
                return f(test::scene::ScenePtr(offsetof(LobbySession, vtable48)), nullptr, sender,
                         test::scene::SceneAt(kMessageAt));
            }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "chat handler", i)) {
            return;
        }
    }
}

// Wrong: the ids of the chat message in the other order.
std::uint32_t __fastcall WrongChatMessage2(void* self, void* /*edx*/, std::uint32_t sender, std::uint32_t message) {
    ChatHandler h = kChatMessage2;
    h.swapIds = true;
    return HandleChat(self, sender, message, h);
}

}  // namespace

S3RE_TEST(LobbyChatReceived_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CLobbySession_OnChatMessage, &LobbyClient_CLobbySession_OnChatMessage,
            kChatMessage, 4000);
    Compare(ctx, Original_LobbyClient_CLobbySession_OnChatMessage2, &LobbyClient_CLobbySession_OnChatMessage2,
            kChatMessage2, 4000);
}

S3RE_TEST(LobbyChatReceived_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CLobbySession_OnChatMessage2, &WrongChatMessage2, kChatMessage2, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
