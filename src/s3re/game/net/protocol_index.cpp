// Lobby protocol members around the player index and the message
// containers (Dirk\protocol.cpp and the unnamed code after it; session-r16).
// Lobby::CLobbyProtocol keeps its players in a sorted vector of
// Lobby::priv::CPlayerIndex entries at +0x20 (12 bytes: vtable, the key at
// +4, the CPlayerProtocol* at +8; its length at +0x34). All thiscall; names
// are ours. Callees are called through their S3.EXE addresses (most are
// ours); the library's empty error hook 0x59f200 is left out.
//
// Scalar deleting destructors ((flags) ret 4; the destructor, then operator
//   delete 0x61e4ef when flags bit 0 is set; EAX = this):
//   0x00600e20 Lobby::CMemoryBlock (destructor 0x600e70),
//   0x00603f00 Lobby::priv::CPlayerProtocol (0x604120),
//   0x00606ed0 Lobby::CLobbyProtocol (0x606ef0).
// CLobbyProtocol::HasPlayer (0x00608ee0): (key) ret 4: a local
//   CPlayerIndex(key) (0x6065f0); with a non-empty index vector its slot 3
//   (find: (const CPlayerIndex*, 0, int* at)) where `at` is the argument's
//   own stack slot set to 0; the local destroyed (0x606950). EAX = 1 when
//   found, else 0 (the destructor leaves EAX as it is: +8 is null).
// CLobbyProtocol::GetPlayerKeyAt (0x00608f80): (index) ret 4: the key (+4) of
//   the index entry at the checked index (watcom::CheckedIndex with the
//   vector's resize 0x60a820).
// CLobbyProtocol::GetPlayer (0x00609010): (key) ret 4: as HasPlayer, but the
//   find's second argument is 1 and its result is the position (-1 when the
//   vector is empty or nothing is found); then the CPlayerProtocol* (+8) of
//   the entry at the checked position (the resize to one entry inlined: the
//   same as 0x60a820(1)).
// CLobbyProtocol::OpenPlayer (0x00608a80): (key) ret 4: without a player of
//   that key (HasPlayer 0x608ee0, AL) a local CPlayerIndex(key) is inserted
//   at the end of the index (0x60a9d0) and destroyed; then the entry found
//   as in GetPlayer is opened: 0x606970(+0x3c, +0x40, +0x44) on the index
//   entry. EAX: that call's.
// CLobbyProtocol::AnswerPlayer (0x00608c90): (key) ret 4: the same with
//   0x606a10(+0x3c, +0x40, +0x44, 0, -1) (the entry's answer to the
//   player's request, 0x6045c0 inside) instead of 0x606970.
// CPlayerProtocol::AcknowledgeUpTo (0x00605d90): (value) ret 4: a value
//   below +0x19c (unsigned): EAX = value, nothing else. Otherwise, while the
//   dword vector at +0x178 is not empty: its first entry (the checked index
//   0, resize 0x429a00), when not below value (unsigned) the loop ends (EAX
//   = value); else removeAt(0) inlined (an empty vector: nothing; a length
//   above 0x7fffffff removes at length - 1; the later entries move down,
//   length and filled - 1) and EAX = the new length. Then +0x19c = value.
// Lobby_MessageBlockDict_Insert (0x00609b10): (const dword* key, const
//   CLMMessageBlock* value) ret 8: a local {key, CLMMessageBlock copy
//   (0x601470)} given to the skip list's base_insert 0x60bbe0, the block
//   destroyed (0x6014b0). EAX = 1 when base_insert returned non-null.
// Lobby_MessageBlockIterator_Value (0x0060acf0): (CLMMessageBlock* result)
//   ret 4: no current node (+0xc null): result = a copy (0x601470) of a
//   local empty block (0x601370(0, 0)), destroyed after (0x6014b0); else a
//   copy of the node's value (node - 0x24). EAX = result.
// Two leftovers of the compiler that assign a by-value temporary to a copy
//   of itself (`this` is not used; callers 0x603c20):
//   0x0060abf0 (CLMMessageBlock by value, 0x24 bytes) ret 0x24: a local copy
//   (0x601470), local = local (0x601510), the local and the argument
//   destroyed (0x6014b0). EAX: the last destructor's.
//   0x0060ac70 (CLMGeneric by value, 0x14 bytes) ret 0x14: a local CLMGeneric
//   copy (CMemoryBlock copy 0x600e40 of +4, the vtable), its block assigned
//   to itself (0x600e80), the local and the argument destroyed (0x602190).
//   EAX: the last destructor's.

