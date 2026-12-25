// CLobbySession::OnAddGroupToGroup (0x005d2790, was vf07_sub48) and
// OnAddGroupToGroup2 (0x005d3b50, was vf08_sub48) (Dirk\lobbyclient.cpp;
// r21-part3): (sender, message) ret 8 on the CLMMessageHandler base
// (+0x48), the handlers of Lobby::CLMAddGroupToGroup / CLMAddGroupToGroup2.
// The two are the same code except: the second's readers (GetGroup
// 0x5e4160, GetText2 0x5e3de0, GetText1 0x5e3cb0, GetValue 0x5e44c0,
// GetData 0x5e46e0); its group entry is used as read (unwound by
// ~CGroupEntry 0x450ae0), not copied; the file string of ASSERT(i < ...)
// is made by string(text, -1); the ASSERT lines start at 1855 (first:
// 1789; the others follow at +8, +24, +28, +37, +41). Below, the first.
// Its readers: ReadMessageDword 0x5e9b60 (the parent group's id),
// ReadMessageDword4 0x5eb160 (the group's id), ReadMessageDword8 0x5eb180
// (flags), GetGroup 0x5e3340 (a CGroupEntry, result object), GetText1
// 0x5e2e90 / GetText2 0x5e2fc0 (result strings), GetValue 0x5e3660,
// GetData 0x5e3880. Shared parts: lobby_session_handlers.h,
// lobby_group_search.h.
//
// - Locals: a CPlayer (0x5d9e20) and a CGroup (0x5da750), destroyed in
//   reverse at the end (EAX is ~CPlayer's).
// - From the server (sender == +0x58), with a parent group: the parent
//   found inline (mode 1; both strings by _Tidy(false); the entry's host
//   string destroyed inline); ASSERT(index != -1) (line 1789; both strings
//   by _Tidy(false)); the new group made (below, second argument 0) and
//   added to the parent (CGroup::AddVisibleGroup 0x5db880 on the element
//   at base_index_check (index)).
// - From the server, without a parent: ASSERT(! vJoinedGroups.contains
//   (lpMsg->GetGroupId ())) (inline search mode 0 by the group's id; line
//   1797, both strings default-constructed); the new group made (second
//   argument 1) and inserted into the groups (slot 3 mode 3 gives the
//   position, from 0, with groups; insertAt 0x4591f0); when flag 0x4000000
//   is set, a CLMGetImageList (0x5ebf50) of the group's id sent to the
//   server (SendMessage 0x606ff0 (+0x58, message, 0) on +0x54) and
//   destroyed (~CLMGeneric 0x602190); a status message (2, 0, group id)
//   appended to the status list (+0x18c, 0x5dfef0).
// - The new group: the message's CGroupEntry (GetGroup) copied
//   (0x5e3af0), the two texts read (GetText2, then GetText1), then
//   CGroup_full (group id, 0 / 1, text1, text2, flags, &entry copy,
//   GetData, GetValue) (read in the order GetValue, GetData, flags, id);
//   afterwards the group, the texts (inline) and both entries' host
//   strings (+0x14) destroyed.
// - From a player (a private chat request): ASSERT(lpMsg->GetGroupId ()
//   == 0) (line 1813, ThrowDataError); the parent group found (the common
//   inline search); ASSERT(index != -1) (line 1817, both strings
//   default-constructed); the local CGroup assigned that group (0x5db590);
//   the group's players (GetVector9c 0x5db530, re-read every time)
//   searched for the one whose address (CPlayer::GetAddress 0x5da4e0)
//   equals the sender (CSocketAddress::operator== 0x5ed220, AL); ASSERT(i
//   < group.GetMember ().entries ()) (line 1826); the local CPlayer
//   assigned that player (0x5da500); ASSERT(! vPrivateChats.contains
//   (player.GetPlayerId ())) (a temporary CPrivateChat(id) 0x5dc5f0,
//   contains 0x5dfba0; line 1830); CLobbyProtocol::AnswerPlayer (0x608c90)
//   to the sender on +0x54; a CPrivateChat (0x5dc570 (&group, &player,
//   sender, 0)) inserted at the end of the private chats (0x5df950); a
//   status message (3, 0, the player's id) appended.
// Unwinding (EH map 0x685760): every local and temporary by stage, as the
// original's states (the received entry by 0x455170, the copy by
// ~CGroupEntry 0x450ae0, the CLMGetImageList by 0x434680).
//
// Known difference (uninitialized stack data): the assertion strings', the
// search strings' and the temporaries' allocator bytes are uninitialized
// frame bytes in the original, 0 in ours (as the other handlers).

