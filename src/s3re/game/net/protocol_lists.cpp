// Container helpers of the lobby protocol (the unnamed code after
// Dirk\protocol.cpp): the assignment of a vector of messages, a skip-list
// dictionary's find-or-insert and the removal of an element from two
// Watcom vectors. All thiscall; names are ours. The members they call (the
// message vector's reallocation 0x60a1d0 and copy 0x60b0c0, base_find
// 0x60bab0, base_insert 0x60bbe0) and CPlayerIndex's assignment (0x606ae0)
// are called through their S3.EXE addresses.
//
// The message vector (a Watcom value vector of CLMGeneric, 20 bytes each):
// +0x08 the elements, +0x0c the allocated count, +0x10 the constructed
// count, +0x14 the length (cut by a resize, see protocol_players.cpp:
// 0x60b1c0), +0x18 a value copied by the assignments.
//
// Lobby_MessageVector_Assign_60a2f0 (0x0060a2f0): (other) ret 4: unless the
//   same object: 0x60a1d0(0) (and +0x14 = 0 when that is non-zero and +0x14
//   is above 0; the inlined 0x60b1c0), then 0x60a350's body.
// Lobby_MessageVector_CopyContents_60a350 (0x0060a350): (other) ret 4:
//   0x60b0c0(other) (the elements), +0x18 = other's; +0x14 = other's when
//   +8 (the elements) is set, else 0. EAX = +8. (EAX of 0x60a2f0 on the
//   same object: the caller's leftover; no caller reads either.)
// Lobby_DictFindOrInsert_60a7a0 (0x0060a7a0): (const dword* key) ret 4:
//   +0x78 = *key; node = base_find(&+0x78), or base_insert(&+0x78) when not
//   found; EAX = node - 4 (the value part), or 0 when the insert failed.
// Lobby_DwordVector_RemoveAt_60b1e0 (0x0060b1e0): (index) ret 4: a vector of
//   dwords (+8 data, +0x10 and +0x14 two counts): the elements after index
//   move down one (signed loop, the count re-read each time), then both
//   counts - 1. EAX = the new +0x10.
// Lobby_PlayerIndexVector_RemoveAt_60b220 (0x0060b220): (index) ret 4: the
//   same for a vector of CPlayerIndex (12 bytes): each later element is
//   assigned to the one before (0x606ae0), then the last one is destroyed
//   through its vtable slot 0 (flag 0). EAX = the new +0x10.

#include "game/call.h"
#include "game/framework/virtuals.h"
#include "hooks.h"
#include "watcom/vector_base.h"
#include "game/net/protocol_layout.h"
#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall LobbyMessageVector_CopyPart(
    ::s3re::watcom::VectorBase* self, void*,
    const ::s3re::watcom::VectorBase* from);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall LobbyMessageVector_BareResize(::s3re::watcom::VectorBase* self, void*,
                                                       std::uint32_t n);  // watcom/protocol_vectors.cpp
}  // namespace s3re::watcom
namespace s3re::game {
s3re::game::lobby_protocol::PlayerIndex* __fastcall Lobby_CPlayerIndex_Assign(s3re::game::lobby_protocol::PlayerIndex* selfPtr, void*,
                                           const s3re::game::lobby_protocol::PlayerIndex* otherPtr);  // game/net/protocol_player_index_copy.cpp
}  // namespace s3re::game

// The values of the message block dictionaries (watcom/dictionary_values.h).
namespace s3re::watcom {
template <>
void ClassValue<game::framework::CLMMessageBlock>::Construct(game::framework::CLMMessageBlock* value) {
    value->Construct(nullptr, 0);
}
template <>
void ClassValue<game::framework::CLMMessageBlock>::CopyIntoNode(game::framework::CLMMessageBlock* to,
                                                                const game::framework::CLMMessageBlock& from,
                                                                const void* /*node*/) {
    to->Copy(&from);
}
template <>
void ClassValue<game::framework::CLMMessageBlock>::Destroy(game::framework::CLMMessageBlock* value) {
    value->Destroy();
}
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using lobby_protocol::PlayerIndex;

constexpr std::uintptr_t kMessageVectorResize_60a1d0 = 0x0060a1d0;
constexpr std::uintptr_t kMessageVectorCopy_60b0c0 = 0x0060b0c0;
constexpr std::uintptr_t kBaseFind = 0x0060bab0;
constexpr std::uintptr_t kBaseInsert = 0x0060bbe0;
constexpr std::uintptr_t kPlayerIndexAssign = 0x00606ae0;

// The length after a removal, as the signed count the original's loops
// compare with.
std::int32_t SignedLength(const watcom::VectorBase* vector) {
    return static_cast<std::int32_t>(vector->length);
}

// 0x60a350's body (also the end of 0x60a2f0).
void* CopyMessages(watcom::VectorBase* self, const watcom::VectorBase* other) {
    S3RE_CALL(kMessageVectorCopy_60b0c0, watcom::LobbyMessageVector_CopyPart)(self, nullptr, other);
    self->grow = other->grow;
    self->length = self->data != nullptr ? other->length : 0;
    return self->data;
}

}  // namespace

