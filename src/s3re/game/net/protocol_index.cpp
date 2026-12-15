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

#include "game/call.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_CPlayerIndex_Construct(void* self, void*,
                                                      std::uint32_t a);  // game/framework/framework_helpers.cpp
std::uint32_t __fastcall Lobby_CPlayerIndex_Destroy(void* self, void*);  // game/net/protocol_players.cpp
std::uint32_t __fastcall Lobby_CPlayerIndex_Open(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                 std::uint32_t c);  // game/net/protocol_lifetime.cpp
std::uint32_t __fastcall Lobby_CPlayerIndex_Answer(void* self, void* edx, std::uint32_t a, std::uint32_t b,
                                                   std::uint32_t c, std::uint32_t accept,
                                                   std::uint32_t value);  // game/net/protocol_lifetime.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Copy(void* self, void*,
                                                    std::uint32_t other);   // game/framework/framework_small.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Destroy(void* self, void*);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Construct(
    void* self, void*, std::uint32_t key, std::uint32_t messageId);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Assign(void* self, void*,
                                                      const void* other);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_MemoryBlock_Copy(void* self, void*,
                                                const void* other);  // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall Lobby_MemoryBlock_Assign(void* self, void*,
                                                  std::uint32_t other);  // game/framework/framework_small.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void*);    // game/net/lobby_memory_block.cpp
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyPlayerIndexVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                           std::uint32_t n);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall LobbyPlayerIndexVector_InsertAt(::s3re::watcom::VectorBase* self, void*,
                                                         std::int32_t index,
                                                         std::uint32_t value);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseInsert(void* self, void*,
                                                      std::uint32_t key);  // watcom/skiplist_ops.cpp
}  // namespace s3re::watcom

namespace s3re::watcom {
std::uint32_t __fastcall LobbyPlayerIndexVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

#pragma pack(push, 1)
// Lobby::priv::CPlayerIndex (12 bytes).
struct PlayerIndexEntry {
    std::uint32_t vtable;    // +0 0x65d5ec
    std::uint32_t key;       // +4
    std::uint32_t protocol;  // +8 the player's CPlayerProtocol (owned)
};
static_assert(sizeof(PlayerIndexEntry) == 12);

// Lobby::CLobbyProtocol: the index vector.
struct LobbyProtocolIndex {
    std::uint8_t unknown00[0x20];  // +0x00
    watcom::VectorBase index;      // +0x20 sorted by key (its length at +0x34)
    std::uint32_t openArgs[3];     // +0x3c the arguments OpenPlayer passes to 0x606970
};
static_assert(offsetof(LobbyProtocolIndex, index) == 0x20);

// Lobby::priv::CPlayerProtocol: the acknowledgement fields.
struct PlayerProtocolAcks {
    std::uint8_t unknown000[0x178];  // +0x000
    watcom::VectorBase pending;      // +0x178 a dword vector (ids waiting for their acknowledgement)
    std::uint8_t unknown194[8];      // +0x194
    std::uint32_t acknowledged;      // +0x19c the last value acknowledged
};
static_assert(offsetof(PlayerProtocolAcks, pending) == 0x178);
static_assert(offsetof(PlayerProtocolAcks, acknowledged) == 0x19c);

// A skip-list dictionary element as base_insert takes it.
struct MessageBlockElement {
    std::uint32_t key;
    std::uint8_t block[0x24];  // Lobby::CLMMessageBlock
};

// By-value arguments.
struct MessageBlockValue {
    std::uint32_t words[9];  // Lobby::CLMMessageBlock (0x24 bytes)
};
struct GenericValue {
    std::uint32_t words[5];  // Lobby::CLMGeneric (0x14 bytes)
};
#pragma pack(pop)

S3RE_CODE_CONSTANT std::uintptr_t kMemoryBlockDestroy = S3RE_CODE(0x00600e70, Lobby_MemoryBlock_Destroy);
S3RE_CODE_CONSTANT std::uintptr_t kPlayerProtocolDestroy = S3RE_CODE(0x00604120, Lobby_CPlayerProtocol_Destroy);
S3RE_CODE_CONSTANT std::uintptr_t kLobbyProtocolDestroy = S3RE_CODE(0x00606ef0, Lobby_CLobbyProtocol_Destroy);
constexpr std::uintptr_t kPlayerIndexConstruct = 0x006065f0;
constexpr std::uintptr_t kPlayerIndexDestroy = 0x00606950;
constexpr std::uintptr_t kPlayerIndexResize = 0x0060a820;
constexpr std::uintptr_t kPlayerIndexCopy = 0x00606630;
constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;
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
constexpr std::uint32_t kFindSlot = 3;               // the sorted vector's find(const T*, start, int* at)
constexpr std::uint32_t kNodeValueOffset = 0x24;     // a dictionary node's value lies before it
constexpr std::uint32_t kGenericBlockOffset = 4;     // CLMGeneric's CMemoryBlock

using Fn0 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx);
using Fn1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Fn2 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b);

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

