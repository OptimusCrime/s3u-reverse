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

#include "game/call.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/socket_address.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"
#include "watcom/error_hook.h"
#include "msvc6/throw.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here (S3RE_CALL, game/call.h).
}  // namespace s3re::msvc6

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h); the lobby records'
// members in net/ and the CSocketAddress record's in framework/.
s3re::game::lobby::Player* __fastcall LobbyClient_CPlayer_Copy(lobby::Player* self, void* edx, const s3re::game::lobby::Player* other);
s3re::game::lobby::Player* __fastcall LobbyClient_CPlayer_Assign(lobby::Player* self, void* edx, const s3re::game::lobby::Player* other);
s3re::game::lobby::Group* __fastcall LobbyClient_CGroup_Assign(game::lobby::Group* self, void* edx, const s3re::game::lobby::Group* other);
std::uint32_t __fastcall LobbyClient_CPrivateChat_Construct(s3re::game::lobby::PrivateChat* self, void* edx);
std::uint32_t __fastcall LobbyClient_CPrivateChat_Copy(game::lobby::PrivateChat* self, void* edx, const s3re::game::lobby::PrivateChat* other);
s3re::game::lobby::PrivateChat* __fastcall LobbyClient_CPrivateChat_Assign(game::lobby::PrivateChat* self, void* edx, const s3re::game::lobby::PrivateChat* other);
void __fastcall LobbyClient_CPrivateChat_Destroy(s3re::game::lobby::PrivateChat* self, void* edx);
s3re::game::lobby::SocketAddress* __fastcall Lobby_CSocketAddress_Copy(lobby::SocketAddress* self, void* edx, const s3re::game::lobby::SocketAddress* other);
s3re::game::lobby::SocketAddress* __fastcall LobbyRecord_Assign_5ed590(s3re::game::lobby::SocketAddress* self, void* edx, const s3re::game::lobby::SocketAddress* x);
void NoOp();  // ai/ai_constant_slots.cpp (naked)
}  // namespace s3re::game

namespace s3re::msvc6 {
// Our replacement called here (S3RE_CALL, game/call.h; deleting_destructors.cpp).
std::uintptr_t __fastcall ScalarDeletingDestructor_5e04c0(std::uintptr_t self, void* edx, std::uint32_t flags);
}  // namespace s3re::msvc6

namespace s3re::watcom {

// Our replacements called here (S3RE_CALL, game/call.h; lobby_pair_vectors.cpp).
// The element members and the bare resizes take their own types; the
// helpers below call them with This1Fn (S3RE_CALL_AS).
std::uint32_t __fastcall SocketAddressVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyPairVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);

using LobbyVector1Fn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t a);