void* __fastcall Lobby_MessageVector_Assign_60a2f0(s3re::watcom::VectorBase* self, void* edx, const s3re::watcom::VectorBase* other);
void* __fastcall Lobby_MessageVector_CopyContents_60a350(s3re::watcom::VectorBase* self, void* edx, const s3re::watcom::VectorBase* other);
int* __fastcall Lobby_DictFindOrInsert_60a7a0(lobby_protocol::CountDict* self, void* edx, const std::uint32_t* key);
std::uint32_t __fastcall Lobby_DwordVector_RemoveAt_60b1e0(s3re::watcom::VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall Lobby_PlayerIndexVector_RemoveAt_60b220(s3re::watcom::VectorBase* self, void* edx, std::uint32_t index);

S3RE_HOOK(0x0060a2f0, Lobby_MessageVector_Assign_60a2f0, decltype(&Lobby_MessageVector_Assign_60a2f0), Original_Lobby_MessageVector_Assign_60a2f0, Lobby_MessageVector_Assign_60a2f0);

// Purpose: Assignment of a vector of protocol messages (empties it, then
// copies the other's elements and fields).
void* __fastcall Lobby_MessageVector_Assign_60a2f0(watcom::VectorBase* self, void* /*edx*/, const s3re::watcom::VectorBase* other) {
    if (self == other) {
        return 0;  // EAX: the caller's leftover in the original (no caller reads it)
    }
    if (S3RE_CALL(kMessageVectorResize_60a1d0, watcom::LobbyMessageVector_BareResize)(
            self, nullptr, 0) != 0 &&
        self->length > 0) {
        self->length = 0;
    }
    return CopyMessages(self, other);
}

S3RE_HOOK(0x0060a350, Lobby_MessageVector_CopyContents_60a350, decltype(&Lobby_MessageVector_CopyContents_60a350), Original_Lobby_MessageVector_CopyContents_60a350, Lobby_MessageVector_CopyContents_60a350);

// Purpose: Copies another vector of protocol messages into this one (the
// copy constructor's part).
void* __fastcall Lobby_MessageVector_CopyContents_60a350(s3re::watcom::VectorBase* self, void* /*edx*/, const s3re::watcom::VectorBase* other) {
    return CopyMessages(self, other);
}

S3RE_HOOK(0x0060a7a0, Lobby_DictFindOrInsert_60a7a0, decltype(&Lobby_DictFindOrInsert_60a7a0), Original_Lobby_DictFindOrInsert_60a7a0,
          Lobby_DictFindOrInsert_60a7a0);

// Purpose: The value stored under a key in a protocol dictionary, adding an
// entry for the key when there is none (operator[]).
int* __fastcall Lobby_DictFindOrInsert_60a7a0(lobby_protocol::CountDict* self, void* /*edx*/, const std::uint32_t* key) {
    return self->ValueOf(*key);
}

S3RE_HOOK(0x0060b1e0, Lobby_DwordVector_RemoveAt_60b1e0, decltype(&Lobby_DwordVector_RemoveAt_60b1e0), Original_Lobby_DwordVector_RemoveAt_60b1e0,
          Lobby_DwordVector_RemoveAt_60b1e0);

// Purpose: Removes the element at an index from a vector of dwords.
std::uint32_t __fastcall Lobby_DwordVector_RemoveAt_60b1e0(watcom::VectorBase* self, void* /*edx*/, std::uint32_t index) {
    std::uint32_t* const elements = self->Words();
    for (auto i = static_cast<std::int32_t>(index); i < SignedLength(self) - 1; ++i) {
        elements[i] = elements[i + 1];
    }
    self->length -= 1;
    self->filled -= 1;
    return static_cast<std::uint32_t>(self->filled);
}

S3RE_HOOK(0x0060b220, Lobby_PlayerIndexVector_RemoveAt_60b220, decltype(&Lobby_PlayerIndexVector_RemoveAt_60b220),
          Original_Lobby_PlayerIndexVector_RemoveAt_60b220, Lobby_PlayerIndexVector_RemoveAt_60b220);

// Purpose: Removes the element at an index from a vector of player index
// entries (CPlayerIndex).
std::uint32_t __fastcall Lobby_PlayerIndexVector_RemoveAt_60b220(watcom::VectorBase* self, void* /*edx*/, std::uint32_t index) {
    for (auto i = static_cast<std::int32_t>(index); i < SignedLength(self) - 1; ++i) {
        PlayerIndex* const entry = static_cast<PlayerIndex*>(self->data) + i;
        entry->Assign(entry + 1);
    }
    framework::DestructorOf(static_cast<PlayerIndex*>(self->data) + (SignedLength(self) - 1)).DeletingDestructor(0);
    self->length -= 1;
    self->filled -= 1;
    return static_cast<std::uint32_t>(self->filled);
}

}  // namespace s3re::game