#include "game/net/protocol_layout.h"
#include "game/framework/framework_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/call.h"
#include "game/net/lobby_group_search.h"
#include "game/net/lobby_handlers_test.h"
#include "game/net/lobby_message_fields.h"
#include "game/net/lobby_session_handlers.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/virtual_class.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "test/stack_fill.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The functions called here.
// The destructors pushed on the unwind stack here.
namespace s3re::game {
void __fastcall DestroyStringMember14_450ae0(s3re::game::lobby::GroupRecord* self, void*);  // 0x450ae0
void __fastcall DestroyStringMember14_455170(s3re::game::lobby::GroupRecord* self, void*);  // 0x455170
}  // namespace s3re::game
namespace s3re::game::lobby {
struct GroupRecord;
}  // namespace s3re::game::lobby

namespace s3re::game {
s3re::game::lobby::GroupRecord* __fastcall Lobby_CGroupEntry_Copy(s3re::game::lobby::GroupRecord* self, void*, const s3re::game::lobby::GroupRecord* other);  // 0x5e3af0
s3re::game::framework::CLMGeneric* __fastcall Lobby_CLMGetImageList_Construct(s3re::game::framework::CLMGeneric* self, void*, std::uint32_t value);  // 0x5ebf50
}  // namespace s3re::game
namespace s3re::game::framework {
struct CLMGeneric;
}  // namespace s3re::game::framework
namespace s3re::watcom {
struct VectorBase;
std::uint32_t __fastcall PrivateChatVector_InsertAt(s3re::watcom::VectorBase* self, void*, std::uint32_t index, const s3re::game::lobby::PrivateChat* value);  // 0x5df950
std::uint32_t __fastcall SortedVector_Contains_5dfba0(s3re::watcom::VectorBase* self, void*, const void* value);  // 0x5dfba0
}  // namespace s3re::watcom