std::uint32_t Call(std::uintptr_t fn, std::uint32_t self) { return reinterpret_cast<Fn0>(fn)(self, nullptr); }
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a) {
    return reinterpret_cast<Fn1>(fn)(self, nullptr, a);
}
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Fn2>(fn)(self, nullptr, a, b);
}

using Fn3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                       std::uint32_t c);
std::uint32_t Call(std::uintptr_t fn, std::uint32_t self, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    return reinterpret_cast<Fn3>(fn)(self, nullptr, a, b, c);
}


std::uint32_t ScalarDelete(void* self, std::uint32_t flags, std::uintptr_t destroy) {
    Call(destroy, Address(self));
    if ((flags & kDeleteFlag) != 0) {
        msvc6::GameOperatorDelete(self);
    }
    return Address(self);
}

// The index vector's find (slot 3).
std::uint32_t FindIndex(watcom::VectorBase* index, const PlayerIndexEntry* entry, std::uint32_t start,
                        std::int32_t* at) {
    using FindFn = std::uint32_t(__fastcall*)(watcom::VectorBase*, void*, const PlayerIndexEntry*, std::uint32_t,
                                              std::int32_t*);
    const auto* vtable = reinterpret_cast<const FindFn*>(static_cast<std::uintptr_t>(index->vtable));
    return vtable[kFindSlot](index, nullptr, entry, start, at);
}

PlayerIndexEntry* EntryAt(const watcom::VectorBase* index, std::uint32_t at);

// The entry of a key as GetPlayer finds it (an unknown key: position -1,
// checked; an empty index first gets an entry).
PlayerIndexEntry* FindEntry(watcom::VectorBase* players, std::uint32_t key) {
    PlayerIndexEntry probe;
    S3RE_CALL(kPlayerIndexConstruct, Lobby_CPlayerIndex_Construct)(&probe, nullptr, key);
    std::int32_t at = 0;
    std::int32_t position = -1;
    if (players->length != 0 && FindIndex(players, &probe, 1, &at) != 0) {
        position = at;
    }
    S3RE_CALL(kPlayerIndexDestroy, Lobby_CPlayerIndex_Destroy)(&probe, nullptr);
    const std::uint32_t checked = watcom::CheckedIndex(
        players, position, [&] { return watcom::LobbyPlayerIndexVector_BareResize(players, nullptr, 1); });
    return EntryAt(players, checked);
}

PlayerIndexEntry* EntryAt(const watcom::VectorBase* index, std::uint32_t at) {
    return reinterpret_cast<PlayerIndexEntry*>(static_cast<std::uintptr_t>(index->data)) + at;
}

}  // namespace

std::uint32_t __fastcall Lobby_CMemoryBlock_ScalarDeletingDestructor(void* self, void* edx, std::uint32_t flags);
std::uint32_t __fastcall Lobby_CPlayerProtocol_ScalarDeletingDestructor(void* self, void* edx, std::uint32_t flags);
std::uint32_t __fastcall Lobby_CLobbyProtocol_ScalarDeletingDestructor(void* self, void* edx, std::uint32_t flags);
std::uint32_t __fastcall Lobby_CLobbyProtocol_HasPlayer(void* self, void* edx, std::uint32_t key);
std::uint32_t __fastcall Lobby_CLobbyProtocol_GetPlayerKeyAt(void* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall Lobby_CLobbyProtocol_GetPlayer(void* self, void* edx, std::uint32_t key);
std::uint32_t __fastcall Lobby_CLobbyProtocol_OpenPlayer(void* self, void* edx, std::uint32_t key);
std::uint32_t __fastcall Lobby_CLobbyProtocol_AnswerPlayer(void* self, void* edx, std::uint32_t key);
std::uint32_t __fastcall Lobby_CPlayerProtocol_AcknowledgeUpTo(void* self, void* edx, std::uint32_t value);
std::uint32_t __fastcall Lobby_MessageBlockDict_Insert(void* self, void* edx, std::uint32_t key,
                                                       std::uint32_t value);
std::uint32_t __fastcall Lobby_MessageBlockIterator_Value(void* self, void* edx, std::uint32_t result);
std::uint32_t __fastcall Lobby_AssignTemporaryMessageBlock(void* self, void* edx, MessageBlockValue value);
std::uint32_t __fastcall Lobby_AssignTemporaryGeneric(void* self, void* edx, GenericValue value);

using DeletingFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t flags);
using This1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using This2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using BlockValueFn = std::uint32_t(__fastcall*)(void* self, void* edx, MessageBlockValue value);
using GenericValueFn = std::uint32_t(__fastcall*)(void* self, void* edx, GenericValue value);