#include "game/net/protocol_layout.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
s3re::game::lobby_protocol::PlayerIndex* __fastcall Lobby_CPlayerIndex_Construct(s3re::game::lobby_protocol::PlayerIndex* self, void*,
                                                      s3re::game::lobby::SocketAddress* key);  // game/framework/framework_helpers.cpp
void __fastcall Lobby_CPlayerProtocol_Destroy(lobby_protocol::PlayerProtocol* self, void*);  // game/net/protocol_lifetime.cpp
void __fastcall Lobby_CLobbyProtocol_Destroy(lobby_protocol::LobbyProtocol* self, void*);    // game/net/protocol_lifetime.cpp
void __fastcall Lobby_CPlayerIndex_Destroy(lobby_protocol::PlayerIndex* self, void*);  // game/net/protocol_players.cpp
void __fastcall Lobby_CPlayerIndex_Open(s3re::game::lobby_protocol::PlayerIndex* self, void* edx, lobby::CLMMessageHandler* a, lobby::SocketAddress* b,
                                                 std::uint32_t c);  // game/net/protocol_lifetime.cpp
void __fastcall Lobby_CPlayerIndex_Answer(s3re::game::lobby_protocol::PlayerIndex* self, void* edx, lobby::CLMMessageHandler* a, lobby::SocketAddress* b,
                                                   std::uint32_t c, std::uint32_t accept,
                                                   std::uint32_t value);  // game/net/protocol_lifetime.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyPlayerIndexVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t n);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall LobbyPlayerIndexVector_InsertAt(::s3re::watcom::VectorBase* self, void*,
                                                         std::int32_t index,
                                                         const ::s3re::game::lobby_protocol::PlayerIndex* value);  // watcom/protocol_vectors.cpp
}  // namespace s3re::watcom

namespace s3re::watcom {
std::uint32_t __fastcall LobbyPlayerIndexVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using lobby_protocol::PlayerIndex;
using lobby_protocol::PlayerIndexVector;

using lobby_protocol::LobbyProtocol;

using lobby_protocol::PlayerProtocol;

S3RE_CODE_CONSTANT std::uintptr_t kMemoryBlockDestroy = S3RE_CODE(0x00600e70, Lobby_MemoryBlock_Destroy);
S3RE_CODE_CONSTANT std::uintptr_t kPlayerProtocolDestroy = S3RE_CODE(0x00604120, Lobby_CPlayerProtocol_Destroy);
S3RE_CODE_CONSTANT std::uintptr_t kLobbyProtocolDestroy = S3RE_CODE(0x00606ef0, Lobby_CLobbyProtocol_Destroy);
constexpr std::uintptr_t kPlayerIndexResize = 0x0060a820;
constexpr std::uintptr_t kPlayerIndexCopy = 0x00606630;
constexpr std::uintptr_t kMessageBlockConstruct = 0x00601370;
constexpr std::uintptr_t kMessageBlockCopy = 0x00601470;
constexpr std::uintptr_t kMessageBlockDestroy = 0x006014b0;
constexpr std::uintptr_t kMessageBlockAssign = 0x00601510;
constexpr std::uintptr_t kMemoryBlockCopy = 0x00600e40;
constexpr std::uintptr_t kMemoryBlockAssign = 0x00600e80;
constexpr std::uintptr_t kGenericDestroy = 0x00602190;
constexpr std::uintptr_t kSkipListInsert = 0x0060bbe0;
constexpr std::uintptr_t kHasPlayer = 0x00608ee0;
constexpr std::uintptr_t kPlayerIndexInsertAt = 0x0060a9d0;
constexpr std::uintptr_t kPlayerIndexOpen = 0x00606970;  // CPlayerIndex: open the player's protocol (a, b, c)
constexpr std::uintptr_t kPlayerIndexAnswer = 0x00606a10;  // CPlayerIndex: answer the player (a, b, c, d, e)
constexpr std::uint32_t kAnswerArg4 = 0;
constexpr std::uint32_t kAnswerArg5 = 0xFFFFFFFFu;  // -1

constexpr std::uint32_t kDeleteFlag = 1;

// The index vector's find (slot 3).
std::uint32_t FindIndex(PlayerIndexVector* index, const PlayerIndex* entry, std::uint32_t start,
                        std::int32_t* at) {
    return index->Find(entry, static_cast<watcom::FindMode>(start), at);
}

PlayerIndex* EntryAt(const PlayerIndexVector* index, std::uint32_t at);

// The entry of a key as GetPlayer finds it (an unknown key: position -1,
// checked; an empty index first gets an entry).
PlayerIndex* FindEntry(PlayerIndexVector* players, lobby::SocketAddress* key) {
    msvc6::ObjectBytes<PlayerIndex> probe;
    probe->Construct(key);
    std::int32_t at = 0;
    std::int32_t position = -1;
    if (players->length != 0 && FindIndex(players, probe.get(), 1, &at) != 0) {
        position = at;
    }
    probe->Destroy();
    const std::uint32_t checked = watcom::CheckedIndex(
        players->Plain(), position,
        [&] { return watcom::LobbyPlayerIndexVector_BareResize(players->Plain(), nullptr, 1); });
    return EntryAt(players, checked);
}

PlayerIndex* EntryAt(const PlayerIndexVector* index, std::uint32_t at) {
    return index->Elements() + at;
}

}  // namespace