std::uint32_t __fastcall GroupVector_RemoveAt(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall PrivateChatVector_RemoveAt(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall PrivateChatVector_RemoveAtChecked(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall SocketAddressVector_CheckIndex(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall LobbyVector_CheckIndex_5df6b0(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall LobbyVector_CheckIndex_5e00e0(VectorBase* self, void* edx, std::uint32_t index);
std::uint32_t __fastcall DwordVector_AssignFull_5de1a0(VectorBase* self, void* edx, std::uint32_t other);
std::uint32_t __fastcall SocketAddressVector_CopyPart(VectorBase* self, void* edx, std::uint32_t other);
std::uint32_t __fastcall PrivateChatVector_Find(VectorBase* self, void* edx, std::uint32_t value, std::uint32_t result);
using LobbyVector2Fn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t a, std::uint32_t b);
std::uint32_t __fastcall LobbyPlayerVector_InsertAt(VectorBase* self, void* edx, std::uint32_t index, std::uint32_t value);
std::uint32_t __fastcall PrivateChatVector_InsertAt(VectorBase* self, void* edx, std::uint32_t index,
                                                    std::uint32_t value);
std::uint32_t __fastcall SocketAddressVector_InsertAt(VectorBase* self, void* edx, std::uint32_t index,
                                                      std::uint32_t value);

namespace {

constexpr std::uintptr_t kErrorHook = 0x0059f200;        // the library's error hook (empty)
constexpr std::uintptr_t kGroupAssign = 0x005db590;      // LobbyClient::CGroup::operator=
constexpr std::uintptr_t kPrivateChatAssign = 0x005dc7a0; // LobbyClient::CPrivateChat::operator=
constexpr std::uintptr_t kAddressCopy = 0x005ecd50;      // Lobby::CSocketAddress(const CSocketAddress&)
constexpr std::uintptr_t kPlayerCopy = 0x005da0a0;       // LobbyClient::CPlayer(const CPlayer&)
constexpr std::uintptr_t kPlayerAssign = 0x005da500;     // LobbyClient::CPlayer::operator=
constexpr std::uintptr_t kPrivateChatCopy = 0x005dc660;  // LobbyClient::CPrivateChat(const CPrivateChat&)
constexpr std::uintptr_t kAddressAssign = 0x005ed590;    // the address record's operator=
constexpr std::uintptr_t kAddressDeleting = 0x005e04c0;  // CSocketAddress's deleting destructor
constexpr std::uint32_t kPlayerSize = 0x54;
constexpr std::uintptr_t kPrivateChatConstruct = 0x005dc4e0;  // LobbyClient::CPrivateChat::CPrivateChat()
constexpr std::uintptr_t kPrivateChatDestroy = 0x005dc6f0;    // LobbyClient::CPrivateChat::~CPrivateChat
constexpr int kSlotFindWithIndex = 3;      // the sorted vector's base_find_with_index(value, mode, int* index)
constexpr std::uint32_t kFindModeIndex = 1;
constexpr std::uintptr_t kResizeAddresses = 0x005deca0;  // the bare resizes the index checks call
constexpr std::uintptr_t kResize5df470 = 0x005df470;
constexpr std::uintptr_t kResize5e1460 = 0x005e1460;
constexpr std::uint32_t kGroupSize = 0x11c;
constexpr std::uint32_t kPrivateChatSize = 0x17c;
constexpr std::uint32_t kAddressSize = 0x24;
constexpr std::uint32_t kDwordSize = 4;
constexpr int kSlotDeletingDestructor = 0;  // the elements' vtable
constexpr int kSlotClear = 1;               // the vector's vtable slot 1 (+4), called with 0

using This1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

std::uint32_t ErrorHook(VectorBase* self) {
    return watcom::ErrorHook(self);
}

std::uint32_t Element(const VectorBase* self, std::int32_t index, std::uint32_t size) {
    return self->data + static_cast<std::uint32_t>(index) * size;
}

std::uint32_t CallVirtual(std::uint32_t object, int slot, std::uint32_t argument) {
    const auto* const vtable = *reinterpret_cast<const std::uintptr_t* const*>(static_cast<std::uintptr_t>(object));
    return reinterpret_cast<This1Fn>(vtable[slot])(reinterpret_cast<void*>(static_cast<std::uintptr_t>(object)),
                                                   nullptr, argument);
}

// The shift and the destruction of the last element; EAX of the original:
// the new filled.
std::uint32_t RemoveElement(VectorBase* self, std::int32_t index, std::uint32_t size, This1Fn assign) {
    for (std::int32_t i = index; i < static_cast<std::int32_t>(self->length) - 1; ++i) {
        assign(reinterpret_cast<void*>(static_cast<std::uintptr_t>(Element(self, i, size))), nullptr,
               Element(self, i + 1, size));
    }
    CallVirtual(Element(self, static_cast<std::int32_t>(self->length) - 1, size), kSlotDeletingDestructor, 0);
    self->length -= 1;
    self->filled -= 1;
    return static_cast<std::uint32_t>(self->filled);
}

std::uint32_t CheckIndex(VectorBase* self, std::int32_t index, This1Fn bareResize) {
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
    CallVirtual(reinterpret_cast<std::uintptr_t>(self), kSlotClear, 0);
    self->length = 1;
    return 0;
}

void CopyDword(std::uint32_t to, std::uint32_t from) {
    std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(to)),
                reinterpret_cast<const void*>(static_cast<std::uintptr_t>(from)), kDwordSize);
}

void CopyAddress(std::uint32_t to, std::uint32_t from) {
    S3RE_CALL(kAddressCopy, game::Lobby_CSocketAddress_Copy)(reinterpret_cast<game::lobby::SocketAddress*>(to), nullptr,
        reinterpret_cast<const game::lobby::SocketAddress*>(from));
}

// The copy part (no vtable, the old block not freed).
template <typename CopyElement>
std::uint32_t CopyPart(VectorBase* self, const VectorBase* from, std::uint32_t size, CopyElement copyElement) {
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(self->capacity) <= 0) {
        self->data = 0;
        return self->capacity;
    }
    self->data = reinterpret_cast<std::uintptr_t>(msvc6::GameOperatorNew(self->capacity * size));
    if (self->data == 0) {
        self->filled = 0;
        self->capacity = 0;
        ErrorHook(self);
        return 0;  // the hook is a bare ret: EAX stays operator new's 0
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        const std::uint32_t to = Element(self, i, size);
        if (to != 0) {
            copyElement(to, Element(from, i, size));
        }
    }
    return static_cast<std::uint32_t>(self->filled);
}

// An element type of the insertions: size, copy constructor, operator=
// and its deleting destructor (0: through the vtable slot 0).
struct ElementType {
    std::uint32_t size;
    This1Fn copy;
    This1Fn assign;
    This1Fn deleting;
};

const ElementType kPlayerElement{kPlayerSize, S3RE_CALL_AS(kPlayerCopy, game::LobbyClient_CPlayer_Copy, This1Fn),
                                 S3RE_CALL_AS(kPlayerAssign, game::LobbyClient_CPlayer_Assign, This1Fn), nullptr};
const ElementType kPrivateChatElement{
    kPrivateChatSize, S3RE_CALL_AS(kPrivateChatCopy, game::LobbyClient_CPrivateChat_Copy, This1Fn),
    S3RE_CALL_AS(kPrivateChatAssign, game::LobbyClient_CPrivateChat_Assign, This1Fn), nullptr};
const ElementType kAddressElement{kAddressSize, S3RE_CALL_AS(kAddressCopy, game::Lobby_CSocketAddress_Copy, This1Fn),
                                  S3RE_CALL_AS(kAddressAssign, game::LobbyRecord_Assign_5ed590, This1Fn),
                                  S3RE_CALL_AS(kAddressDeleting, msvc6::ScalarDeletingDestructor_5e04c0, This1Fn)};

void CallOn(This1Fn fn, std::uint32_t object, std::uint32_t argument) {
    fn(reinterpret_cast<void*>(static_cast<std::uintptr_t>(object)), nullptr, argument);
}

// The growth of a full vector; false: EAX = 0.
bool GrowForInsert(VectorBase* self, const ElementType& type) {
    ErrorHook(self);
    if (self->grow == 0) {
        return false;
    }
    const std::uint32_t capacity = self->grow + self->capacity;
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(capacity) ? self->filled
                                                                                  : static_cast<std::int32_t>(capacity);
    std::uint32_t block = 0;
    if (capacity != 0) {
        block = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(msvc6::GameOperatorNew(capacity * type.size)));
        if (block == 0) {
            ErrorHook(self);
            return false;
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            const std::uint32_t to = block + static_cast<std::uint32_t>(i) * type.size;
            if (to != 0) {
                CallOn(type.copy, to, Element(self, i, type.size));
            }
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        if (type.deleting != nullptr) {
            CallOn(type.deleting, Element(self, i, type.size), 0);
        } else {
            CallVirtual(Element(self, i, type.size), kSlotDeletingDestructor, 0);
        }
    }
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(self->data)));
    self->filled = keep;
    self->data = block;
    self->capacity = capacity;
    if (self->length > capacity) {
        self->length = capacity;
    }
    return true;
}

std::uint32_t InsertAt(VectorBase* self, std::int32_t index, std::uint32_t value, const ElementType& type) {
    if (index > static_cast<std::int32_t>(self->length)) {
        ErrorHook(self);
        index = static_cast<std::int32_t>(self->length);
    } else if (index < 0) {
        ErrorHook(self);
        index = 0;
    }
    if (self->length == self->capacity && !GrowForInsert(self, type)) {
        return 0;
    }
    const auto length = static_cast<std::int32_t>(self->length);
    if (index == length) {
        const std::uint32_t at = Element(self, index, type.size);
        if (at != 0) {
            CallOn(type.copy, at, value);
        }
    } else {
        const std::uint32_t end = Element(self, length, type.size);
        if (end != 0) {
            CallOn(type.copy, end, end - type.size);
        }
        for (std::int32_t j = length - 2; j >= index; --j) {
            CallOn(type.assign, Element(self, j + 1, type.size), Element(self, j, type.size));
        }
        CallOn(type.assign, Element(self, index, type.size), value);
    }
    self->length += 1;
    self->filled += 1;
    return 1;
}