namespace s3re::game {
s3re::game::lobby::StatusMessage* __fastcall LobbyClient_CStatusMessage_Construct(
    s3re::game::lobby::StatusMessage* self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c);  // game/net/lobby_client_records.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall StatusList_Append(WCValSList<game::lobby::StatusMessage>* self, void*, game::lobby::StatusMessage* value);  // watcom/lobby_containers.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using namespace lobby_handlers;

S3RE_CODE_CONSTANT std::uintptr_t kReadParentId = S3RE_CODE(0x005e9b60, Lobby_ReadMessageDword);  // Lobby::ReadMessageDword
S3RE_CODE_CONSTANT std::uintptr_t kReadGroupId = S3RE_CODE(0x005eb160, Lobby_ReadMessageDword4);   // Lobby::ReadMessageDword4
S3RE_CODE_CONSTANT std::uintptr_t kReadFlags = S3RE_CODE(0x005eb180, Lobby_ReadMessageDword8);     // Lobby::ReadMessageDword8
S3RE_CODE_CONSTANT std::uintptr_t kEntryCopy = S3RE_CODE(0x005e3af0, Lobby_CGroupEntry_Copy);     // Lobby::CGroupEntry::CGroupEntry_copy
S3RE_CODE_CONSTANT std::uintptr_t kEntryHostDestroy = S3RE_CODE(0x00455170, DestroyStringMember14_455170);  // the received entry's unwind (its +0x14 string)
S3RE_CODE_CONSTANT std::uintptr_t kGroupDefault = S3RE_CODE(0x005da750, LobbyClient_CGroup_Construct);      // LobbyClient::CGroup::CGroup
S3RE_CODE_CONSTANT std::uintptr_t kGroupAssign = S3RE_CODE(0x005db590, LobbyClient_CGroup_Assign);       // CGroup::operator=
S3RE_CODE_CONSTANT std::uintptr_t kGroupPlayers = S3RE_CODE(0x005db530, LobbyClient_CGroup_GetPlayers);      // CGroup::GetPlayers (its players)
S3RE_CODE_CONSTANT std::uintptr_t kAddVisibleGroup = S3RE_CODE(0x005db880, LobbyClient_CGroup_AddVisibleGroup);   // CGroup::AddVisibleGroup
S3RE_CODE_CONSTANT std::uintptr_t kGroupInsertAt = S3RE_CODE(0x004591f0, LobbyGroupVector_InsertAt);     // WCValOrderedVector<CGroup>::insertAt (index, group)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerIndexCheck = S3RE_CODE(0x0044d200, LobbyPlayerVector_FixIndex);  // WCValOrderedVector<CPlayer>::base_index_check
S3RE_CODE_CONSTANT std::uintptr_t kAddressEqual = S3RE_CODE(0x005ed220, Lobby_CSocketAddress_Equal);      // Lobby::CSocketAddress::operator== (AL)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerAssign = S3RE_CODE(0x005da500, LobbyClient_CPlayer_Assign);      // CPlayer::operator=
S3RE_CODE_CONSTANT std::uintptr_t kChatFromId = S3RE_CODE(0x005dc5f0, LobbyClient_CPrivateChat_ConstructWithId);        // CPrivateChat(id)
S3RE_CODE_CONSTANT std::uintptr_t kChatConstruct = S3RE_CODE(0x005dc570, LobbyClient_CPrivateChat_ConstructFrom);     // CPrivateChat(&group, &player, address, 0)
S3RE_CODE_CONSTANT std::uintptr_t kChatDestroy = S3RE_CODE(0x005dc6f0, LobbyClient_CPrivateChat_Destroy);       // ~CPrivateChat
S3RE_CODE_CONSTANT std::uintptr_t kChatsContain = S3RE_CODE(0x005dfba0, SortedVector_Contains_5dfba0);      // WCValSortedVector<CPrivateChat>::contains
S3RE_CODE_CONSTANT std::uintptr_t kChatInsertAt = S3RE_CODE(0x005df950, PrivateChatVector_InsertAt);      // WCValOrderedVector<CPrivateChat>::InsertAt (index, chat)
S3RE_CODE_CONSTANT std::uintptr_t kAnswerPlayer = S3RE_CODE(0x00608c90, Lobby_CLobbyProtocol_AnswerPlayer);      // Lobby::CLobbyProtocol::AnswerPlayer
S3RE_CODE_CONSTANT std::uintptr_t kImageListConstruct = S3RE_CODE(0x005ebf50, Lobby_CLMGetImageList_Construct);  // Lobby::CLMGetImageList::CLMGetImageList(group id)
S3RE_CODE_CONSTANT std::uintptr_t kGenericDestroy = S3RE_CODE(0x00602190, Lobby_CLMGeneric_Destroy);      // Lobby::CLMGeneric::~CLMGeneric
S3RE_CODE_CONSTANT std::uintptr_t kSendMessage = S3RE_CODE(0x00606ff0, Lobby_CLobbyProtocol_SendProtocolMessage);         // Lobby::CLobbyProtocol::SendProtocolMessage (to, message, 0)
constexpr std::uintptr_t kStatusConstruct = 0x005dc820;     // CStatusMessage(category, code, value)
constexpr std::uintptr_t kStatusAppend = 0x005dfef0;        // WCValSList<CStatusMessage>::append
constexpr std::uint32_t kInsertPositionMode = 3;    // the groups' slot 3: where a group goes
constexpr std::uint32_t kWantsImages = 0x4000000;   // the flag that asks for the group's images
constexpr std::uint32_t kStatusGroupAdded = 2;      // status message categories
constexpr std::uint32_t kStatusPrivateChat = 3;

constexpr GroupSearch kParentSearch{kTidyTemps, kTidyTemps, kFindGroupMode, true};
constexpr GroupSearch kJoinedSearch{kTidyTemps, kTidyTemps, 0, false};

// The two message classes' readers and the differences of their code.
struct AddGroupHandler {
    ReadMessageGroupFn readEntry;  // GetGroup (result object)
    ReadMessageTextFn readText2;   // GetText2 (result string; read first)
    ReadMessageTextFn readText1;   // GetText1 (result string)
    ReadMessageDwordFn readValue;  // GetValue
    ReadMessageDataFn readData;    // GetData
    bool copiesEntry;          // the entry copied (0x5e3af0) before use
    StringRecipe memberFileRecipe;  // the file string of ASSERT(i < ...)
    std::int32_t firstLine;    // the first ASSERT's line; the others at +8, +24, +28, +37, +41
    bool wrongTopLevelFlag = false;  // the wrong implementation of the tests
};

AddGroupHandler AddGroupReaders() {
    return {S3RE_CALL(0x005e3340, Lobby_CLMAddGroupToGroup_GetGroup), S3RE_CALL(0x005e2fc0, Lobby_CLMAddGroupToGroup_GetText2),
            S3RE_CALL(0x005e2e90, Lobby_CLMAddGroupToGroup_GetText1), S3RE_CALL(0x005e3660, Lobby_CLMAddGroupToGroup_GetValue),
            S3RE_CALL(0x005e3880, Lobby_CLMAddGroupToGroup_GetData), true, kDefaultTemps, 1789};
}
AddGroupHandler AddGroup2Readers() {
    return {S3RE_CALL(0x005e4160, Lobby_CLMAddGroupToGroup2_GetGroup), S3RE_CALL(0x005e3de0, Lobby_CLMAddGroupToGroup2_GetText2),
            S3RE_CALL(0x005e3cb0, Lobby_CLMAddGroupToGroup2_GetText1), S3RE_CALL(0x005e44c0, Lobby_CLMAddGroupToGroup2_GetValue),
            S3RE_CALL(0x005e46e0, Lobby_CLMAddGroupToGroup2_GetData), false, kFromChars, 1855};
}

void Assert(const StringRecipe& fileRecipe, const GameText& condition, const StringRecipe& conditionRecipe,
            ThrowFn thrower, std::int32_t line) {
    AssertFailed({texts::kLobbyClientSourceFile.c_str(), fileRecipe, condition.c_str(), conditionRecipe, thrower,
                  line});
}

void AppendStatus(LobbySession* session, std::uint32_t category, std::uint32_t value) {
    lobby::StatusMessage status{};
    lobby::StatusMessage* const made =
        S3RE_CALL(kStatusConstruct, LobbyClient_CStatusMessage_Construct)(&status, nullptr, category, 0, value);
    S3RE_CALL(kStatusAppend, watcom::StatusList_Append)(session->statusList.get(), nullptr, made);
}

// The group the message describes; `use(made)` runs while it lives.
template <class Use>
void MakeGroup(Cleanups& c, s3re::game::framework::CLMGeneric* message, const AddGroupHandler& h, std::uint32_t topLevel, Use&& use) {
    lobby::GroupRecord received{};
    lobby::GroupRecord entry{};
    msvc6::ObjectBytes<lobby::Group> group{};
    String text1{};
    String text2{};
    lobby::GroupRecord* entryRead = h.readEntry(message, nullptr, &received);
    if (h.copiesEntry) {
        c.Push(S3RE_CALL(kEntryHostDestroy, DestroyStringMember14_455170), &received);
        S3RE_CALL(kEntryCopy, Lobby_CGroupEntry_Copy)(&entry, nullptr, entryRead);
        c.Push(S3RE_CALL(kEntryDestroy, DestroyStringMember14_450ae0), &entry);
        entryRead = &entry;
    } else {
        c.Push(S3RE_CALL(kEntryDestroy, DestroyStringMember14_450ae0), &received);
    }
    const String* const text2Read = h.readText2(message, nullptr, &text2);
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &text2);
    const String* const text1Read = h.readText1(message, nullptr, &text1);
    c.Push(S3RE_CALL(kStringDestroy, msvc6::String_Destroy), &text1);
    const std::uint32_t value = h.readValue(message, nullptr);
    const void* const data = h.readData(message, nullptr);
    const std::uint32_t flags = message->DwordAt8();
    const std::uint32_t id = message->DwordAt4();
    lobby::Group* const made = group->ConstructFull(id, topLevel, text1Read, text2Read, flags, entryRead, data, value);
    c.Push(S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy), group.get());
    use(made);
    c.Pop();
    group->Destroy();
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    text1.Erase(0, Npos());
    c.Pop();
    text1.Tidy(1);
    c.Retarget(S3RE_CALL(kStringTidyFree, msvc6::String_TidyFree));
    text2.Erase(0, Npos());
    c.Pop();
    text2.Tidy(1);
    if (h.copiesEntry) {
        c.Pop();
        entry.address->host.Destroy();
    }
    c.Pop();
    received.address->host.Destroy();
}

