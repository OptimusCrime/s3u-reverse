// Watcom vector members instantiated for the lobby client's records (the
// code between Dirk\lobbyclient.cpp and Dirk\Lobby.cpp; layout in
// vector_base.h: +8 data, +0xc capacity, +0x10 filled, +0x14 length, +0x18
// grow). thiscall; names are ours. The library's error hook (0x59f200,
// empty) is called where the original calls it.
//
// Removing an element (the elements after it moved down by their
// operator=, the last one destroyed through its vtable slot 0 (the
// deleting destructor with 0), then length and filled decremented; the
// length and the block are re-read for each element):
//   0x005e0730 (index) ret 4: LobbyClient::CGroup elements (0x11c bytes,
//     operator= 0x5db590); no index check. EAX = the new filled.
//   0x005e0a30 (index) ret 4: LobbyClient::CPrivateChat elements (0x17c
//     bytes, operator= 0x5dc7a0); no index check. EAX = the new filled.
//   0x005dfce0 (index) ret 4: CPrivateChat elements, checked: an empty
//     vector -> the error hook, EAX = 0; an index outside 0..length-1 ->
//     clamped (below 0: 0, else length - 1) and the error hook; then as
//     above, EAX = 1.
// Checking an index (0x005dee90 CSocketAddress elements, 0x005df6b0 and
// 0x005e00e0; they differ only in the bare resize they call: 0x5deca0,
// 0x5df470, 0x5e1460) (index) ret 4: an index within 0..length-1 is
// returned. Otherwise: a non-empty vector -> the error hook and the index
// clamped (below 0: 0, else length - 1). An empty one -> the error hook
// twice; without a block the bare resize(1) (failing: EAX = 0, nothing
// else) and a length above 1 cut to 1; then the vtable's slot 1 (+4) with
// 0, length = 1, EAX = 0.
// Assignment of a vector of dwords (0x005de1a0) (const vector& other) ret
// 4: unless other is this: the block freed, filled = min(filled, 0), data
// = capacity = 0, a non-zero length set to 0 (the bare resize(0)
// inlined); then the copy (+4, filled, capacity from other; capacity > 0:
// a block of capacity * 4 bytes, `filled` elements copied (each
// destination null-checked; operator new failing: filled = capacity = 0
// and the error hook); else data = 0); grow = other's; length = other's
// with a block, else 0. EAX: other's length, or 0 without a block (other
// == this: the caller's EAX; not compared).
// Inserting an element (index, const T& value) ret 8 (0x005e04e0
// LobbyClient::CPlayer elements: 0x54 bytes, copy constructor 0x5da0a0,
// operator= 0x5da500, destroyed through the vtable slot 0; 0x005df950
// CPrivateChat: 0x17c bytes, 0x5dc660, 0x5dc7a0, the vtable; 0x005def20
// Lobby::CSocketAddress: 0x24 bytes, 0x5ecd50, 0x5ed590, destroyed by a
// direct call of its deleting destructor 0x5e04c0): an index above the
// length -> the error hook and index = length; below 0 -> the error hook
// and 0. A full vector (length == capacity): the error hook; grow == 0 ->
// EAX = 0; else a new capacity grow + capacity and keep = min(filled, it)
// (signed); a capacity of 0 gives no block, else a block of capacity *
// size (operator new failing: the error hook, EAX = 0); the first `keep`
// elements copy-constructed into it (destination null-checked), all
// `filled` old elements destroyed (with 0), the old block freed; filled =
// keep, data, capacity, a length above the capacity cut to it. Then at
// index == length: the value copy-constructed there (destination
// null-checked); otherwise the last element copy-constructed one further
// (null-checked), the elements from length - 2 down to index assigned one
// up (the block re-read each time), the value assigned at index. Length
// and filled incremented, EAX = 1. (The unwind states only call the
// placement delete of the element under construction: nothing undone.)
// WCValSortedVector<CPrivateChat>::find (0x005dfbe0) (const CPrivateChat&
// value, CPrivateChat& result) ret 8: a non-empty vector and the vtable's
// slot 3 (base_find_with_index(value, 1, &index), index starting at 0)
// non-zero -> result = the element at index (operator= 0x5dc7a0), EAX =
// 1; else result = a default-constructed CPrivateChat (a local:
// constructor 0x5dc4e0, operator=, destructor 0x5dc6f0; the destructor
// also when operator= throws), EAX = 0.
// The copy part of WCValOrderedVector<Lobby::CSocketAddress> (0x005e11c0)
// (const vector& other) ret 4: as the dword copy above, with 0x24-byte
// elements copy-constructed (0x5ecd50). EAX: capacity (<= 0), 0 (operator
// new failed; the error hook is a bare ret) or filled. (Its unwind state only calls
// the placement delete of the element under construction: nothing is
// undone.)