// The default result: a local CPrivateChat assigned to the result.
void AssignDefaultChat(std::uint32_t result) {
    std::uint8_t local[kPrivateChatSize];
    const auto localAddress = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(local));
    S3RE_CALL(kPrivateChatConstruct, game::LobbyClient_CPrivateChat_Construct)(reinterpret_cast<game::lobby::PrivateChat*>(local), nullptr);
    __try {
        CallOn(S3RE_CALL_AS(kPrivateChatAssign, game::LobbyClient_CPrivateChat_Assign, This1Fn), result, localAddress);
    } __finally {
        S3RE_CALL(kPrivateChatDestroy, game::LobbyClient_CPrivateChat_Destroy)(reinterpret_cast<game::lobby::PrivateChat*>(local), nullptr);
    }
}

const VectorBase* AsVector(std::uint32_t address) {
    return reinterpret_cast<const VectorBase*>(static_cast<std::uintptr_t>(address));
}

}  // namespace

S3RE_HOOK(0x005e0730, GroupVector_RemoveAt, decltype(&GroupVector_RemoveAt), Original_GroupVector_RemoveAt, GroupVector_RemoveAt);

// Purpose: removes a group from a vector of lobby groups.
std::uint32_t __fastcall GroupVector_RemoveAt(VectorBase* self, void* /*edx*/, std::uint32_t index) {
    return RemoveElement(self, static_cast<std::int32_t>(index), kGroupSize,
                         S3RE_CALL_AS(kGroupAssign, game::LobbyClient_CGroup_Assign, This1Fn));
}

S3RE_HOOK(0x005e0a30, PrivateChatVector_RemoveAt, decltype(&PrivateChatVector_RemoveAt), Original_PrivateChatVector_RemoveAt,
          PrivateChatVector_RemoveAt);

// Purpose: removes a private chat from the session's vector of private
// chats.
std::uint32_t __fastcall PrivateChatVector_RemoveAt(VectorBase* self, void* /*edx*/, std::uint32_t index) {
    return RemoveElement(self, static_cast<std::int32_t>(index), kPrivateChatSize,
                         S3RE_CALL_AS(kPrivateChatAssign, game::LobbyClient_CPrivateChat_Assign, This1Fn));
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
    RemoveElement(self, at, kPrivateChatSize,
                  S3RE_CALL_AS(kPrivateChatAssign, game::LobbyClient_CPrivateChat_Assign, This1Fn));
    return 1;
}

S3RE_HOOK(0x005dee90, SocketAddressVector_CheckIndex, decltype(&SocketAddressVector_CheckIndex), Original_SocketAddressVector_CheckIndex,
          SocketAddressVector_CheckIndex);

// Purpose: the library's index check of a vector of socket addresses (an
// empty vector gets a first element).
std::uint32_t __fastcall SocketAddressVector_CheckIndex(VectorBase* self, void* /*edx*/, std::uint32_t index) {
    return CheckIndex(self, static_cast<std::int32_t>(index),
                      S3RE_CALL_AS(kResizeAddresses, SocketAddressVector_BareResize, This1Fn));
}

S3RE_HOOK(0x005df6b0, LobbyVector_CheckIndex_5df6b0, decltype(&LobbyVector_CheckIndex_5df6b0), Original_LobbyVector_CheckIndex_5df6b0,
          LobbyVector_CheckIndex_5df6b0);

// Purpose: the library's index check of a lobby vector (element type not
// identified).
std::uint32_t __fastcall LobbyVector_CheckIndex_5df6b0(VectorBase* self, void* /*edx*/, std::uint32_t index) {
    return CheckIndex(self, static_cast<std::int32_t>(index),
                      S3RE_CALL_AS(kResize5df470, LobbyPairVector_BareResize, This1Fn));
}

S3RE_HOOK(0x005e00e0, LobbyVector_CheckIndex_5e00e0, decltype(&LobbyVector_CheckIndex_5e00e0), Original_LobbyVector_CheckIndex_5e00e0,
          LobbyVector_CheckIndex_5e00e0);

// Purpose: the library's index check of a lobby vector (element type not
// identified).
std::uint32_t __fastcall LobbyVector_CheckIndex_5e00e0(VectorBase* self, void* /*edx*/, std::uint32_t index) {
    return CheckIndex(self, static_cast<std::int32_t>(index),
                      S3RE_CALL_AS(kResize5e1460, LobbyPairVector_BareResize, This1Fn));
}

S3RE_HOOK(0x005de1a0, DwordVector_AssignFull_5de1a0, decltype(&DwordVector_AssignFull_5de1a0), Original_DwordVector_AssignFull_5de1a0,
          DwordVector_AssignFull_5de1a0);