// A group inside a group we know.
void AddToParent(Cleanups& c, LobbySession* session, s3re::game::framework::CLMGeneric* message, const AddGroupHandler& h) {
    std::uint32_t index = kNotFound;
    SearchGroup(c, session, message, S3RE_CALL(kReadParentId, Lobby_ReadMessageDword), kParentSearch,
                [&](bool hit, std::uint32_t found) { index = hit ? found : kNotFound; });
    if (index == kNotFound) {
        Assert(kTidyTemps, texts::kIndexFound, kTidyTemps, S3RE_CALL(kThrowSyncError, Lobby_ThrowSyncError), h.firstLine);
    }
    MakeGroup(c, message, h, 0, [&](lobby::Group* made) {
        GroupAt(session, index)->AddVisibleGroup(made);
    });
}

// A new top-level group.
void AddTopLevel(Cleanups& c, LobbySession* session, s3re::game::framework::CLMGeneric* message, const AddGroupHandler& h) {
    if (SearchGroup(c, session, message, S3RE_CALL(kReadGroupId, Lobby_ReadMessageDword4), kJoinedSearch, [](bool, std::uint32_t) {})) {
        Assert(kDefaultTemps, texts::kNotJoinedGroupsContain, kDefaultTemps, S3RE_CALL(kThrowSyncError, Lobby_ThrowSyncError), h.firstLine + 8);
    }
    MakeGroup(c, message, h, h.wrongTopLevelFlag ? 0 : 1, [&](lobby::Group* made) {
        VectorBase* const groups = GroupsOf(session);
        std::uint32_t at = 0;
        if (groups->length != 0) {
            groups->Find(made, kInsertPositionMode, &at);
        }
        S3RE_CALL(kGroupInsertAt, watcom::LobbyGroupVector_InsertAt)(groups, nullptr, at, made);
    });
    if ((message->DwordAt8() & kWantsImages) != 0) {
        msvc6::ObjectBytes<framework::CLMGeneric> request{};
        framework::CLMGeneric* const made = S3RE_CALL(kImageListConstruct, Lobby_CLMGetImageList_Construct)(
            request.get(), nullptr, message->DwordAt4());
        c.Push(MessageUnwind(), request.get());
        session->connection->SendProtocolMessage(session->server, made, 0);
        c.Pop();
        request->Destroy();
    }
    AppendStatus(session, kStatusGroupAdded, message->DwordAt4());
}