#include "game/framework/virtuals.h"
#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"

#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

namespace s3re::msvc6 {
// Our replacement called here (S3RE_CALL, game/call.h; deleting_destructors.cpp).
s3re::game::lobby::SocketAddress* __fastcall ScalarDeletingDestructor_5e04c0(s3re::game::lobby::SocketAddress* self, void* edx, std::uint32_t flags);
}  // namespace s3re::msvc6

namespace s3re::watcom {

// Our replacements called here (S3RE_CALL, game/call.h; lobby_pair_vectors.cpp).
std::uint32_t __fastcall SocketAddressVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyPairVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);

std::uint32_t __fastcall GroupVector_RemoveAt(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall PrivateChatVector_RemoveAt(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall PrivateChatVector_RemoveAtChecked(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall SocketAddressVector_CheckIndex(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall LobbyVector_CheckIndex_5df6b0(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall LobbyVector_CheckIndex_5e00e0(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall DwordVector_AssignFull_5de1a0(VectorBase* self, void* edx, const s3re::watcom::VectorBase* other);
std::uint32_t __fastcall SocketAddressVector_CopyPart(VectorBase* self, void* edx, const s3re::watcom::VectorBase* other);
std::uint32_t __fastcall PrivateChatVector_Find(VectorBase* self, void* edx, const s3re::game::lobby::PrivateChat* value,
                                                s3re::game::lobby::PrivateChat* result);
std::uint32_t __fastcall LobbyPlayerVector_InsertAt(VectorBase* self, void* edx, std::uint32_t index,
                                                    const s3re::game::lobby::Player* value);
std::uint32_t __fastcall PrivateChatVector_InsertAt(VectorBase* self, void* edx, std::uint32_t index,
                                                    const s3re::game::lobby::PrivateChat* value);
std::uint32_t __fastcall SocketAddressVector_InsertAt(VectorBase* self, void* edx, std::uint32_t index,
                                                      const s3re::game::lobby::SocketAddress* value);

namespace {

constexpr std::uintptr_t kAddressDeleting = 0x005e04c0;  // CSocketAddress's deleting destructor
constexpr std::uint32_t kFindModeIndex = 1;
constexpr std::uintptr_t kResizeAddresses = 0x005deca0;  // the bare resizes the index checks call
constexpr std::uintptr_t kResize5df470 = 0x005df470;
constexpr std::uintptr_t kResize5e1460 = 0x005e1460;

using game::lobby::Group;
using game::lobby::Player;
using game::lobby::PrivateChat;
using game::lobby::SocketAddress;

void ErrorHook(VectorBase* self) {
    watcom::ErrorHook(self);
}

// The element at index of a vector's block.
template <typename T>
T* ElementAt(const VectorBase* self, std::int32_t index) {
    return static_cast<T*>(self->data) + index;
}

// The elements' copy constructors and operator=.
void CopyElement(Player* to, const Player* from) { to->Copy(from); }                    // 0x5da0a0
void CopyElement(PrivateChat* to, const PrivateChat* from) { to->Copy(from); }          // 0x5dc660
void CopyElement(SocketAddress* to, const SocketAddress* from) { to->Copy(from); }      // 0x5ecd50
void CopyElement(std::uint32_t* to, const std::uint32_t* from) { *to = *from; }         // (inlined)
void AssignElement(Group* to, const Group* from) { to->Assign(from); }                  // 0x5db590
void AssignElement(Player* to, const Player* from) { to->Assign(from); }                // 0x5da500
void AssignElement(PrivateChat* to, const PrivateChat* from) { to->Assign(from); }      // 0x5dc7a0
void AssignElement(SocketAddress* to, const SocketAddress* from) { to->Assign(from); }  // 0x5ed590

// An element destroyed through its vtable's slot 0 (the deleting
// destructor with 0)...
template <typename T>
void DestroyElement(T* element) {
    if constexpr (std::is_polymorphic_v<T>) {
        element->~T();
    } else {
        game::framework::DestructorOf(element).DeletingDestructor(0);
    }
}
// ... except a CSocketAddress: a direct call of its deleting destructor.
void DestroyElement(SocketAddress* address) {
    S3RE_CALL(kAddressDeleting, msvc6::ScalarDeletingDestructor_5e04c0)(address, nullptr, 0);
}

// The shift and the destruction of the last element; EAX of the original:
// the new filled.
template <typename T>
std::uint32_t RemoveElement(VectorBase* self, std::int32_t index) {
    for (std::int32_t i = index; i < static_cast<std::int32_t>(self->length) - 1; ++i) {
        AssignElement(ElementAt<T>(self, i), ElementAt<T>(self, i + 1));
    }
    DestroyElement(ElementAt<T>(self, static_cast<std::int32_t>(self->length) - 1));
    self->length -= 1;
    self->filled -= 1;
    return static_cast<std::uint32_t>(self->filled);
}

using BareResizeFn = decltype(&LobbyPairVector_BareResize);

std::uint32_t CheckIndex(VectorBase* self, std::int32_t index, BareResizeFn bareResize) {
    const std::int32_t last = static_cast<std::int32_t>(self->length) - 1;
    if (index >= 0 && index <= last) {
        return static_cast<std::uint32_t>(index);
    }
    if (self->length != 0) {
        ErrorHook(self);
        return index < 0 ? 0 : static_cast<std::uint32_t>(last);
    }
    ErrorHook(self);
    ErrorHook(self);
    if (self->capacity == 0) {
        if (bareResize(self, nullptr, 1) == 0) {
            return 0;
        }
        if (self->length > 1) {
            self->length = 1;
        }
    }
    self->LengthChanged();
    self->length = 1;
    return 0;
}

// The copy part (no vtable, the old block not freed).
template <typename T>
std::uint32_t CopyPart(VectorBase* self, const VectorBase* from) {
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(self->capacity) <= 0) {
        self->data = nullptr;
        return self->capacity;
    }
    self->data = msvc6::GameOperatorNew(self->capacity * sizeof(T));
    if (self->data == nullptr) {
        self->filled = 0;
        self->capacity = 0;
        ErrorHook(self);
        return 0;  // the hook is a bare ret: EAX stays operator new's 0
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        T* const to = ElementAt<T>(self, i);
        if (to != nullptr) {
            CopyElement(to, ElementAt<const T>(from, i));
        }
    }
    return static_cast<std::uint32_t>(self->filled);
}

// The growth of a full vector; false: EAX = 0.
template <typename T>
bool GrowForInsert(VectorBase* self) {
    ErrorHook(self);
    if (self->grow == 0) {
        return false;
    }
    const std::uint32_t capacity = self->grow + self->capacity;
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(capacity) ? self->filled
                                                                                  : static_cast<std::int32_t>(capacity);
    T* block = nullptr;
    if (capacity != 0) {
        block = static_cast<T*>(msvc6::GameOperatorNew(capacity * sizeof(T)));
        if (block == nullptr) {
            ErrorHook(self);
            return false;
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            T* const to = block + i;
            if (to != nullptr) {
                CopyElement(to, ElementAt<T>(self, i));
            }
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        DestroyElement(ElementAt<T>(self, i));
    }
    msvc6::GameOperatorDelete(self->data);
    self->filled = keep;
    self->data = block;
    self->capacity = capacity;
    if (self->length > capacity) {
        self->length = capacity;
    }
    return true;
}

template <typename T>
std::uint32_t InsertAt(VectorBase* self, std::int32_t index, const T* value) {
    if (index > static_cast<std::int32_t>(self->length)) {
        ErrorHook(self);
        index = static_cast<std::int32_t>(self->length);
    } else if (index < 0) {
        ErrorHook(self);
        index = 0;
    }
    if (self->length == self->capacity && !GrowForInsert<T>(self)) {
        return 0;
    }
    const auto length = static_cast<std::int32_t>(self->length);
    if (index == length) {
        T* const at = ElementAt<T>(self, index);
        if (at != nullptr) {
            CopyElement(at, value);
        }
    } else {
        T* const end = ElementAt<T>(self, length);
        if (end != nullptr) {
            CopyElement(end, end - 1);
        }
        for (std::int32_t j = length - 2; j >= index; --j) {
            AssignElement(ElementAt<T>(self, j + 1), ElementAt<T>(self, j));
        }
        AssignElement(ElementAt<T>(self, index), value);
    }
    self->length += 1;
    self->filled += 1;
    return 1;
}

// The default result: a local CPrivateChat assigned to the result.
void AssignDefaultChat(PrivateChat* result) {
    msvc6::ObjectBytes<PrivateChat> local;
    local->Construct();
    S3RE_TRY {
        result->Assign(local.get());
    } S3RE_FINALLY {
        local->Destroy();
    } S3RE_END;
}

}  // namespace

S3RE_HOOK(0x005e0730, GroupVector_RemoveAt, decltype(&GroupVector_RemoveAt), Original_GroupVector_RemoveAt, GroupVector_RemoveAt);

// Purpose: removes a group from a vector of lobby groups.
std::uint32_t __fastcall GroupVector_RemoveAt(VectorBase* self, void* /*edx*/, std::uint32_t index) {
    return RemoveElement<Group>(self, static_cast<std::int32_t>(index));
}

S3RE_HOOK(0x005e0a30, PrivateChatVector_RemoveAt, decltype(&PrivateChatVector_RemoveAt), Original_PrivateChatVector_RemoveAt,
          PrivateChatVector_RemoveAt);

// Purpose: removes a private chat from the session's vector of private
// chats.
std::uint32_t __fastcall PrivateChatVector_RemoveAt(VectorBase* self, void* /*edx*/, std::uint32_t index) {
    return RemoveElement<PrivateChat>(self, static_cast<std::int32_t>(index));
}

S3RE_HOOK(0x005dfce0, PrivateChatVector_RemoveAtChecked, decltype(&PrivateChatVector_RemoveAtChecked), Original_PrivateChatVector_RemoveAtChecked,
          PrivateChatVector_RemoveAtChecked);

// Purpose: removes a private chat from a vector, with the library's index
// check.
std::uint32_t __fastcall PrivateChatVector_RemoveAtChecked(VectorBase* self, void* /*edx*/, std::uint32_t index) {
    if (self->length == 0) {
        ErrorHook(self);
        return 0;
    }
    std::int32_t at = static_cast<std::int32_t>(index);
    const std::int32_t last = static_cast<std::int32_t>(self->length) - 1;
    if (at < 0 || at > last) {
        at = at < 0 ? 0 : last;
        ErrorHook(self);
    }
    RemoveElement<PrivateChat>(self, at);
    return 1;
}

S3RE_HOOK(0x005dee90, SocketAddressVector_CheckIndex, decltype(&SocketAddressVector_CheckIndex), Original_SocketAddressVector_CheckIndex,
          SocketAddressVector_CheckIndex);

// Purpose: the library's index check of a vector of socket addresses (an
// empty vector gets a first element).
std::uint32_t __fastcall SocketAddressVector_CheckIndex(VectorBase* self, void* /*edx*/, std::uint32_t index) {
    return CheckIndex(self, static_cast<std::int32_t>(index),
                      S3RE_CALL(kResizeAddresses, SocketAddressVector_BareResize));
}

S3RE_HOOK(0x005df6b0, LobbyVector_CheckIndex_5df6b0, decltype(&LobbyVector_CheckIndex_5df6b0), Original_LobbyVector_CheckIndex_5df6b0,
          LobbyVector_CheckIndex_5df6b0);

// Purpose: the library's index check of a lobby vector (element type not
// identified).
std::uint32_t __fastcall LobbyVector_CheckIndex_5df6b0(VectorBase* self, void* /*edx*/, std::uint32_t index) {
    return CheckIndex(self, static_cast<std::int32_t>(index), S3RE_CALL(kResize5df470, LobbyPairVector_BareResize));
}

S3RE_HOOK(0x005e00e0, LobbyVector_CheckIndex_5e00e0, decltype(&LobbyVector_CheckIndex_5e00e0), Original_LobbyVector_CheckIndex_5e00e0,
          LobbyVector_CheckIndex_5e00e0);

// Purpose: the library's index check of a lobby vector (element type not
// identified).
std::uint32_t __fastcall LobbyVector_CheckIndex_5e00e0(VectorBase* self, void* /*edx*/, std::uint32_t index) {
    return CheckIndex(self, static_cast<std::int32_t>(index), S3RE_CALL(kResize5e1460, LobbyPairVector_BareResize));
}

S3RE_HOOK(0x005de1a0, DwordVector_AssignFull_5de1a0, decltype(&DwordVector_AssignFull_5de1a0), Original_DwordVector_AssignFull_5de1a0,
          DwordVector_AssignFull_5de1a0);

// Purpose: assignment of a vector of dwords (lobby protocol code).
std::uint32_t __fastcall DwordVector_AssignFull_5de1a0(VectorBase* self, void* /*edx*/, const s3re::watcom::VectorBase* other) {
    const VectorBase* const from = other;
    if (from == self) {
        return 0;  // the original leaves the caller's EAX
    }
    const std::int32_t keep = self->filled < 0 ? self->filled : 0;
    msvc6::GameOperatorDelete(self->data);
    self->filled = keep;
    self->data = nullptr;
    self->capacity = 0;
    if (self->length != 0) {
        self->length = 0;
    }
    CopyPart<std::uint32_t>(self, from);
    self->grow = from->grow;
    if (self->data == nullptr) {
        self->length = 0;
        return 0;
    }
    self->length = from->length;
    return self->length;
}

S3RE_HOOK(0x005e11c0, SocketAddressVector_CopyPart, decltype(&SocketAddressVector_CopyPart), Original_SocketAddressVector_CopyPart,
          SocketAddressVector_CopyPart);

// Purpose: the copy part of a vector of socket addresses (its copy
// constructor and assignment).
std::uint32_t __fastcall SocketAddressVector_CopyPart(VectorBase* self, void* /*edx*/, const s3re::watcom::VectorBase* other) {
    return CopyPart<SocketAddress>(self, other);
}

S3RE_HOOK(0x005e04e0, LobbyPlayerVector_InsertAt, decltype(&LobbyPlayerVector_InsertAt), Original_PlayerVector_InsertAt, LobbyPlayerVector_InsertAt);

// Purpose: inserts a player record into a vector of lobby players.
std::uint32_t __fastcall LobbyPlayerVector_InsertAt(VectorBase* self, void* /*edx*/, std::uint32_t index,
                                                    const s3re::game::lobby::Player* value) {
    return InsertAt(self, static_cast<std::int32_t>(index), value);
}

S3RE_HOOK(0x005df950, PrivateChatVector_InsertAt, decltype(&PrivateChatVector_InsertAt), Original_PrivateChatVector_InsertAt,
          PrivateChatVector_InsertAt);

// Purpose: inserts a private chat into a vector of private chats.
std::uint32_t __fastcall PrivateChatVector_InsertAt(VectorBase* self, void* /*edx*/, std::uint32_t index,
                                                    const s3re::game::lobby::PrivateChat* value) {
    return InsertAt(self, static_cast<std::int32_t>(index), value);
}

S3RE_HOOK(0x005def20, SocketAddressVector_InsertAt, decltype(&SocketAddressVector_InsertAt), Original_SocketAddressVector_InsertAt,
          SocketAddressVector_InsertAt);

// Purpose: inserts a socket address into a vector of addresses.
std::uint32_t __fastcall SocketAddressVector_InsertAt(VectorBase* self, void* /*edx*/, std::uint32_t index,
                                                      const s3re::game::lobby::SocketAddress* value) {
    return InsertAt(self, static_cast<std::int32_t>(index), value);
}

S3RE_HOOK(0x005dfbe0, PrivateChatVector_Find, decltype(&PrivateChatVector_Find), Original_PrivateChatVector_Find,
          PrivateChatVector_Find);

// Purpose: looks up a private chat in a sorted vector; a copy of it, or an
// empty chat when it isn't there.
std::uint32_t __fastcall PrivateChatVector_Find(VectorBase* self, void* /*edx*/,
                                                const s3re::game::lobby::PrivateChat* value,
                                                s3re::game::lobby::PrivateChat* result) {
    std::int32_t index = 0;
    if (self->length != 0) {
        if (self->Find(value, kFindModeIndex, &index) != 0) {
            result->Assign(ElementAt<PrivateChat>(self, index));
            return 1;
        }
    }
    AssignDefaultChat(result);
    return 0;
}

#undef S3RE_OP

}  // namespace s3re::watcom

// LobbyVectorFind: the find on a vector in a 0x2000-byte world (its block
// at +0x100), the value at +0x40 and the result at +0x80; the vtable's
// slot 3 a fake that logs, writes a random index (within the length) and
// returns a random result; the CPrivateChat constructor, operator= and
// destructor logged stubs (operator= sometimes throws). Addresses in the
// log: relative in the world, "local" (1) otherwise. Compared: EAX, whether
// it threw, the log, the world.
namespace s3re::watcom {

}  // namespace s3re::watcom