// Purpose: assignment of a vector of dwords (lobby protocol code).
std::uint32_t __fastcall DwordVector_AssignFull_5de1a0(VectorBase* self, void* /*edx*/, std::uint32_t other) {
    const VectorBase* const from = AsVector(other);
    if (from == self) {
        return 0;  // the original leaves the caller's EAX
    }
    const std::int32_t keep = self->filled < 0 ? self->filled : 0;
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(self->data)));
    self->filled = keep;
    self->data = 0;
    self->capacity = 0;
    if (self->length != 0) {
        self->length = 0;
    }
    CopyPart(self, from, kDwordSize, CopyDword);
    self->grow = from->grow;
    if (self->data == 0) {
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
std::uint32_t __fastcall SocketAddressVector_CopyPart(VectorBase* self, void* /*edx*/, std::uint32_t other) {
    return CopyPart(self, AsVector(other), kAddressSize, CopyAddress);
}

S3RE_HOOK(0x005e04e0, LobbyPlayerVector_InsertAt, decltype(&LobbyPlayerVector_InsertAt), Original_PlayerVector_InsertAt, LobbyPlayerVector_InsertAt);

// Purpose: inserts a player record into a vector of lobby players.
std::uint32_t __fastcall LobbyPlayerVector_InsertAt(VectorBase* self, void* /*edx*/, std::uint32_t index,
                                               std::uint32_t value) {
    return InsertAt(self, static_cast<std::int32_t>(index), value, kPlayerElement);
}

S3RE_HOOK(0x005df950, PrivateChatVector_InsertAt, decltype(&PrivateChatVector_InsertAt), Original_PrivateChatVector_InsertAt,
          PrivateChatVector_InsertAt);

// Purpose: inserts a private chat into a vector of private chats.
std::uint32_t __fastcall PrivateChatVector_InsertAt(VectorBase* self, void* /*edx*/, std::uint32_t index,
                                                    std::uint32_t value) {
    return InsertAt(self, static_cast<std::int32_t>(index), value, kPrivateChatElement);
}

S3RE_HOOK(0x005def20, SocketAddressVector_InsertAt, decltype(&SocketAddressVector_InsertAt), Original_SocketAddressVector_InsertAt,
          SocketAddressVector_InsertAt);

// Purpose: inserts a socket address into a vector of addresses.
std::uint32_t __fastcall SocketAddressVector_InsertAt(VectorBase* self, void* /*edx*/, std::uint32_t index,
                                                      std::uint32_t value) {
    return InsertAt(self, static_cast<std::int32_t>(index), value, kAddressElement);
}

S3RE_HOOK(0x005dfbe0, PrivateChatVector_Find, decltype(&PrivateChatVector_Find), Original_PrivateChatVector_Find,
          PrivateChatVector_Find);

// Purpose: looks up a private chat in a sorted vector; a copy of it, or an
// empty chat when it isn't there.
std::uint32_t __fastcall PrivateChatVector_Find(VectorBase* self, void* /*edx*/, std::uint32_t value,
                                                std::uint32_t result) {
    std::int32_t index = 0;
    if (self->length != 0) {
        using FindFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t value, std::uint32_t mode,
                                                  std::int32_t* index);
        const auto* const vtable = *reinterpret_cast<const std::uintptr_t* const*>(self);
        if (reinterpret_cast<FindFn>(vtable[kSlotFindWithIndex])(self, nullptr, value, kFindModeIndex, &index) != 0) {
            CallOn(S3RE_CALL_AS(kPrivateChatAssign, game::LobbyClient_CPrivateChat_Assign, This1Fn), result,
                   Element(self, index, kPrivateChatSize));
            return 1;
        }
    }
    AssignDefaultChat(result);
    return 0;
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyVectorMembers: each function on a vector at the start of a 0x4000-
// byte world (random fields: lengths and filled small or odd, capacity
// sometimes 0 or negative) whose block is in the world (+0x100; elements
// with random bytes and a fake vtable whose slot 0 records), the other
// vector at +0x40. Stubs record the element operator= / copy constructor,
// the bare resizes (their result random; on success capacity set) and the
// error hook; the vector's own vtable is the fake one too. Operator new
// / delete are the game's. Compared: EAX (except other == this for the
// dword assignment), the calls (addresses relative to the world), the
// vector fields (block addresses as "in the world / not"), the world
// bytes outside the fields.

namespace {

constexpr std::uint32_t kWorldBytes = 0x4000;
constexpr std::uint32_t kOtherAt = 0x40;
constexpr std::uint32_t kBlockAt = 0x100;

enum : int {
    kOpRemoveGroup,
    kOpRemoveChat,
    kOpRemoveChecked,
    kOpCheck1,
    kOpCheck2,
    kOpCheck3,
    kOpAssign,
    kOpCopy,
    kOps
};

struct Op {
    const char* name;
    LobbyVector1Fn original;
    LobbyVector1Fn ours;
};

std::uint8_t* g_base = nullptr;
std::uint32_t g_results[4];
std::vector<test::StubCall>* g_calls = nullptr;

std::uint32_t Relative(std::uint32_t value) {
    const auto base = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_base));
    return value - base < kWorldBytes ? value - base : value;
}

std::uintptr_t g_fakeVtable[2] = {};

std::uint32_t Log(std::uintptr_t callee, std::uint32_t self, const std::uint32_t* a, int count, std::uint32_t result) {
    test::StubCall call{callee, self, {}};
    for (int k = 0; k < count; ++k) {
        call.args[k] = Relative(a[k]);
    }
    g_calls->push_back(call);
    return result;
}

std::uint32_t __fastcall FakeSlot0(void* self, void*, std::uint32_t a) {
    return Log(0xF0, Relative(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self))), &a, 1, g_results[2]);
}

std::uint32_t __fastcall FakeSlot1(void* self, void*, std::uint32_t a) {
    return Log(0xF1, Relative(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self))), &a, 1, g_results[3]);
}

// A bare resize: logged; succeeds (capacity = n) or fails by the case.
std::uint32_t StubResize(std::uintptr_t callee, game::CGameData* /*world*/, std::uint32_t self, const std::uint32_t* a) {
    Log(callee, self, a, 1, 0);
    if ((g_results[1] & 1) == 0) {
        return 0;
    }
    auto* const vector = reinterpret_cast<VectorBase*>(g_base + self);  // self: relative to the test's world
    vector->capacity = a[0];
    return 1;
}

struct Run {
    std::uint32_t eax = 0;
    std::vector<test::StubCall> calls;
    std::vector<std::uint32_t> fields;
    std::vector<std::uint8_t> world;
};