lobby::PlayerVector* PlayersOf(lobby::Group* group) {
    return group->GetPlayers();
}

// A player opens a private chat with us.
void OpenPrivateChat(Cleanups& c, LobbySession* session, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message,
                     const AddGroupHandler& h, lobby::Group* group, lobby::Player* player) {
    if (message->DwordAt4() != 0) {
        Assert(kDefaultTemps, texts::kGroupIdIsZero, kDefaultTemps, S3RE_CALL(kThrowDataError, Lobby_ThrowDataError), h.firstLine + 24);
    }
    const std::uint32_t index = FindGroup(c, session, message, S3RE_CALL(kReadParentId, Lobby_ReadMessageDword));
    if (index == kNotFound) {
        Assert(kDefaultTemps, texts::kIndexFound, kDefaultTemps, S3RE_CALL(kThrowSyncError, Lobby_ThrowSyncError), h.firstLine + 28);
    }
    group->Assign(GroupAt(session, index));

    // The member whose address is the sender's.
    std::uint32_t i = 0;
    if (PlayersOf(group)->length != 0) {
        do {
            lobby::PlayerVector* const players = PlayersOf(group);
            const std::uint32_t at = S3RE_CALL(kPlayerIndexCheck, watcom::LobbyPlayerVector_FixIndex)(players, nullptr, i);
            lobby::Player* const record = &(*players)[at];
            if ((record->GetAddress()->Equal(sender) & 0xff) != 0) {
                break;
            }
            ++i;
        } while (i < PlayersOf(group)->length);
    }
    if (i >= PlayersOf(group)->length) {
        Assert(h.memberFileRecipe, texts::kMemberIndexValid, kFromChars, S3RE_CALL(kThrowSyncError, Lobby_ThrowSyncError), h.firstLine + 37);
    }
    lobby::PlayerVector* const players = PlayersOf(group);
    const std::uint32_t at = S3RE_CALL(kPlayerIndexCheck, watcom::LobbyPlayerVector_FixIndex)(players, nullptr, i);
    player->Assign(&(*players)[at]);

    VectorBase* const chats = &session->privateChats;
    msvc6::ObjectBytes<lobby::PrivateChat> key{};
    key->ConstructWithId(player->GetId());
    c.Push(S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy), key.get());
    const bool known = S3RE_CALL(kChatsContain, watcom::SortedVector_Contains_5dfba0)(chats, nullptr, key.get()) != 0;
    c.Pop();
    key->Destroy();
    if (known) {
        Assert(kFromChars, texts::kNotPrivateChatsContain, kFromChars, S3RE_CALL(kThrowSyncError, Lobby_ThrowSyncError), h.firstLine + 41);
    }
    session->connection->AnswerPlayer(sender);
    msvc6::ObjectBytes<lobby::PrivateChat> chat{};
    const lobby::PrivateChat* const made = chat->ConstructFrom(group, player, sender, 0);
    c.Push(S3RE_CALL(kChatDestroy, LobbyClient_CPrivateChat_Destroy), chat.get());
    S3RE_CALL(kChatInsertAt, watcom::PrivateChatVector_InsertAt)(chats, nullptr, chats->length, made);
    c.Pop();
    chat->Destroy();
    AppendStatus(session, kStatusPrivateChat, player->GetId());
}