S3RE_HOOK(0x00600e20, Lobby_CMemoryBlock_ScalarDeletingDestructor, DeletingFn,
          Original_Lobby_CMemoryBlock_ScalarDeletingDestructor, Lobby_CMemoryBlock_ScalarDeletingDestructor);
S3RE_HOOK(0x00603f00, Lobby_CPlayerProtocol_ScalarDeletingDestructor, DeletingFn,
          Original_Lobby_CPlayerProtocol_ScalarDeletingDestructor, Lobby_CPlayerProtocol_ScalarDeletingDestructor);
S3RE_HOOK(0x00606ed0, Lobby_CLobbyProtocol_ScalarDeletingDestructor, DeletingFn,
          Original_Lobby_CLobbyProtocol_ScalarDeletingDestructor, Lobby_CLobbyProtocol_ScalarDeletingDestructor);
S3RE_HOOK(0x00608ee0, Lobby_CLobbyProtocol_HasPlayer, This1Fn, Original_Lobby_CLobbyProtocol_HasPlayer,
          Lobby_CLobbyProtocol_HasPlayer);
S3RE_HOOK(0x00608f80, Lobby_CLobbyProtocol_GetPlayerKeyAt, This1Fn, Original_Lobby_CLobbyProtocol_GetPlayerKeyAt,
          Lobby_CLobbyProtocol_GetPlayerKeyAt);
S3RE_HOOK(0x00609010, Lobby_CLobbyProtocol_GetPlayer, This1Fn, Original_Lobby_CLobbyProtocol_GetPlayer,
          Lobby_CLobbyProtocol_GetPlayer);
S3RE_HOOK(0x00608a80, Lobby_CLobbyProtocol_OpenPlayer, This1Fn, Original_Lobby_CLobbyProtocol_OpenPlayer,
          Lobby_CLobbyProtocol_OpenPlayer);
S3RE_HOOK(0x00608c90, Lobby_CLobbyProtocol_AnswerPlayer, This1Fn, Original_Lobby_CLobbyProtocol_AnswerPlayer,
          Lobby_CLobbyProtocol_AnswerPlayer);
S3RE_HOOK(0x00605d90, Lobby_CPlayerProtocol_AcknowledgeUpTo, This1Fn, Original_Lobby_CPlayerProtocol_AcknowledgeUpTo,
          Lobby_CPlayerProtocol_AcknowledgeUpTo);
S3RE_HOOK(0x00609b10, Lobby_MessageBlockDict_Insert, This2Fn, Original_Lobby_MessageBlockDict_Insert,
          Lobby_MessageBlockDict_Insert);
S3RE_HOOK(0x0060acf0, Lobby_MessageBlockIterator_Value, This1Fn, Original_Lobby_MessageBlockIterator_Value,
          Lobby_MessageBlockIterator_Value);
S3RE_HOOK(0x0060abf0, Lobby_AssignTemporaryMessageBlock, BlockValueFn, Original_Lobby_AssignTemporaryMessageBlock,
          Lobby_AssignTemporaryMessageBlock);
S3RE_HOOK(0x0060ac70, Lobby_AssignTemporaryGeneric, GenericValueFn, Original_Lobby_AssignTemporaryGeneric,
          Lobby_AssignTemporaryGeneric);

// Purpose: The deleting destructor of a lobby memory block.
std::uint32_t __fastcall Lobby_CMemoryBlock_ScalarDeletingDestructor(void* self, void* /*edx*/, std::uint32_t flags) {
    return ScalarDelete(self, flags, kMemoryBlockDestroy);
}

// Purpose: The deleting destructor of a player's lobby protocol state.
std::uint32_t __fastcall Lobby_CPlayerProtocol_ScalarDeletingDestructor(void* self, void* /*edx*/,
                                                                       std::uint32_t flags) {
    return ScalarDelete(self, flags, kPlayerProtocolDestroy);
}

// Purpose: The deleting destructor of the lobby protocol.
std::uint32_t __fastcall Lobby_CLobbyProtocol_ScalarDeletingDestructor(void* self, void* /*edx*/,
                                                                      std::uint32_t flags) {
    return ScalarDelete(self, flags, kLobbyProtocolDestroy);
}