Run RunOne(LobbyVector1Fn fn, int op, const std::vector<std::uint8_t>& start, std::uint32_t argument,
           bool aliased) {
    Run run;
    static std::vector<std::uint8_t> scratch;
    scratch = start;
    g_base = scratch.data();
    g_calls = &run.calls;
    g_fakeVtable[0] = reinterpret_cast<std::uintptr_t>(&FakeSlot0);
    g_fakeVtable[1] = reinterpret_cast<std::uintptr_t>(&FakeSlot1);
    auto* const self = reinterpret_cast<VectorBase*>(g_base);
    auto* const other = reinterpret_cast<VectorBase*>(g_base + kOtherAt);
    const auto worldWord = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_base));
    self->vtable = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_fakeVtable));
    // Blocks: in the world for the removals and checks; for the copies the
    // other's block in the world, ours freed by the assignment: a heap block.
    self->data = worldWord + kBlockAt;
    other->data = worldWord + kBlockAt;
    if (op == kOpAssign) {
        self->data = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(msvc6::GameOperatorNew(8)));
    }
    for (std::uint32_t at = kBlockAt; at + 4 <= kWorldBytes; at += 4) {
        // Element vtables: every dword that could be an element start.
        if ((op <= kOpRemoveChecked) && ((at - kBlockAt) % (op == kOpRemoveGroup ? kGroupSize : kPrivateChatSize)) == 0) {
            std::memcpy(g_base + at, &self->vtable, 4);
        }
    }
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<game::CGameData*>(g_base));
        using A = const std::uint32_t*;
        // Every call goes into one log (with the fake vtables' calls).
        stubs.Install<1, kGroupAssign>([](game::CGameData*, std::uint32_t self, A a) {
            return Log(kGroupAssign, self, a, 1, g_results[0]);
        });
        stubs.Install<1, kPrivateChatAssign>([](game::CGameData*, std::uint32_t self, A a) {
            return Log(kPrivateChatAssign, self, a, 1, g_results[0]);
        });
        stubs.Install<1, kAddressCopy>([](game::CGameData*, std::uint32_t self, A a) {
            // The destination: an offset in the vector's new block.
            const auto* const vector = reinterpret_cast<const VectorBase*>(g_base);
            const auto absolute = self + static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_base));
            // The source likewise when the vector copies itself.
            std::uint32_t source = a[0];
            if (Relative(source) >= kWorldBytes) {
                source = source - vector->data + kWorldBytes;
            }
            return Log(kAddressCopy, absolute - vector->data, &source, 1, g_results[0]);
        });
        stubs.Install<0, kErrorHook>([](game::CGameData*, std::uint32_t self, A a) {
            return Log(kErrorHook, self, a, 0, 0);  // a bare ret: EAX unchanged (0 where it matters)
        });
        stubs.Install<1, kResizeAddresses>([](game::CGameData* world, std::uint32_t self, A a) {
            return StubResize(kResizeAddresses, world, self, a);
        });
        stubs.Install<1, kResize5df470>([](game::CGameData* world, std::uint32_t self, A a) {
            return StubResize(kResize5df470, world, self, a);
        });
        stubs.Install<1, kResize5e1460>([](game::CGameData* world, std::uint32_t self, A a) {
            return StubResize(kResize5e1460, world, self, a);
        });
        const std::uint32_t arg = op == kOpAssign || op == kOpCopy ? (aliased ? worldWord : worldWord + kOtherAt) : argument;
        run.eax = fn(self, nullptr, arg);
    }
    for (VectorBase* v : {self, other}) {
        const std::uint32_t data = Relative(v->data);
        run.fields.insert(run.fields.end(), {v->unk04, data < kWorldBytes ? data : (v->data != 0 ? 1u : 0u),
                                             v->capacity, static_cast<std::uint32_t>(v->filled), v->length, v->grow});
        // The copied block's contents.
        if (data >= kWorldBytes && v->data != 0 && op == kOpAssign && !aliased && v->filled > 0 && v->filled < 64) {
            const auto* words = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(v->data));
            run.fields.insert(run.fields.end(), words, words + v->filled);
        }
        std::memset(v, 0, sizeof(VectorBase));
    }
    run.eax = Relative(run.eax);
    run.world = scratch;
    return run;
}

void Compare(test::Context& ctx, const Op* ops, int cases, int onlyOp) {
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        const int op = onlyOp >= 0 ? onlyOp : static_cast<int>(rng.Below(kOps));
        for (VectorBase* v : {reinterpret_cast<VectorBase*>(start.data()),
                              reinterpret_cast<VectorBase*>(start.data() + kOtherAt)}) {
            static constexpr std::uint32_t kSmall[] = {0, 0, 1, 2, 3, 5, 8, 0xffffffff, 0x80000000};
            v->length = rng.Chance(3, 4) ? rng.Below(9) : kSmall[rng.Below(std::size(kSmall))];
            v->filled = static_cast<std::int32_t>(rng.Chance(3, 4) ? rng.Below(9) : kSmall[rng.Below(std::size(kSmall))]);
            v->capacity = rng.Chance(3, 4) ? rng.Below(12) : kSmall[rng.Below(std::size(kSmall))];
            if (op == kOpCopy || op == kOpAssign) {
                // Allocations stay small: the other's capacity and filled
                // below the elements in the world block.
                v->capacity = rng.Chance(1, 8) ? 0u - rng.Below(3) : rng.Below(20);
                v->filled = static_cast<std::int32_t>(rng.Chance(1, 8) ? 0u - rng.Below(3) : rng.Below(20));
                if (op == kOpAssign && static_cast<std::int32_t>(v->capacity) > 0 &&
                    v->filled > static_cast<std::int32_t>(v->capacity)) {
                    // The dword assignment copies `filled` elements into a
                    // fresh game heap block of `capacity`: more would write
                    // past it and corrupt the game's real CRT heap (the
                    // address copy's elements are stubs, no writes).
                    v->filled = static_cast<std::int32_t>(rng.Below(v->capacity + 1));
                }
            }
            if (op <= kOpRemoveChecked && v->length == 0x80000000) {
                v->length = 4;  // the removals have no check: the block holds up to 9 elements
            }
            if (op <= kOpRemoveChecked && v->length > 9) {
                v->length = rng.Below(9);
            }
        }
        if (op == kOpRemoveGroup || op == kOpRemoveChat) {
            auto* const v = reinterpret_cast<VectorBase*>(start.data());
            if (v->length == 0) {
                v->length = 1;
            }
        }
        for (auto& r : g_results) {
            r = rng.Next32();
        }
        std::uint32_t argument = rng.Below(10);
        if (rng.Chance(1, 6)) {
            argument = 0u - rng.Below(3);
        }
        if (op == kOpRemoveGroup || op == kOpRemoveChat) {
            argument = rng.Below(reinterpret_cast<VectorBase*>(start.data())->length);
        }
        const bool aliased = rng.Chance(1, 8);
        const Run a = RunOne(ops[op].original, op, start, argument, aliased);
        const Run b = RunOne(ops[op].ours, op, start, argument, aliased);
        bool same = true;
        if (!(op == kOpAssign && aliased)) {
            same &= S3RE_EXPECT_EQ(a.eax, b.eax);
        }
        same &= S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT(a.fields == b.fields);
        same &= S3RE_EXPECT(a.world == b.world);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  %s case %d: argument %u, aliased %d, %zu / %zu calls", ops[op].name, n,
                     argument, aliased ? 1 : 0, a.calls.size(), b.calls.size());
            return;
        }
    }
}