void HandleAddGroup(s3re::game::lobby::CLMMessageHandler* self, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message, const AddGroupHandler& h) {
    LobbySession* const session = self->Session();
    Cleanups c;
    msvc6::ObjectBytes<lobby::Player> player{};
    msvc6::ObjectBytes<lobby::Group> group{};
    Guarded(c, [&] {
        player->Construct();
        c.Push(S3RE_CALL(kPlayerDestroy, LobbyClient_CPlayer_Destroy), player.get());
        group->Construct();
        c.Push(S3RE_CALL(kGroupDestroy, LobbyClient_CGroup_Destroy), group.get());
        if (sender == session->server) {
            if (message->FirstDword() != 0) {
                AddToParent(c, session, message, h);
            } else {
                AddTopLevel(c, session, message, h);
            }
        } else {
            OpenPrivateChat(c, session, sender, message, h, group.get(), player.get());
        }
        c.Pop();
        group->Destroy();
        c.Pop();
        player->Destroy();
    });
}

}  // namespace

using HandlerFn = std::uint32_t(__fastcall*)(s3re::game::lobby::CLMMessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message);

void __fastcall LobbyClient_CLobbySession_OnAddGroupToGroup(s3re::game::lobby::CLMMessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender,
                                                                     s3re::game::framework::CLMGeneric* message);
void __fastcall LobbyClient_CLobbySession_OnAddGroupToGroup2(s3re::game::lobby::CLMMessageHandler* self, void* edx, s3re::game::lobby::SocketAddress* sender,
                                                                      s3re::game::framework::CLMGeneric* message);

S3RE_HOOK(0x005d2790, LobbyClient_CLobbySession_OnAddGroupToGroup, decltype(&LobbyClient_CLobbySession_OnAddGroupToGroup),
          Original_LobbyClient_CLobbySession_OnAddGroupToGroup, LobbyClient_CLobbySession_OnAddGroupToGroup);
S3RE_HOOK(0x005d3b50, LobbyClient_CLobbySession_OnAddGroupToGroup2, decltype(&LobbyClient_CLobbySession_OnAddGroupToGroup2),
          Original_LobbyClient_CLobbySession_OnAddGroupToGroup2, LobbyClient_CLobbySession_OnAddGroupToGroup2);

// Purpose: a group was added: from the server, a new group inside a known
// group or a new top-level group (which may ask the server for its
// images); from another player, the request to open a private chat with
// us inside a group we share.
void __fastcall LobbyClient_CLobbySession_OnAddGroupToGroup(s3re::game::lobby::CLMMessageHandler* self, void* /*edx*/, s3re::game::lobby::SocketAddress* sender,
                                                                     s3re::game::framework::CLMGeneric* message) {
    HandleAddGroup(self, sender, message, AddGroupReaders());
}