// Purpose: Whether the lobby protocol has a player with this key.
std::uint32_t __fastcall Lobby_CLobbyProtocol_HasPlayer(void* self, void* /*edx*/, std::uint32_t key) {
    watcom::VectorBase* const index = &static_cast<LobbyProtocolIndex*>(self)->index;
    PlayerIndexEntry probe;
    S3RE_CALL(kPlayerIndexConstruct, Lobby_CPlayerIndex_Construct)(&probe, nullptr, key);
    std::int32_t at = 0;  // (the original reuses the argument's stack slot)
    const bool found = index->length != 0 && FindIndex(index, &probe, 0, &at) != 0;
    S3RE_CALL(kPlayerIndexDestroy, Lobby_CPlayerIndex_Destroy)(&probe, nullptr);
    return found ? 1 : 0;
}

// Purpose: The key of the player at a position of the lobby protocol's
// index (positions outside are clamped).
std::uint32_t __fastcall Lobby_CLobbyProtocol_GetPlayerKeyAt(void* self, void* /*edx*/, std::uint32_t index) {
    watcom::VectorBase* const players = &static_cast<LobbyProtocolIndex*>(self)->index;
    const std::uint32_t at = watcom::CheckedIndex(players, static_cast<std::int32_t>(index), [&] {
        return S3RE_CALL(kPlayerIndexResize, watcom::LobbyPlayerIndexVector_BareResize)(
            reinterpret_cast<watcom::VectorBase*>(players), nullptr, 1);
    });
    return EntryAt(players, at)->key;
}

// Purpose: The protocol state of the player with this key (an unknown key
// gives the first entry's; an empty index first gets an entry).
std::uint32_t __fastcall Lobby_CLobbyProtocol_GetPlayer(void* self, void* /*edx*/, std::uint32_t key) {
    return FindEntry(&static_cast<LobbyProtocolIndex*>(self)->index, key)->protocol;
}

namespace {

// The entry of a key, added to the index first when it is new.
PlayerIndexEntry* AddOrFindEntry(void* self, std::uint32_t key) {
    watcom::VectorBase* const players = &static_cast<LobbyProtocolIndex*>(self)->index;
    if ((S3RE_CALL(kHasPlayer, Lobby_CLobbyProtocol_HasPlayer)(self, nullptr, key) & 0xFF) == 0) {
        PlayerIndexEntry entry;
        S3RE_CALL(kPlayerIndexConstruct, Lobby_CPlayerIndex_Construct)(&entry, nullptr, key);
        S3RE_CALL(kPlayerIndexInsertAt, watcom::LobbyPlayerIndexVector_InsertAt)(
            reinterpret_cast<watcom::VectorBase*>(players), nullptr, players->length, Address(&entry));
        S3RE_CALL(kPlayerIndexDestroy, Lobby_CPlayerIndex_Destroy)(&entry, nullptr);
    }
    return FindEntry(players, key);
}

}  // namespace

// Purpose: Opens the protocol of the player with this key, adding the
// player to the index first when it is new.
std::uint32_t __fastcall Lobby_CLobbyProtocol_OpenPlayer(void* self, void* /*edx*/, std::uint32_t key) {
    const LobbyProtocolIndex* const lobby = static_cast<LobbyProtocolIndex*>(self);
    PlayerIndexEntry* const entry = AddOrFindEntry(self, key);
    return S3RE_CALL(kPlayerIndexOpen, Lobby_CPlayerIndex_Open)(entry, nullptr, lobby->openArgs[0],
                                                                lobby->openArgs[1], lobby->openArgs[2]);
}

// Purpose: Answers the connection request of the player with this key
// (probably), adding the player to the index first when it is new.
std::uint32_t __fastcall Lobby_CLobbyProtocol_AnswerPlayer(void* self, void* /*edx*/, std::uint32_t key) {
    const LobbyProtocolIndex* const lobby = static_cast<LobbyProtocolIndex*>(self);
    PlayerIndexEntry* const entry = AddOrFindEntry(self, key);
    return S3RE_CALL(kPlayerIndexAnswer, Lobby_CPlayerIndex_Answer)(
        entry, nullptr, lobby->openArgs[0], lobby->openArgs[1], lobby->openArgs[2], kAnswerArg4, kAnswerArg5);
}