#define S3RE_OP(fn) {#fn, Original_##fn, &fn}

// Wrong: the last element destroyed before the shift.
std::uint32_t __fastcall WrongRemove(VectorBase* self, void* /*edx*/, std::uint32_t index) {
    CallVirtual(Element(self, static_cast<std::int32_t>(self->length) - 1, kGroupSize), kSlotDeletingDestructor, 0);
    for (std::int32_t i = static_cast<std::int32_t>(index); i < static_cast<std::int32_t>(self->length) - 1; ++i) {
        (reinterpret_cast<game::lobby::Group*>(Element(self, i, kGroupSize)))->Assign(reinterpret_cast<const s3re::game::lobby::Group*>(Element(self, i + 1, kGroupSize)));
    }
    self->length -= 1;
    self->filled -= 1;
    return static_cast<std::uint32_t>(self->filled);
}

}  // namespace

S3RE_TEST(LobbyVectorMembers_MatchOriginal) {
    const Op ops[kOps] = {S3RE_OP(GroupVector_RemoveAt),          S3RE_OP(PrivateChatVector_RemoveAt),
                          S3RE_OP(PrivateChatVector_RemoveAtChecked), S3RE_OP(SocketAddressVector_CheckIndex),
                          S3RE_OP(LobbyVector_CheckIndex_5df6b0),  S3RE_OP(LobbyVector_CheckIndex_5e00e0),
                          S3RE_OP(DwordVector_AssignFull_5de1a0),  S3RE_OP(SocketAddressVector_CopyPart)};
    Compare(ctx, ops, 4000, -1);
}

S3RE_TEST(LobbyVectorMembers_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Op ops[kOps] = {};
    ops[kOpRemoveGroup] = {"WrongRemove", Original_GroupVector_RemoveAt, &WrongRemove};
    Compare(probe, ops, 300, kOpRemoveGroup);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

#undef S3RE_OP

#if S3RE_WITH_TESTS
// LobbyVectorInsert: the three insertions on a vector in a 0x100-byte world
// (the value at +0x80) whose block is a heap block of `capacity` elements
// (at least one, and at least `filled`; the elements' vtables the fake
// one: slot 0 logged), with length at most the capacity, filled sometimes
// above it, grow often 0..3 (sometimes wrapping to a zero new capacity),
// the index
// random around the length. The copy constructors, operator= and the
// address's deleting destructor are logged stubs; the error hook too.
// Addresses in the log: in the world relative to it, in the old block as
// 0x10000 + offset, in the new block as 0x20000 + offset. Compared: EAX,
// the log, the fields (blocks as old / new / none), the world bytes.

namespace {

std::uint32_t g_oldBlock = 0;
std::uint32_t g_oldBytes = 0;
std::uint8_t* g_insertWorld = nullptr;
constexpr std::uint32_t kInsertWorldBytes = 0x100;
constexpr std::uint32_t kInsertValueAt = 0x80;

// After the run (newBlock: the vector's final block).
std::uint32_t Place(std::uint32_t address, std::uint32_t newBlock) {
    const auto world = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_insertWorld));
    if (address - world < kInsertWorldBytes) {
        return address - world;
    }
    if (address - g_oldBlock < g_oldBytes) {
        return 0x10000 + (address - g_oldBlock);
    }
    if (newBlock != g_oldBlock && newBlock != 0 && address - newBlock < 0x10000) {  // noqa-style: an address range
        return 0x20000 + (address - newBlock);
    }
    return address;
}

std::vector<test::StubCall>* g_insertCalls = nullptr;
std::uint32_t g_insertResult = 0;

std::uint32_t LogInsert(std::uintptr_t callee, std::uint32_t self, std::uint32_t argument) {
    g_insertCalls->push_back({callee, self, {argument}});  // placed after the run
    return g_insertResult;
}

std::uint32_t __fastcall InsertFakeSlot0(void* self, void*, std::uint32_t a) {
    return LogInsert(0xF0, static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self)), a);
}

std::uintptr_t g_insertVtable[1] = {};

struct InsertOp {
    const char* name;
    LobbyVector2Fn original;
    LobbyVector2Fn ours;
    std::uint32_t size;
};

struct InsertRun {
    std::uint32_t eax = 0;
    std::vector<test::StubCall> calls;
    std::vector<std::uint32_t> fields;
    std::vector<std::uint8_t> world;
};

InsertRun RunInsert(const InsertOp& op, LobbyVector2Fn fn, const std::vector<std::uint8_t>& start, std::uint32_t index) {
    InsertRun run;
    static std::vector<std::uint8_t> world;
    world = start;
    g_insertWorld = world.data();
    g_insertCalls = &run.calls;
    g_insertVtable[0] = reinterpret_cast<std::uintptr_t>(&InsertFakeSlot0);
    auto* const self = reinterpret_cast<VectorBase*>(world.data());
    std::uint32_t elements = self->capacity == 0 ? 1 : self->capacity;
    if (self->filled > static_cast<std::int32_t>(elements)) {
        elements = static_cast<std::uint32_t>(self->filled);
    }
    g_oldBytes = elements * op.size;
    auto* const block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(g_oldBytes));
    for (std::uint32_t k = 0; k < elements; ++k) {
        std::memset(block + k * op.size, 0x5a, op.size);
        const auto vtable = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_insertVtable));
        std::memcpy(block + k * op.size, &vtable, 4);
    }
    g_oldBlock = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(block));
    self->data = g_oldBlock;
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<game::CGameData*>(world.data()));
        using A = const std::uint32_t*;