// Purpose: as OnAddGroupToGroup for the second message class (its group
// entry is used as read, not copied).
void __fastcall LobbyClient_CLobbySession_OnAddGroupToGroup2(s3re::game::lobby::CLMMessageHandler* self, void* /*edx*/, s3re::game::lobby::SocketAddress* sender,
                                                                      s3re::game::framework::CLMGeneric* message) {
    HandleAddGroup(self, sender, message, AddGroup2Readers());
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: the handler on a random session in the scene kit's scene (self =
// scene +0x48); the groups (+0x11c, the kit's logging vtable: slot 3 finds
// 2 times in 3 and writes a random index below 4) and the group's players
// (GetVector9c's stub returns a vector at kPlayersAt). Stubs: the CGroup /
// CPlayer / CPrivateChat / CGroupEntry / CLMGetImageList members (the
// entries get a random host string over a scene buffer), the message
// readers (ids 0 half the time, random flags), the index checks (below 4),
// the containers, SendMessage, AnswerPlayer, the address comparison (equal
// 1 time in 3), both throwers (always throw). The string members,
// GetAddress and Folded_GetMember4 run for real. Any stub may throw (one
// throw per run). Compared: EAX, the exception, the stub calls, the heap
// log and arena, the scene.
// ---------------------------------------------------------------------------

namespace {

using namespace lobby_handlers::testing;

constexpr std::size_t kPlayersAt = 0x2400;

void InstallStubs(test::CalleeStubs& stubs, const AddGroupHandler& h) {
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
    auto id = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return rng.Chance(1, 2) ? 0u : 1 + rng.Below(2);
    };
    auto below4 = [](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::Current().rng.Below(4);
    };
    auto text = [](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        PutRandomString(static_cast<msvc6::String*>(Pointer(a[0])), 0x3200 + test::scene::Current().rng.Below(2) * 0x40);
        return a[0];
    };
    auto entryWithHost = [](std::uint32_t entry) {
        PutRandomString(static_cast<msvc6::String*>(Pointer(entry + kEntryHostOffset)),
                        0x3100 + test::scene::Current().rng.Below(3) * 0x40);
    };
    stubs.Install<1, kThrowDataErrorAddress>(thrower);
    stubs.Install<1, kThrowSyncErrorAddress>(thrower);
    stubs.Install<0, kPlayerDefault>(self);
    stubs.Install<0, kPlayerDestroy>(plain);
    stubs.Install<1, kPlayerAssign>([](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        static_cast<std::uint32_t*>(Pointer(Address(w) + s))[1] = test::scene::Current().rng.Below(3);
        return Address(w) + s;
    });
    stubs.Install<1, kPlayerIndexCheck>(below4);
    stubs.Install<1, kAddressEqual>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return (rng.Next32() & ~0xffu) | (rng.Chance(1, 3) ? 1u : 0u);
    });
    stubs.Install<0, kGroupDefault>(self);
    stubs.Install<0, kGroupDestroy>(plain);
    stubs.Install<1, kGroupAssign>(self);
    stubs.Install<0, kGroupPlayers>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        return test::scene::SceneAt(kPlayersAt);
    });
    stubs.Install<1, kAddVisibleGroup>(plain);
    stubs.Install<2, kGroupInsertAt>(plain);
    stubs.Install<1, kGroupIndexCheck>(below4);
    stubs.Install<8, kGroupConstruct>(self);
    stubs.Install<0, kEntryConstruct>([entryWithHost](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        entryWithHost(Address(w) + s);
        return Address(w) + s;
    });
    stubs.Install<0, kEntryDestroy>(plain);
    stubs.Install<1, kEntryCopy>([entryWithHost](CGameData* w, std::uint32_t s, A) {
        MaybeThrow();
        entryWithHost(Address(w) + s);
        return Address(w) + s;
    });
    stubs.Install<0, kEntryHostDestroy>(plain);
    auto readEntry = [entryWithHost](CGameData*, std::uint32_t, A a) {
        MaybeThrow();
        entryWithHost(a[0]);
        return a[0];
    };
    // The readers of AddGroupReaders / AddGroup2Readers.
    if (h.copiesEntry) {
        stubs.Install<1, 0x005e3340>(readEntry);
        stubs.Install<1, 0x005e2e90>(text);
        stubs.Install<1, 0x005e2fc0>(text);
        stubs.Install<0, 0x005e3660>(plain);
        stubs.Install<0, 0x005e3880>(plain);
    } else {
        stubs.Install<1, 0x005e4160>(readEntry);
        stubs.Install<1, 0x005e3cb0>(text);
        stubs.Install<1, 0x005e3de0>(text);
        stubs.Install<0, 0x005e44c0>(plain);
        stubs.Install<0, 0x005e46e0>(plain);
    }
    stubs.Install<0, kReadFlags>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return (rng.Next32() & ~kWantsImages) | (rng.Chance(1, 2) ? kWantsImages : 0u);
    });
    stubs.Install<0, kReadGroupId>(id);
    stubs.Install<0, kReadParentId>(id);
    stubs.Install<1, kChatFromId>(self);
    stubs.Install<4, kChatConstruct>(self);
    stubs.Install<0, kChatDestroy>(plain);
    stubs.Install<1, kChatsContain>([](CGameData*, std::uint32_t, A) {
        MaybeThrow();
        test::Rng& rng = test::scene::Current().rng;
        return rng.Chance(2, 3) ? 0u : 1 + rng.Below(5);
    });
    stubs.Install<2, kChatInsertAt>(plain);
    stubs.Install<1, kAnswerPlayer>(plain);
    stubs.Install<1, kImageListConstruct>(self);
    stubs.Install<0, kGenericDestroy>(plain);
    stubs.Install<3, kSendMessage>(plain);
    stubs.Install<3, kStatusConstruct>(self);
    stubs.Install<1, kStatusAppend>(plain);
}