s3re::game::framework::CMemoryBlock* __fastcall Lobby_CMemoryBlock_ScalarDeletingDestructor(s3re::game::framework::CMemoryBlock* self, void* edx, std::uint32_t flags);
s3re::game::lobby_protocol::PlayerProtocol* __fastcall Lobby_CPlayerProtocol_ScalarDeletingDestructor(s3re::game::lobby_protocol::PlayerProtocol* self, void* edx, std::uint32_t flags);
s3re::game::lobby_protocol::LobbyProtocol* __fastcall Lobby_CLobbyProtocol_ScalarDeletingDestructor(s3re::game::lobby_protocol::LobbyProtocol* self, void* edx, std::uint32_t flags);
std::uint32_t __fastcall Lobby_CLobbyProtocol_HasPlayer(lobby_protocol::LobbyProtocol* self, void* edx, s3re::game::lobby::SocketAddress* key);
s3re::game::lobby::SocketAddress* __fastcall Lobby_CLobbyProtocol_GetPlayerKeyAt(lobby_protocol::LobbyProtocol* self, void* edx, std::uint32_t index);
lobby_protocol::PlayerProtocol* __fastcall Lobby_CLobbyProtocol_GetPlayer(lobby_protocol::LobbyProtocol* self, void* edx, s3re::game::lobby::SocketAddress* key);
void __fastcall Lobby_CLobbyProtocol_OpenPlayer(lobby_protocol::LobbyProtocol* self, void* edx, s3re::game::lobby::SocketAddress* key);
void __fastcall Lobby_CLobbyProtocol_AnswerPlayer(lobby_protocol::LobbyProtocol* self, void* edx, s3re::game::lobby::SocketAddress* key);
void __fastcall Lobby_CPlayerProtocol_AcknowledgeUpTo(lobby_protocol::PlayerProtocol* self, void* edx, std::uint32_t value);
std::uint32_t __fastcall Lobby_MessageBlockDict_Insert(lobby_protocol::MessageBlockDict* self, void* edx, const std::uint32_t* key,
                                                       s3re::game::framework::CLMMessageBlock* value);
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_MessageBlockIterator_Value(const s3re::watcom::SkipListIterBase* self, void* edx, s3re::game::framework::CLMMessageBlock* result);
void __fastcall Lobby_AssignTemporaryMessageBlock(void* self, void* edx, msvc6::ObjectBytes<framework::CLMMessageBlock> value);
void __fastcall Lobby_AssignTemporaryGeneric(void* self, void* edx, msvc6::ObjectBytes<framework::CLMGeneric> value);

using DeletingFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t flags);
using This1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using This2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, s3re::game::framework::CLMMessageBlock* b);
using BlockValueFn = std::uint32_t(__fastcall*)(void* self, void* edx, msvc6::ObjectBytes<framework::CLMMessageBlock> value);
using GenericValueFn = std::uint32_t(__fastcall*)(void* self, void* edx, msvc6::ObjectBytes<framework::CLMGeneric> value);