#define S3RE_LOGGED(address)                                                                           \
    stubs.Install<1, address>([](game::CGameData* w, std::uint32_t self, A a) {                         \
        return LogInsert(address, self + static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(w)), \
                         a[0]);                                                                         \
    })
        S3RE_LOGGED(kPlayerCopy);
        S3RE_LOGGED(kPlayerAssign);
        S3RE_LOGGED(kPrivateChatCopy);
        S3RE_LOGGED(kPrivateChatAssign);
        S3RE_LOGGED(kAddressCopy);
        S3RE_LOGGED(kAddressAssign);
        S3RE_LOGGED(kAddressDeleting);
#undef S3RE_LOGGED
        stubs.Install<0, kErrorHook>([](game::CGameData* w, std::uint32_t self, A) {
            LogInsert(kErrorHook, self + static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(w)), 0);
            return 0u;
        });
        const auto value = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world.data() + kInsertValueAt));
        run.eax = fn(self, nullptr, index, value);
    }
    for (auto& call : run.calls) {
        call.self = Place(call.self, self->data);
        call.args[0] = Place(call.args[0], self->data);
    }
    const std::uint32_t data = self->data == g_oldBlock ? 1u : (self->data == 0 ? 0u : 2u);
    run.fields = {data, self->capacity, static_cast<std::uint32_t>(self->filled), self->length, self->grow, self->unk04};
    std::memset(self, 0, sizeof(VectorBase));
    if (data == 1) {
        msvc6::GameOperatorDelete(block);  // not freed by the insertion
    }
    run.world = world;
    return run;
}

void CompareInserts(test::Context& ctx, const InsertOp* ops, int cases, int onlyOp) {
    std::vector<std::uint8_t> start(kInsertWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        const int op = onlyOp >= 0 ? onlyOp : static_cast<int>(rng.Below(3));
        auto* const v = reinterpret_cast<VectorBase*>(start.data());
        v->capacity = rng.Below(6);
        v->length = rng.Chance(1, 2) ? v->capacity : rng.Below(v->capacity + 1);
        v->filled = static_cast<std::int32_t>(rng.Chance(1, 2) ? v->length : rng.Below(v->capacity + 1));
        if (rng.Chance(1, 10)) {
            v->filled = -1;
        }
        v->grow = rng.Chance(1, 4) ? 0 : rng.Below(4);
        if (rng.Chance(1, 6)) {
            // A zero new capacity. (A smaller one makes the original write
            // past its new block, at addresses that may fall into the freed
            // old block: the emulator spec covers it.)
            v->grow = 0u - v->capacity;
        }
        if (rng.Chance(1, 8)) {
            v->filled = static_cast<std::int32_t>(v->capacity + rng.Below(3));  // more than the new capacity
        }
        g_insertResult = rng.Next32();
        std::uint32_t index = rng.Below(v->length + 2);
        if (rng.Chance(1, 8)) {
            index = 0u - 1 - rng.Below(2);
        }
        const InsertRun a = RunInsert(ops[op], ops[op].original, start, index);
        const InsertRun b = RunInsert(ops[op], ops[op].ours, start, index);
        bool same = S3RE_EXPECT_EQ(a.eax, b.eax);
        same &= S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT(a.fields == b.fields);
        same &= S3RE_EXPECT(a.world == b.world);
        if (!same) {
            for (std::size_t k = 0; k < a.calls.size() && k < b.calls.size(); ++k) {
                if (!(a.calls[k] == b.calls[k])) {
                    ctx.Fail(__FILE__, __LINE__, "    call %zu: %x %x %x / %x %x %x", k,
                             static_cast<unsigned>(a.calls[k].callee), a.calls[k].self, a.calls[k].args[0],
                             static_cast<unsigned>(b.calls[k].callee), b.calls[k].self, b.calls[k].args[0]);
                    break;
                }
            }
            ctx.Fail(__FILE__, __LINE__, "  %s case %d: index %d, capacity %u length %u filled %d grow %u, %zu / %zu calls",
                     ops[op].name, n, static_cast<int>(index), v->capacity, v->length, v->filled, v->grow,
                     a.calls.size(), b.calls.size());
            return;
        }
    }
}

// Wrong: the elements moved up from the index instead of from the end.
std::uint32_t __fastcall WrongInsert(VectorBase* self, void* /*edx*/, std::uint32_t index, std::uint32_t value) {
    const auto length = static_cast<std::int32_t>(self->length);
    const auto at = static_cast<std::int32_t>(index);
    if (self->length == self->capacity || at < 0 || at > length) {
        return InsertAt(self, at, value, kPlayerElement);
    }
    if (at == length) {
        CallOn(S3RE_CALL_AS(kPlayerCopy, game::LobbyClient_CPlayer_Copy, This1Fn), Element(self, at, kPlayerSize),
               value);
    } else {
        CallOn(S3RE_CALL_AS(kPlayerCopy, game::LobbyClient_CPlayer_Copy, This1Fn), Element(self, length, kPlayerSize),
               Element(self, length - 1, kPlayerSize));
        for (std::int32_t j = at; j <= length - 2; ++j) {
            CallOn(S3RE_CALL_AS(kPlayerAssign, game::LobbyClient_CPlayer_Assign, This1Fn),
                   Element(self, j + 1, kPlayerSize), Element(self, j, kPlayerSize));
        }
        CallOn(S3RE_CALL_AS(kPlayerAssign, game::LobbyClient_CPlayer_Assign, This1Fn), Element(self, at, kPlayerSize),
               value);
    }
    self->length += 1;
    self->filled += 1;
    return 1;
}

}  // namespace

S3RE_TEST(LobbyVectorInsert_MatchOriginal) {
    const InsertOp ops[3] = {
        {"LobbyPlayerVector_InsertAt", Original_PlayerVector_InsertAt, &LobbyPlayerVector_InsertAt, kPlayerSize},
        {"PrivateChatVector_InsertAt", Original_PrivateChatVector_InsertAt, &PrivateChatVector_InsertAt,
         kPrivateChatSize},
        {"SocketAddressVector_InsertAt", Original_SocketAddressVector_InsertAt, &SocketAddressVector_InsertAt,
         kAddressSize}};
    CompareInserts(ctx, ops, 3000, -1);
}