void PutVector(VectorBase* vector, test::Rng& rng, std::size_t dataAt) {
    vector->vtable = test::scene::ThisVtableAddress();
    vector->data = test::scene::ScenePtr(dataAt);
    vector->length = rng.Chance(1, 5) ? 0 : 1 + rng.Below(4);
}

void Compare(test::Context& ctx, HandlerFn original, HandlerFn ours, const AddGroupHandler& h, int cases) {
    test::scene::ThisSlot(0x0c, 3);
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
        PutVector(&session->groups, rng, 0x1000);
        PutVector(&session->privateChats, rng, 0x1800);
        PutVector(reinterpret_cast<VectorBase*>(initial.data() + kPlayersAt), rng, 0x2500);
        s3re::game::lobby::SocketAddress* const sender =
            rng.Chance(2, 3) ? session->server : test::AnyPointer(rng.Next32());
        test::scene::RunOptions options;
        options.seed = rng.Next32();
        const std::uint32_t throwAt = rng.Chance(1, 3) ? 1 + rng.Below(60) : 0;
        auto run = [&](HandlerFn f) {
            g_calls = 0;
            g_throwAt = throwAt;
            test::CalleeStubs stubs;
            InstallStubs(stubs, h);
            return test::scene::Run(initial.data(), options, [&] {
                test::ZeroStackBelow();
                return f(reinterpret_cast<lobby::CLMMessageHandler*>(test::scene::ScenePtr(lobby::kSessionHandlerAt)), nullptr, sender,
                         reinterpret_cast<s3re::game::framework::CLMGeneric*>(test::scene::SceneAt(kMessageAt)));
            }, &stubs);
        };
        const test::scene::Result a = run(original);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, "add group", i)) {
            return;
        }
    }
}

// Wrong: a new top-level group made with the second argument 0.
std::uint32_t __fastcall WrongAddGroup(s3re::game::lobby::CLMMessageHandler* self, void* /*edx*/, s3re::game::lobby::SocketAddress* sender, s3re::game::framework::CLMGeneric* message) {
    AddGroupHandler h = AddGroup2Readers();
    h.wrongTopLevelFlag = true;
    HandleAddGroup(self, sender, message, h);
    return 0;
}

}  // namespace

S3RE_TEST(LobbyAddGroup_MatchOriginal) {
    Compare(ctx, test::AnyFunction(Original_LobbyClient_CLobbySession_OnAddGroupToGroup), test::AnyFunction(&LobbyClient_CLobbySession_OnAddGroupToGroup),
            AddGroupReaders(), 6000);
    Compare(ctx, test::AnyFunction(Original_LobbyClient_CLobbySession_OnAddGroupToGroup2), test::AnyFunction(&LobbyClient_CLobbySession_OnAddGroupToGroup2),
            AddGroup2Readers(), 6000);
}

S3RE_TEST(LobbyAddGroup_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, test::AnyFunction(Original_LobbyClient_CLobbySession_OnAddGroupToGroup2), &WrongAddGroup, AddGroup2Readers(), 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