// Purpose: Takes an acknowledgement up to `value`: the ids below it leave
// the front of the list of ids waiting for one.
std::uint32_t __fastcall Lobby_CPlayerProtocol_AcknowledgeUpTo(void* self, void* /*edx*/, std::uint32_t value) {
    PlayerProtocolAcks* const player = static_cast<PlayerProtocolAcks*>(self);
    if (value < player->acknowledged) {
        return value;
    }
    watcom::VectorBase* const pending = &player->pending;
    std::uint32_t result = pending->length;
    while (result != 0) {
        const std::uint32_t first = watcom::CheckedIndex(pending, 0, [&] {
            return S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(
                reinterpret_cast<watcom::PtrVector*>(pending), nullptr, 1);
        });
        const auto* ids = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(pending->data));
        if (ids[first] >= value) {
            result = value;
            break;
        }
        // removeAt(0), inlined.
        if (pending->length != 0) {
            const auto last = static_cast<std::int32_t>(pending->length - 1);
            std::int32_t at = last < 0 ? last : 0;
            for (; at < static_cast<std::int32_t>(pending->length - 1); ++at) {
                auto* data = reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(pending->data));
                data[at] = data[at + 1];
            }
            --pending->length;
            --pending->filled;
        }
        result = pending->length;
    }
    player->acknowledged = value;
    return result;
}

// Purpose: Inserts a message block under a key into one of the protocol's
// skip-list dictionaries; whether it was inserted.
std::uint32_t __fastcall Lobby_MessageBlockDict_Insert(void* self, void* /*edx*/, std::uint32_t key,
                                                       std::uint32_t value) {
    MessageBlockElement element;
    element.key = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(key));
    S3RE_CALL(kMessageBlockCopy, Lobby_CLMMessageBlock_Copy)(element.block, nullptr, value);
    const std::uint32_t inserted =
        S3RE_CALL(kSkipListInsert, watcom::WCSkipNonTempBase_BaseInsert)(self, nullptr, Address(&element));
    S3RE_CALL(kMessageBlockDestroy, Lobby_CLMMessageBlock_Destroy)(element.block, nullptr);
    return inserted != 0 ? 1 : 0;
}

// Purpose: The current value of a message-block dictionary iterator (an
// empty block when there is none), copied into `result`.
std::uint32_t __fastcall Lobby_MessageBlockIterator_Value(void* self, void* /*edx*/, std::uint32_t result) {
    const std::uint32_t node = static_cast<const std::uint32_t*>(self)[3];  // +0xc the current node
    if (node == 0) {
        std::uint8_t empty[0x24];
        S3RE_CALL(kMessageBlockConstruct, Lobby_CLMMessageBlock_Construct)(empty, nullptr, 0, 0);
        S3RE_CALL(kMessageBlockCopy, Lobby_CLMMessageBlock_Copy)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(result)), nullptr, Address(empty));
        S3RE_CALL(kMessageBlockDestroy, Lobby_CLMMessageBlock_Destroy)(empty, nullptr);
    } else {
        S3RE_CALL(kMessageBlockCopy, Lobby_CLMMessageBlock_Copy)(
            reinterpret_cast<void*>(static_cast<std::uintptr_t>(result)), nullptr, node - kNodeValueOffset);
    }
    return result;
}

// Purpose: Assigns a by-value message block's copy to itself and destroys
// both (a compiler leftover; nothing is kept).
std::uint32_t __fastcall Lobby_AssignTemporaryMessageBlock(void* /*self*/, void* /*edx*/, MessageBlockValue value) {
    std::uint8_t copy[0x24];
    S3RE_CALL(kMessageBlockCopy, Lobby_CLMMessageBlock_Copy)(copy, nullptr, Address(&value));
    S3RE_CALL(kMessageBlockAssign, Lobby_CLMMessageBlock_Assign)(copy, nullptr, copy);
    S3RE_CALL(kMessageBlockDestroy, Lobby_CLMMessageBlock_Destroy)(copy, nullptr);
    return S3RE_CALL(kMessageBlockDestroy, Lobby_CLMMessageBlock_Destroy)(&value, nullptr);
}