S3RE_TEST(LobbyVectorInsert_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    const InsertOp ops[1] = {{"WrongInsert", Original_PlayerVector_InsertAt, &WrongInsert, kPlayerSize}};
    CompareInserts(probe, ops, 300, 0);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom

// LobbyVectorFind: the find on a vector in a 0x2000-byte world (its block
// at +0x100), the value at +0x40 and the result at +0x80; the vtable's
// slot 3 a fake that logs, writes a random index (within the length) and
// returns a random result; the CPrivateChat constructor, operator= and
// destructor logged stubs (operator= sometimes throws). Addresses in the
// log: relative in the world, "local" (1) otherwise. Compared: EAX, whether
// it threw, the log, the world.
namespace s3re::watcom {
#if S3RE_WITH_TESTS
namespace {

constexpr std::uint32_t kFindWorldBytes = 0x2000;
std::uint8_t* g_findWorld = nullptr;
std::vector<test::StubCall>* g_findCalls = nullptr;
std::uint32_t g_findIndex = 0;
std::uint32_t g_findFound = 0;
bool g_findThrows = false;

std::uint32_t FindPlace(std::uint32_t address) {
    const auto world = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_findWorld));
    return address - world < kFindWorldBytes ? address - world : 1;
}

std::uint32_t __fastcall FindSlot(void* self, void*, std::uint32_t value, std::uint32_t mode, std::int32_t* index) {
    const auto at = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(index));
    g_findCalls->push_back({0xF3, FindPlace(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(self))),
                            {FindPlace(value), mode, FindPlace(at), static_cast<std::uint32_t>(*index)}});
    *index = static_cast<std::int32_t>(g_findIndex);
    return g_findFound;
}

std::uintptr_t g_findVtable[4] = {};

void* __fastcall FindDummyDelete(void* self, void*, std::uint32_t) { return self; }

void FindThrow() {
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&FindDummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    msvc6::ThrowObject(&thrown, game::throw_info::kCHResultPointer);
}

bool CallFind(LobbyVector2Fn fn, VectorBase* self, std::uint32_t value, std::uint32_t result, std::uint32_t* eax) {
    __try {
        *eax = fn(self, nullptr, value, result);
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
}

struct FindRun {
    std::uint32_t eax = 0;
    bool threw = false;
    std::vector<test::StubCall> calls;
    std::vector<std::uint8_t> world;
};

FindRun RunFind(LobbyVector2Fn fn, const std::vector<std::uint8_t>& start) {
    FindRun run;
    static std::vector<std::uint8_t> world;
    world = start;
    g_findWorld = world.data();
    g_findCalls = &run.calls;
    g_findVtable[3] = reinterpret_cast<std::uintptr_t>(&FindSlot);
    auto* const self = reinterpret_cast<VectorBase*>(world.data());
    const auto base = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(world.data()));
    self->vtable = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(g_findVtable));
    self->data = base + 0x100;
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<game::CGameData*>(world.data()));
        using A = const std::uint32_t*;
        stubs.Install<0, kPrivateChatConstruct>([](game::CGameData* w, std::uint32_t self, A) {
            const auto at = self + static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(w));
            g_findCalls->push_back({kPrivateChatConstruct, FindPlace(at), {}});
            return at;
        });
        stubs.Install<0, kPrivateChatDestroy>([](game::CGameData* w, std::uint32_t self, A) {
            const auto at = self + static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(w));
            g_findCalls->push_back({kPrivateChatDestroy, FindPlace(at), {}});
            return 0u;
        });
        stubs.Install<1, kPrivateChatAssign>([](game::CGameData* w, std::uint32_t self, A a) {
            const auto at = self + static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(w));
            g_findCalls->push_back({kPrivateChatAssign, FindPlace(at), {FindPlace(a[0])}});
            if (g_findThrows) {
                FindThrow();
            }
            return at;
        });
        run.threw = CallFind(fn, self, base + 0x40, base + 0x80, &run.eax);
    }
    std::memset(self, 0, sizeof(VectorBase));
    run.world = world;
    return run;
}

// Wrong: the index ignored (always the first element).
std::uint32_t __fastcall WrongFind(VectorBase* self, void* /*edx*/, std::uint32_t value, std::uint32_t result) {
    std::int32_t index = 0;
    if (self->length != 0) {
        using FindFn = std::uint32_t(__fastcall*)(void*, void*, std::uint32_t, std::uint32_t, std::int32_t*);
        const auto* const vtable = *reinterpret_cast<const std::uintptr_t* const*>(self);
        if (reinterpret_cast<FindFn>(vtable[kSlotFindWithIndex])(self, nullptr, value, kFindModeIndex, &index) != 0) {
            CallOn(S3RE_CALL_AS(kPrivateChatAssign, game::LobbyClient_CPrivateChat_Assign, This1Fn), result,
                   self->data);
            return 1;
        }
    }
    AssignDefaultChat(result);
    return 0;
}

void CompareFind(test::Context& ctx, LobbyVector2Fn ours, int cases) {
    std::vector<std::uint8_t> start(kFindWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        auto* const v = reinterpret_cast<VectorBase*>(start.data());
        v->length = rng.Chance(1, 4) ? 0 : 1 + rng.Below(8);
        g_findIndex = v->length == 0 ? 0 : rng.Below(v->length);
        g_findFound = rng.Chance(1, 3) ? 0 : rng.Next32() | 1;
        g_findThrows = rng.Chance(1, 4);
        const FindRun a = RunFind(Original_PrivateChatVector_Find, start);
        const FindRun b = RunFind(ours, start);
        bool same = S3RE_EXPECT_EQ(a.threw, b.threw);
        if (!a.threw) {
            same &= S3RE_EXPECT_EQ(a.eax, b.eax);
        }
        same &= S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT(a.world == b.world);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: length %u, index %u, found %u, throws %d", n, v->length,
                     g_findIndex, g_findFound, g_findThrows ? 1 : 0);
            return;
        }
    }
}

}  // namespace

S3RE_TEST(LobbyVectorFind_MatchOriginal) { CompareFind(ctx, &PrivateChatVector_Find, 2000); }

S3RE_TEST(LobbyVectorFind_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareFind(probe, &WrongFind, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
