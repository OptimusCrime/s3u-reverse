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
#include "registration.h"
#include "game/net/protocol_layout.h"
#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here.
// The values of the message block dictionaries (watcom/dictionary_values.h).
namespace s3re::watcom {
template <>
void ClassValue<game::framework::CLMMessageBlock>::Construct(game::framework::CLMMessageBlock* value) {
    ::new (value) game::framework::CLMMessageBlock(nullptr, 0);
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

int* Lobby_DictFindOrInsert_60a7a0(lobby_protocol::CountDict* self, const std::uint32_t* key);

S3RE_FUNCTION(0x0060a7a0, Lobby_DictFindOrInsert_60a7a0);

// Purpose: The value stored under a key in a protocol dictionary, adding an
// entry for the key when there is none (operator[]).
int* Lobby_DictFindOrInsert_60a7a0(lobby_protocol::CountDict* self, const std::uint32_t* key) {
    return self->ValueOf(*key);
}

}  // namespace s3re::game