// Purpose: The same for a by-value lobby message (CLMGeneric).
std::uint32_t __fastcall Lobby_AssignTemporaryGeneric(void* /*self*/, void* /*edx*/, GenericValue value) {
    std::uint32_t copy[5];
    S3RE_CALL(kMemoryBlockCopy, Lobby_MemoryBlock_Copy)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Address(copy) + kGenericBlockOffset)), nullptr,
        reinterpret_cast<const void*>(static_cast<std::uintptr_t>(Address(&value) + kGenericBlockOffset)));
    copy[0] = vtables::kCLMGeneric;
    S3RE_CALL(kMemoryBlockAssign, Lobby_MemoryBlock_Assign)(
        reinterpret_cast<void*>(static_cast<std::uintptr_t>(Address(copy) + kGenericBlockOffset)), nullptr,
        Address(copy) + kGenericBlockOffset);
    S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(copy, nullptr);
    return S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(&value, nullptr);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the object at scene 0x100 (its vectors' vtables the
// scene's fake thiscall one: slot 1 and the find, slot 3, recorded; the find
// returns a random result and writes a random position), vector blocks at
// 0x800 (index entries with null +8 or the fake vtable). The callees the
// functions pass objects to are recording stubs (the destructors, copies,
// base_insert); the CPlayerIndex constructor / destructor and the resizes
// run (ours). Compared: EAX, the scene, the heap and all calls.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kSelf = 0x100;
constexpr std::size_t kBlock = 0x800;
constexpr std::size_t kOther = 0x600;

struct Op {
    const char* name;
    std::uintptr_t original;
    std::uintptr_t ours;
    int kind;  // 0 deleting destructor, 1 one argument, 2 two arguments, 3 block by value, 4 generic by value,
               // 5 acknowledge
    std::uint32_t eaxMask;
};

template <typename Fn>
std::uintptr_t Raw(Fn fn) {
    return reinterpret_cast<std::uintptr_t>(fn);
}

// Wrong versions: GetPlayer passes 0 as the find's start; the
// acknowledgement keeps the old value when the list empties.
std::uint32_t __fastcall WrongGetPlayer(void* self, void* edx, std::uint32_t key) {
    watcom::VectorBase* const players = &static_cast<LobbyProtocolIndex*>(self)->index;
    PlayerIndexEntry probe;
    Call(kPlayerIndexConstruct, Address(&probe), key);
    std::int32_t at = 0;
    std::int32_t position = -1;
    if (players->length != 0 && FindIndex(players, &probe, 0, &at) != 0) {
        position = at;
    }
    Call(kPlayerIndexDestroy, Address(&probe));
    static_cast<void>(edx);
    const std::uint32_t checked = watcom::CheckedIndex(
        players, position, [&] { return watcom::LobbyPlayerIndexVector_BareResize(players, nullptr, 1); });
    return EntryAt(players, checked)->protocol;
}

std::uint32_t __fastcall WrongAcknowledge(void* self, void* edx, std::uint32_t value) {
    const std::uint32_t old = static_cast<PlayerProtocolAcks*>(self)->acknowledged;
    const std::uint32_t result = Lobby_CPlayerProtocol_AcknowledgeUpTo(self, edx, value);
    if (result == 0) {
        static_cast<PlayerProtocolAcks*>(self)->acknowledged = old;
    }
    return result;
}

std::vector<Op> Ops(bool wrong) {
    return {
        {"MemoryBlockDelete", Raw(Original_Lobby_CMemoryBlock_ScalarDeletingDestructor),
         Raw(&Lobby_CMemoryBlock_ScalarDeletingDestructor), 0, 0xFFFFFFFFu},
        {"PlayerProtocolDelete", Raw(Original_Lobby_CPlayerProtocol_ScalarDeletingDestructor),
         Raw(&Lobby_CPlayerProtocol_ScalarDeletingDestructor), 0, 0xFFFFFFFFu},
        {"LobbyProtocolDelete", Raw(Original_Lobby_CLobbyProtocol_ScalarDeletingDestructor),
         Raw(&Lobby_CLobbyProtocol_ScalarDeletingDestructor), 0, 0xFFFFFFFFu},
        {"HasPlayer", Raw(Original_Lobby_CLobbyProtocol_HasPlayer), Raw(&Lobby_CLobbyProtocol_HasPlayer), 1,
         0xFFFFFFFFu},
        {"GetPlayerKeyAt", Raw(Original_Lobby_CLobbyProtocol_GetPlayerKeyAt),
         Raw(&Lobby_CLobbyProtocol_GetPlayerKeyAt), 1, 0xFFFFFFFFu},
        {"GetPlayer", Raw(Original_Lobby_CLobbyProtocol_GetPlayer),
         wrong ? Raw(&WrongGetPlayer) : Raw(&Lobby_CLobbyProtocol_GetPlayer), 1, 0xFFFFFFFFu},
        {"OpenPlayer", Raw(Original_Lobby_CLobbyProtocol_OpenPlayer), Raw(&Lobby_CLobbyProtocol_OpenPlayer), 1,
         0xFFFFFFFFu},
        {"AnswerPlayer", Raw(Original_Lobby_CLobbyProtocol_AnswerPlayer), Raw(&Lobby_CLobbyProtocol_AnswerPlayer), 1,
         0xFFFFFFFFu},
        {"Acknowledge", Raw(Original_Lobby_CPlayerProtocol_AcknowledgeUpTo),
         wrong ? Raw(&WrongAcknowledge) : Raw(&Lobby_CPlayerProtocol_AcknowledgeUpTo), 5, 0xFFFFFFFFu},
        {"DictInsert", Raw(Original_Lobby_MessageBlockDict_Insert), Raw(&Lobby_MessageBlockDict_Insert), 2,
         0xFFFFFFFFu},
        {"IteratorValue", Raw(Original_Lobby_MessageBlockIterator_Value), Raw(&Lobby_MessageBlockIterator_Value), 1,
         0xFFFFFFFFu},
        {"AssignBlock", Raw(Original_Lobby_AssignTemporaryMessageBlock), Raw(&Lobby_AssignTemporaryMessageBlock), 3,
         0xFFFFFFFFu},
        {"AssignGeneric", Raw(Original_Lobby_AssignTemporaryGeneric), Raw(&Lobby_AssignTemporaryGeneric), 4,
         0xFFFFFFFFu},
    };
}

// A vector at `at` with its block at kBlock (entries of `size` bytes whose
// first dword is the fake vtable and, for index entries, +8 null).
void RandomVector(test::Rng& rng, std::size_t at, std::uint32_t size, bool plainLengths) {
    using test::scene::Put32;
    const std::int32_t capacity = rng.Chance(1, 8) ? static_cast<std::int32_t>(rng.Next32()) : rng.Range(0, 6);
    const std::int32_t room = capacity > 0 && capacity <= 6 ? capacity : 0;
    Put32(at, test::scene::ThisVtableAddress());
    Put32(at + 8, test::scene::SceneAt(kBlock));
    Put32(at + 0xc, static_cast<std::uint32_t>(capacity));
    Put32(at + 0x10, static_cast<std::uint32_t>(rng.Range(-1, room)));
    std::uint32_t length = rng.Chance(1, 3) ? 0 : rng.Below(7);
    if (rng.Chance(1, 10)) {
        // (a negative last index; its entry offset wraps to the block)
        length = plainLengths ? rng.Below(7) : 0x80000001u + rng.Below(2);
    }
    Put32(at + 0x14, length);
    for (std::uint32_t k = 0; k < 8 && size == 12; ++k) {
        Put32(kBlock + k * size, test::scene::ThisVtableAddress());
        Put32(kBlock + k * size + 8, 0);
    }
}

std::uint32_t g_args[3];
std::uint8_t g_value[0x24];

std::uint32_t RunOp(const Op& op, std::uintptr_t fn) {
    void* const self = test::scene::ScenePtr(kSelf);
    switch (op.kind) {
        case 0:
            return reinterpret_cast<DeletingFn>(fn)(self, nullptr, g_args[0]);
        case 1:
        case 5:
            return reinterpret_cast<This1Fn>(fn)(self, nullptr, g_args[0]);
        case 2:
            return reinterpret_cast<This2Fn>(fn)(self, nullptr, g_args[0], g_args[1]);
        case 3: {
            MessageBlockValue value;
            std::memcpy(&value, g_value, sizeof(value));
            return reinterpret_cast<BlockValueFn>(fn)(self, nullptr, value);
        }
        default: {
            GenericValue value;
            std::memcpy(&value, g_value, sizeof(value));
            return reinterpret_cast<GenericValueFn>(fn)(self, nullptr, value);
        }
    }
}

void Setup(test::Rng& rng, const Op& op) {
    using test::scene::SceneAt;
    rng.Fill(g_args, sizeof(g_args));
    rng.Fill(g_value, sizeof(g_value));
    if (op.kind == 0) {
        g_args[0] = rng.Below(4);
    } else if (op.kind == 5) {
        RandomVector(rng, kSelf + 0x178, 4, true);
        // Ascending ids, the value somewhere among them.
        std::uint32_t id = rng.Below(4);
        for (std::uint32_t k = 0; k < 8; ++k) {
            test::scene::Put32(kBlock + 4 * k, id);
            id += rng.Below(3);
        }
        const std::uint32_t acked = rng.Below(16);
        test::scene::Put32(kSelf + 0x19c, rng.Chance(1, 8) ? rng.Next32() : acked);
        g_args[0] = rng.Chance(1, 8) ? rng.Next32() : rng.Below(20);
    } else if (std::strcmp(op.name, "GetPlayerKeyAt") == 0) {
        RandomVector(rng, kSelf + 0x20, 12, false);
        g_args[0] = rng.Chance(1, 8) ? rng.Next32() : static_cast<std::uint32_t>(rng.Range(-3, 8));
    } else if (std::strcmp(op.name, "HasPlayer") == 0 || std::strcmp(op.name, "GetPlayer") == 0 ||
               std::strcmp(op.name, "OpenPlayer") == 0 || std::strcmp(op.name, "AnswerPlayer") == 0) {
        RandomVector(rng, kSelf + 0x20, 12, false);
    } else if (std::strcmp(op.name, "IteratorValue") == 0) {  // +0xc a node or null
        test::scene::Put32(kSelf + 0xc, rng.Chance(1, 3) ? 0 : SceneAt(kOther + 0x24));
        g_args[0] = SceneAt(kOther + 0x80);
    } else if (op.kind == 2) {  // DictInsert
        g_args[0] = SceneAt(kOther);
        g_args[1] = SceneAt(kOther + 0x40);
    }
}

int Compare(test::Context& ctx, bool wrong, int cases) {
    const std::vector<Op> ops = Ops(wrong);
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    test::scene::State& state = test::scene::Current();
    test::scene::ThisSlot(0x00, 1);
    test::scene::ThisSlot(0x04, 1);
    test::scene::ThisSlot(0x0c, 3);
    state.thisResult = [](int offset, std::uint32_t, std::uint32_t* args) -> std::uint32_t {
        test::Rng& r = test::scene::Current().rng;
        if (offset == 0x0c) {  // noqa-style: offsets
            const std::uint32_t found = r.Chance(1, 3) ? 0 : 1 + r.Below(3);
            *reinterpret_cast<std::int32_t*>(static_cast<std::uintptr_t>(args[2])) =
                r.Chance(1, 8) ? static_cast<std::int32_t>(r.Next32()) : r.Range(-2, 7);
            return found;
        }
        return r.Next32();
    };
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        const Op& op = ops[rng.Below(static_cast<std::uint32_t>(ops.size()))];
        rng.Fill(state.scene, test::scene::kSceneBytes);
        Setup(rng, op);
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        if (rng.Chance(1, 6)) {
            options.failAllocation = 0;
        }
        const auto run = [&](std::uintptr_t fn) {
            test::CalleeStubs stubs;
            stubs.Install<0, kMemoryBlockDestroy>();
            stubs.Install<0, kPlayerProtocolDestroy>();
            stubs.Install<0, kLobbyProtocolDestroy>();
            stubs.Install<1, kPlayerIndexCopy>();
            stubs.Install<2, kMessageBlockConstruct>();
            stubs.Install<1, kMessageBlockCopy>();
            stubs.Install<0, kMessageBlockDestroy>(
                [](CGameData*, std::uint32_t, const std::uint32_t*) { return test::scene::Current().rng.Next32(); });
            stubs.Install<1, kMessageBlockAssign>();
            stubs.Install<1, kMemoryBlockCopy>();
            stubs.Install<1, kMemoryBlockAssign>();
            stubs.Install<0, kGenericDestroy>(
                [](CGameData*, std::uint32_t, const std::uint32_t*) { return test::scene::Current().rng.Next32(); });
            if (std::strcmp(op.name, "OpenPlayer") == 0 || std::strcmp(op.name, "AnswerPlayer") == 0) {
                stubs.Install<1, kHasPlayer>(
                    [](CGameData*, std::uint32_t, const std::uint32_t*) { return test::scene::Current().rng.Next32(); });
            }
            stubs.Install<2, kPlayerIndexInsertAt>();
            stubs.Install<5, kPlayerIndexAnswer>(
                [](CGameData*, std::uint32_t, const std::uint32_t*) { return test::scene::Current().rng.Next32(); });
            stubs.Install<3, kPlayerIndexOpen>(
                [](CGameData*, std::uint32_t, const std::uint32_t*) { return test::scene::Current().rng.Next32(); });
            stubs.Install<1, kSkipListInsert>([](CGameData*, std::uint32_t, const std::uint32_t*) {
                return test::scene::Current().rng.Chance(1, 2) ? 0u : test::scene::Current().rng.Next32();
            });
            return test::scene::Run(initial.data(), options, [&] { return RunOp(op, fn); }, &stubs);
        };
        const test::scene::Result a = run(op.original);
        const test::scene::Result b = run(op.ours);
        if (!test::scene::Same(ctx, a, b, op.eaxMask, op.name, i)) {
            ++failures;
        }
    }
    state.thisResult = nullptr;
    return failures;
}

}  // namespace

S3RE_TEST(LobbyProtocolIndex_MatchOriginal) {
    Compare(ctx, false, 8000);
}

S3RE_TEST(LobbyProtocolIndex_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, true, 800) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