S3RE_HOOK(0x00600e20, Lobby_CMemoryBlock_ScalarDeletingDestructor, decltype(&Lobby_CMemoryBlock_ScalarDeletingDestructor),
          Original_Lobby_CMemoryBlock_ScalarDeletingDestructor, Lobby_CMemoryBlock_ScalarDeletingDestructor);
S3RE_HOOK(0x00603f00, Lobby_CPlayerProtocol_ScalarDeletingDestructor, decltype(&Lobby_CPlayerProtocol_ScalarDeletingDestructor),
          Original_Lobby_CPlayerProtocol_ScalarDeletingDestructor, Lobby_CPlayerProtocol_ScalarDeletingDestructor);
S3RE_HOOK(0x00606ed0, Lobby_CLobbyProtocol_ScalarDeletingDestructor, decltype(&Lobby_CLobbyProtocol_ScalarDeletingDestructor),
          Original_Lobby_CLobbyProtocol_ScalarDeletingDestructor, Lobby_CLobbyProtocol_ScalarDeletingDestructor);
S3RE_HOOK(0x00608ee0, Lobby_CLobbyProtocol_HasPlayer, decltype(&Lobby_CLobbyProtocol_HasPlayer), Original_Lobby_CLobbyProtocol_HasPlayer,
          Lobby_CLobbyProtocol_HasPlayer);
S3RE_HOOK(0x00608f80, Lobby_CLobbyProtocol_GetPlayerKeyAt, decltype(&Lobby_CLobbyProtocol_GetPlayerKeyAt), Original_Lobby_CLobbyProtocol_GetPlayerKeyAt,
          Lobby_CLobbyProtocol_GetPlayerKeyAt);
S3RE_HOOK(0x00609010, Lobby_CLobbyProtocol_GetPlayer, decltype(&Lobby_CLobbyProtocol_GetPlayer), Original_Lobby_CLobbyProtocol_GetPlayer,
          Lobby_CLobbyProtocol_GetPlayer);
S3RE_HOOK(0x00608a80, Lobby_CLobbyProtocol_OpenPlayer,decltype(&Lobby_CLobbyProtocol_OpenPlayer), Original_Lobby_CLobbyProtocol_OpenPlayer,
          Lobby_CLobbyProtocol_OpenPlayer);
S3RE_HOOK(0x00608c90, Lobby_CLobbyProtocol_AnswerPlayer,decltype(&Lobby_CLobbyProtocol_AnswerPlayer), Original_Lobby_CLobbyProtocol_AnswerPlayer,
          Lobby_CLobbyProtocol_AnswerPlayer);
S3RE_HOOK(0x00605d90, Lobby_CPlayerProtocol_AcknowledgeUpTo,decltype(&Lobby_CPlayerProtocol_AcknowledgeUpTo), Original_Lobby_CPlayerProtocol_AcknowledgeUpTo,
          Lobby_CPlayerProtocol_AcknowledgeUpTo);
S3RE_HOOK(0x00609b10, Lobby_MessageBlockDict_Insert, decltype(&Lobby_MessageBlockDict_Insert), Original_Lobby_MessageBlockDict_Insert,
          Lobby_MessageBlockDict_Insert);
S3RE_HOOK(0x0060acf0, Lobby_MessageBlockIterator_Value, decltype(&Lobby_MessageBlockIterator_Value), Original_Lobby_MessageBlockIterator_Value,
          Lobby_MessageBlockIterator_Value);
S3RE_HOOK(0x0060abf0, Lobby_AssignTemporaryMessageBlock, decltype(&Lobby_AssignTemporaryMessageBlock), Original_Lobby_AssignTemporaryMessageBlock,
          Lobby_AssignTemporaryMessageBlock);
S3RE_HOOK(0x0060ac70, Lobby_AssignTemporaryGeneric, decltype(&Lobby_AssignTemporaryGeneric), Original_Lobby_AssignTemporaryGeneric,
          Lobby_AssignTemporaryGeneric);

// Purpose: The deleting destructor of a lobby memory block.
s3re::game::framework::CMemoryBlock* __fastcall Lobby_CMemoryBlock_ScalarDeletingDestructor(s3re::game::framework::CMemoryBlock* self, void* /*edx*/, std::uint32_t flags) {
    self->Destroy();
    if ((flags & kDeleteFlag) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: The deleting destructor of a player's lobby protocol state.
s3re::game::lobby_protocol::PlayerProtocol* __fastcall Lobby_CPlayerProtocol_ScalarDeletingDestructor(s3re::game::lobby_protocol::PlayerProtocol* self, void* /*edx*/,
                                                                       std::uint32_t flags) {
    S3RE_CALL(kPlayerProtocolDestroy, Lobby_CPlayerProtocol_Destroy)(self, nullptr);
    if ((flags & kDeleteFlag) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: The deleting destructor of the lobby protocol.
s3re::game::lobby_protocol::LobbyProtocol* __fastcall Lobby_CLobbyProtocol_ScalarDeletingDestructor(s3re::game::lobby_protocol::LobbyProtocol* self, void* /*edx*/,
                                                                      std::uint32_t flags) {
    S3RE_CALL(kLobbyProtocolDestroy, Lobby_CLobbyProtocol_Destroy)(self, nullptr);
    if ((flags & kDeleteFlag) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return self;
}

// Purpose: Whether the lobby protocol has a player with this key.
std::uint32_t __fastcall Lobby_CLobbyProtocol_HasPlayer(lobby_protocol::LobbyProtocol* self, void* /*edx*/, s3re::game::lobby::SocketAddress* key) {
    PlayerIndexVector* const index = &self->players;
    msvc6::ObjectBytes<PlayerIndex> probe;
    probe->Construct(key);
    std::int32_t at = 0;  // (the original reuses the argument's stack slot)
    const bool found = index->length != 0 && FindIndex(index, probe.get(), 0, &at) != 0;
    probe->Destroy();
    return found ? 1 : 0;
}

// Purpose: The key of the player at a position of the lobby protocol's
// index (positions outside are clamped).
s3re::game::lobby::SocketAddress* __fastcall Lobby_CLobbyProtocol_GetPlayerKeyAt(lobby_protocol::LobbyProtocol* self, void* /*edx*/, std::uint32_t index) {
    PlayerIndexVector* const players = &self->players;
    const std::uint32_t at = watcom::CheckedIndex(players->Plain(), static_cast<std::int32_t>(index), [&] {
        return S3RE_CALL(kPlayerIndexResize, watcom::LobbyPlayerIndexVector_BareResize)(
            players->Plain(), nullptr, 1);
    });
    return EntryAt(players, at)->key;
}

// Purpose: The protocol state of the player with this key (an unknown key
// gives the first entry's; an empty index first gets an entry).
lobby_protocol::PlayerProtocol* __fastcall Lobby_CLobbyProtocol_GetPlayer(lobby_protocol::LobbyProtocol* self, void* /*edx*/, s3re::game::lobby::SocketAddress* key) {
    return FindEntry(&self->players, key)->protocol;
}

namespace {

// The entry of a key, added to the index first when it is new.
PlayerIndex* AddOrFindEntry(lobby_protocol::LobbyProtocol* self, lobby::SocketAddress* key) {
    PlayerIndexVector* const players = &self->players;
    if ((self->HasPlayer(key) & 0xFF) == 0) {
        msvc6::ObjectBytes<PlayerIndex> entry;
        entry->Construct(key);
        S3RE_CALL(kPlayerIndexInsertAt, watcom::LobbyPlayerIndexVector_InsertAt)(
            players->Plain(), nullptr, players->length, entry.get());
        entry->Destroy();
    }
    return FindEntry(players, key);
}

}  // namespace

// Purpose: Opens the protocol of the player with this key, adding the
// player to the index first when it is new.
void __fastcall Lobby_CLobbyProtocol_OpenPlayer(lobby_protocol::LobbyProtocol* self, void* /*edx*/, s3re::game::lobby::SocketAddress* key) {
    const LobbyProtocol* const lobby = self;
    PlayerIndex* const entry = AddOrFindEntry(self, key);
    S3RE_CALL(kPlayerIndexOpen, Lobby_CPlayerIndex_Open)(entry, nullptr, lobby->listener, lobby->localAddress,
                                                         lobby->unk44);
}

// Purpose: Answers the connection request of the player with this key
// (probably), adding the player to the index first when it is new.
void __fastcall Lobby_CLobbyProtocol_AnswerPlayer(lobby_protocol::LobbyProtocol* self, void* /*edx*/, s3re::game::lobby::SocketAddress* key) {
    const LobbyProtocol* const lobby = self;
    PlayerIndex* const entry = AddOrFindEntry(self, key);
    S3RE_CALL(kPlayerIndexAnswer, Lobby_CPlayerIndex_Answer)(
        entry, nullptr, lobby->listener, lobby->localAddress, lobby->unk44, kAnswerArg4, kAnswerArg5);
}

// Purpose: Takes an acknowledgement up to `value`: the ids below it leave
// the front of the list of ids waiting for one.
void __fastcall Lobby_CPlayerProtocol_AcknowledgeUpTo(lobby_protocol::PlayerProtocol* self, void* /*edx*/, std::uint32_t value) {
    PlayerProtocol* const player = self;
    if (value < player->acknowledged) {
        return;
    }
    lobby_protocol::IdVector* const pending = &player->pending;
    std::uint32_t result = pending->length;
    while (result != 0) {
        const std::uint32_t first =
            watcom::CheckedIndex(pending->Plain(), 0, [&] { return pending->Plain()->Resize(1); });
        if ((*pending)[first] >= value) {
            result = value;
            break;
        }
        // removeAt(0), inlined.
        if (pending->length != 0) {
            const auto last = static_cast<std::int32_t>(pending->length - 1);
            std::int32_t at = last < 0 ? last : 0;
            for (; at < static_cast<std::int32_t>(pending->length - 1); ++at) {
                std::uint32_t* const data = pending->Elements();
                data[at] = data[at + 1];
            }
            --pending->length;
            --pending->filled;
        }
        result = pending->length;
    }
    player->acknowledged = value;
}

// Purpose: Inserts a message block under a key into one of the protocol's
// skip-list dictionaries; whether it was inserted.
std::uint32_t __fastcall Lobby_MessageBlockDict_Insert(lobby_protocol::MessageBlockDict* self, void* /*edx*/, const std::uint32_t* key,
                                                       s3re::game::framework::CLMMessageBlock* value) {
    lobby_protocol::MessageBlockPair element;
    element.key = *key;
    element.value->Copy(value);
    const watcom::SkipLinks* const inserted = self->Plain()->BaseInsert(&element);
    element.value->Destroy();
    return inserted != nullptr ? 1 : 0;
}

// Purpose: The current value of a message-block dictionary iterator (an
// empty block when there is none), copied into `result`.
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_MessageBlockIterator_Value(const s3re::watcom::SkipListIterBase* self, void* /*edx*/, s3re::game::framework::CLMMessageBlock* result) {
    if (self->current == nullptr) {
        msvc6::ObjectBytes<framework::CLMMessageBlock> empty;
        empty->Construct(0, 0);
        result->Copy(empty.get());
        empty->Destroy();
    } else {
        result->Copy(watcom::SkipNode<lobby_protocol::MessageBlockPair>::Of(self->current)->pair.Value());
    }
    return result;
}

// Purpose: Assigns a by-value message block's copy to itself and destroys
// both (a compiler leftover; nothing is kept).
void __fastcall Lobby_AssignTemporaryMessageBlock(void* /*self*/, void* /*edx*/, msvc6::ObjectBytes<framework::CLMMessageBlock> value) {
    msvc6::ObjectBytes<framework::CLMMessageBlock> copy;
    copy->Copy(value.get());
    copy->Assign(copy.get());
    copy->Destroy();
    value->Destroy();
}

// Purpose: The same for a by-value lobby message (CLMGeneric).
void __fastcall Lobby_AssignTemporaryGeneric(void* /*self*/, void* /*edx*/, msvc6::ObjectBytes<framework::CLMGeneric> value) {
    msvc6::ObjectBytes<framework::CLMGeneric> copy;
    msvc6::ConstructKeepingVtableWordOnThrow(copy.get(), [&] { ::new (copy.get()) framework::CLMGeneric(*value); });
    copy->block->Assign(copy->block.get());
    copy->Destroy();
    value->Destroy();
}

}  // namespace s3re::game
