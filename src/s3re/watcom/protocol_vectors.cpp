// Watcom vector members of the lobby protocol's containers (Dirk\protocol.cpp
// and the unnamed code after it; session-r16). Layout in vector_base.h;
// thiscall; names are ours. The library's empty error hook 0x59f200 is left
// out (as everywhere in watcom/).
//
// The bare vectors' resize (n) ret 4, one copy of the template per element
// type: keep = min(filled, n) (signed); n != 0: a block of n * size bytes
// (operator new 0x61efb9; null: EAX 0, nothing changed), the first `keep`
// elements copy-constructed into it (destination null-checked); then each
// of the `filled` old elements destroyed through its vtable slot 0 (the
// deleting destructor with 0); the old block freed (also when null);
// filled = keep, data = the block, capacity = n. EAX = 1.
//   0x0060a1d0 WCValOrderedVector<Lobby::CLMGeneric> (0x14 bytes; the copy
//              constructor inlined: CMemoryBlock copy 0x600e40 of +4, then
//              the CLMGeneric vtable)
//   0x0060a820 a vector of Lobby::priv::CPlayerIndex (0xc bytes; copy
//              constructor 0x606630)
//   0x0060b2e0 a vector of Lobby::CLMMessageBlock (0x24 bytes; copy
//              constructor 0x601470)
// The checked index (IndexCheck, (index) ret 4) of the same vectors, the
// shared watcom::CheckedIndex with the resize above (called through its
// address) as resize(1):
//   0x0060a390 (CLMGeneric), 0x0060a940 (CPlayerIndex), 0x0060ae10
//   (CLMMessageBlock).
// WCValOrderedVector<Lobby::CLMGeneric>'s copy part (0x0060b0c0; (from) ret
//   4, no vtable stored, the old block not freed): +4, filled and capacity
//   from `from`; capacity > 0 (signed): a block of capacity * 0x14 bytes
//   (null: filled = capacity = 0, EAX 0), the `filled` elements copied
//   (filled and from's data re-read, destination null-checked; the inlined
//   CLMGeneric copy constructor); capacity <= 0: data = 0, EAX = capacity.
//   EAX otherwise: filled.
// WCValOrderedVector<Lobby::CLMGeneric>::insertAt (0x0060a420): (index, const
//   CLMGeneric* value) ret 8: an index above the length (signed) becomes the
//   length, a negative one 0. A full vector (length == capacity) grows by its
//   step (+0x18; 0: EAX 0) through the resize 0x60a1d0 (failing: EAX 0), the
//   length clamped to the new capacity. At the end: the value copied in
//   (the inlined CLMGeneric copy constructor, the address null-checked);
//   else the last element copied one up (the same), the CMemoryBlocks of
//   the elements length - 2 down to the index assigned one up (0x600e80) and
//   the value's assigned at the index. length and filled + 1. EAX = 1.
// The same insertAt with the bare resize inlined (the same as the resize
//   above with n = capacity + step) and the element's own copy constructor
//   and operator=: 0x0060a9d0 CPlayerIndex (0x606630, 0x606ae0), 0x0060aea0
//   CLMMessageBlock (0x601470, 0x601510).

#include "game/framework/virtuals.h"
#include "watcom/vector_base.h"
#include "game/net/protocol_layout.h"

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "msvc6/virtual_class.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h).
s3re::game::framework::CMemoryBlock* __fastcall Lobby_MemoryBlock_Copy(framework::CMemoryBlock* self, void*, const s3re::game::framework::CMemoryBlock* other);  // net/lobby_memory_block.cpp
s3re::game::framework::CMemoryBlock* __fastcall Lobby_MemoryBlock_Assign(framework::CMemoryBlock* self, void*,
                                                  const s3re::game::framework::CMemoryBlock* other);  // framework/framework_small.cpp
lobby_protocol::PlayerIndex* __fastcall Lobby_CPlayerIndex_Copy(lobby_protocol::PlayerIndex* selfPtr, void*,
                                         const s3re::game::lobby_protocol::PlayerIndex* otherPtr);  // net/protocol_player_index_copy.cpp
s3re::game::lobby_protocol::PlayerIndex* __fastcall Lobby_CPlayerIndex_Assign(s3re::game::lobby_protocol::PlayerIndex* selfPtr, void*,
                                           const s3re::game::lobby_protocol::PlayerIndex* otherPtr);  // net/protocol_player_index_copy.cpp
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_CLMMessageBlock_Copy(framework::CLMMessageBlock* self, void*,
                                                    const s3re::game::framework::CLMMessageBlock* other);  // framework/framework_small.cpp
s3re::game::framework::CLMMessageBlock* __fastcall Lobby_CLMMessageBlock_Assign(framework::CLMMessageBlock* self, void*,
                                                      const s3re::game::framework::CLMMessageBlock* other);  // net/protocol_messages.cpp
}  // namespace s3re::game

namespace s3re::watcom {

// Our replacements called here (S3RE_CALL, game/call.h; below).
std::uint32_t __fastcall LobbyMessageVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyPlayerIndexVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);
std::uint32_t __fastcall LobbyMessageBlockVector_BareResize(VectorBase* self, void* edx, std::uint32_t n);

namespace {

constexpr std::uintptr_t kMemoryBlockCopy = 0x00600e40;   // Lobby::CMemoryBlock copy constructor
constexpr std::uintptr_t kPlayerIndexCopy = 0x00606630;   // Lobby::priv::CPlayerIndex copy constructor
constexpr std::uintptr_t kMessageBlockCopy = 0x00601470;  // Lobby::CLMMessageBlock copy constructor
constexpr std::uintptr_t kGenericResize = 0x0060a1d0;
constexpr std::uintptr_t kPlayerIndexResize = 0x0060a820;
constexpr std::uintptr_t kMessageBlockResize = 0x0060b2e0;

constexpr std::uintptr_t kMemoryBlockAssign = 0x00600e80;  // Lobby::CMemoryBlock::Assign
constexpr std::uintptr_t kPlayerIndexAssign = 0x00606ae0;  // CPlayerIndex::operator= (0x606ae0)
constexpr std::uintptr_t kMessageBlockAssign = 0x00601510; // Lobby::CLMMessageBlock::operator=

using game::framework::CLMGeneric;
using game::framework::CLMMessageBlock;
using game::lobby_protocol::PlayerIndex;

// The element at index of a vector's block.
template <typename T>
T* ElementAt(const VectorBase* self, std::uint32_t index) {
    return static_cast<T*>(self->data) + index;
}

// The inlined CLMGeneric copy constructor.
void CopyGeneric(CLMGeneric* to, const CLMGeneric* from) {
    S3RE_CALL(kMemoryBlockCopy, game::Lobby_MemoryBlock_Copy)(to->block.get(), nullptr, from->block.get());
    ::new (to) CLMGeneric(CLMGeneric::BlockIsBuilt{});
}

void CopyPlayerIndex(PlayerIndex* to, const PlayerIndex* from) {
    S3RE_CALL(kPlayerIndexCopy, game::Lobby_CPlayerIndex_Copy)(to, nullptr, from);
}
void CopyMessageBlock(CLMMessageBlock* to, const CLMMessageBlock* from) {
    S3RE_CALL(kMessageBlockCopy, game::Lobby_CLMMessageBlock_Copy)(to, nullptr, from);
}

template <typename T>
std::uint32_t BareResize(VectorBase* self, std::uint32_t n, void (*copyElement)(T* to, const T* from)) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    T* block = nullptr;
    if (n != 0) {
        block = static_cast<T*>(msvc6::GameOperatorNew(n * sizeof(T)));
        if (block == nullptr) {
            return 0;
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            T* const to = block + i;
            if (to != nullptr) {
                copyElement(to, ElementAt<T>(self, static_cast<std::uint32_t>(i)));
            }
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        ElementAt<T>(self, static_cast<std::uint32_t>(i))->~T();
    }
    msvc6::GameOperatorDelete(self->data);
    self->filled = keep;
    self->data = block;
    self->capacity = n;
    return 1;
}

using IndexResizeFn = std::uint32_t(__fastcall*)(VectorBase*, void*, std::uint32_t);

std::uint32_t IndexCheck(VectorBase* self, std::int32_t index, IndexResizeFn resize) {
    return CheckedIndex(self, index, [&] { return resize(self, nullptr, 1); });
}

}  // namespace

// Purpose: Resizes a vector of lobby messages (the protocol's send and
// receive lists).
std::uint32_t __fastcall LobbyMessageVector_BareResize(VectorBase* self, void* /*edx*/, std::uint32_t n) {
    return BareResize(self, n, CopyGeneric);
}

// Purpose: Resizes the lobby protocol's vector of player index entries.
std::uint32_t __fastcall LobbyPlayerIndexVector_BareResize(VectorBase* self, void* /*edx*/, std::uint32_t n) {
    return BareResize(self, n, CopyPlayerIndex);
}

// Purpose: Resizes a vector of lobby message blocks.
std::uint32_t __fastcall LobbyMessageBlockVector_BareResize(VectorBase* self, void* /*edx*/, std::uint32_t n) {
    return BareResize(self, n, CopyMessageBlock);
}

// Purpose: The valid index nearest to `index` in a vector of lobby messages
// (an empty vector first gets one entry).
std::uint32_t __fastcall LobbyMessageVector_IndexCheck(VectorBase* self, void* /*edx*/, std::int32_t index) {
    return IndexCheck(self, index, S3RE_CALL(kGenericResize, LobbyMessageVector_BareResize));
}

// Purpose: The valid index nearest to `index` in the player index vector.
std::uint32_t __fastcall LobbyPlayerIndexVector_IndexCheck(VectorBase* self, void* /*edx*/, std::int32_t index) {
    return IndexCheck(self, index, S3RE_CALL(kPlayerIndexResize, LobbyPlayerIndexVector_BareResize));
}

// Purpose: The valid index nearest to `index` in a vector of message
// blocks.
std::uint32_t __fastcall LobbyMessageBlockVector_IndexCheck(VectorBase* self, void* /*edx*/, std::int32_t index) {
    return IndexCheck(self, index,
                      S3RE_CALL(kMessageBlockResize, LobbyMessageBlockVector_BareResize));
}

// Purpose: Copies a vector of lobby messages (the copy constructor's part
// after the vtable).
std::uint32_t __fastcall LobbyMessageVector_CopyPart(VectorBase* self, void* /*edx*/, const VectorBase* from) {
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(self->capacity) <= 0) {
        self->data = nullptr;
        return self->capacity;
    }
    self->data =
        msvc6::GameOperatorNew(self->capacity * sizeof(CLMGeneric));
    if (self->data == nullptr) {
        self->filled = 0;
        self->capacity = 0;
        return 0;
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        CLMGeneric* const to = ElementAt<CLMGeneric>(self, static_cast<std::uint32_t>(i));
        if (to != nullptr) {
            CopyGeneric(to, ElementAt<const CLMGeneric>(from, static_cast<std::uint32_t>(i)));
        }
    }
    return static_cast<std::uint32_t>(self->filled);
}

namespace {

// insertAt(index, value) of these vectors; `resize(n)` grows a full vector.
template <typename T, typename Resize>
std::uint32_t InsertAt(VectorBase* self, std::int32_t index, const T* value, void (*copyElement)(T* to, const T* from),
                       void (*assignElement)(T* to, const T* from), Resize resize) {
    if (index > static_cast<std::int32_t>(self->length)) {
        index = static_cast<std::int32_t>(self->length);
    } else if (index < 0) {
        index = 0;
    }
    if (self->length == self->capacity) {
        if (self->grow == 0) {
            return 0;
        }
        const std::uint32_t n = self->capacity + self->grow;
        if (resize(n) == 0) {
            return 0;
        }
        if (self->length > n) {
            self->length = n;
        }
    }
    const auto element = [self](std::uint32_t i) { return ElementAt<T>(self, i); };
    if (static_cast<std::uint32_t>(index) == self->length) {
        if (element(index) != nullptr) {
            copyElement(element(index), value);
        }
    } else {
        T* const end = element(self->length);
        if (end != nullptr) {
            copyElement(end, end - 1);
        }
        for (std::int32_t k = static_cast<std::int32_t>(self->length) - 2; k >= index; --k) {
            assignElement(element(k + 1), element(k));
        }
        assignElement(element(index), value);
    }
    ++self->length;
    ++self->filled;
    return 1;
}

// The inlined CLMGeneric operator= (its CMemoryBlock).
void AssignGeneric(CLMGeneric* to, const CLMGeneric* from) {
    S3RE_CALL(kMemoryBlockAssign, game::Lobby_MemoryBlock_Assign)(to->block.get(), nullptr, from->block.get());
}
void AssignPlayerIndex(PlayerIndex* to, const PlayerIndex* from) {
    S3RE_CALL(kPlayerIndexAssign, game::Lobby_CPlayerIndex_Assign)(to, nullptr, from);
}
void AssignMessageBlock(CLMMessageBlock* to, const CLMMessageBlock* from) {
    S3RE_CALL(kMessageBlockAssign, game::Lobby_CLMMessageBlock_Assign)(to, nullptr, from);
}

}  // namespace

// Purpose: Inserts a message into a vector of lobby messages (the
// protocol's send queue: CPlayerProtocol::Send).
std::uint32_t __fastcall LobbyMessageVector_InsertAt(VectorBase* self, void* /*edx*/, std::int32_t index,
                                                     const ::s3re::game::framework::CLMGeneric* value) {
    return InsertAt(self, index, value, CopyGeneric, AssignGeneric, [self](std::uint32_t n) {
        return S3RE_CALL(kGenericResize, LobbyMessageVector_BareResize)(self, nullptr, n);
    });
}

// Purpose: Inserts an entry into the lobby protocol's player index.
std::uint32_t __fastcall LobbyPlayerIndexVector_InsertAt(VectorBase* self, void* /*edx*/, std::int32_t index,
                                                         const ::s3re::game::lobby_protocol::PlayerIndex* value) {
    return InsertAt(self, index, value, CopyPlayerIndex, AssignPlayerIndex,
                    [self](std::uint32_t n) { return BareResize(self, n, CopyPlayerIndex); });
}

// Purpose: Inserts a block into a vector of message blocks.
std::uint32_t __fastcall LobbyMessageBlockVector_InsertAt(VectorBase* self, void* /*edx*/, std::int32_t index,
                                                          const ::s3re::game::framework::CLMMessageBlock* value) {
    return InsertAt(self, index, value, CopyMessageBlock, AssignMessageBlock,
                    [self](std::uint32_t n) { return BareResize(self, n, CopyMessageBlock); });
}

using VectorNFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t n);
S3RE_HOOK(0x0060a1d0, LobbyMessageVector_BareResize, decltype(&LobbyMessageVector_BareResize), Original_LobbyMessageVector_BareResize,
          LobbyMessageVector_BareResize);
S3RE_HOOK(0x0060a820, LobbyPlayerIndexVector_BareResize, decltype(&LobbyPlayerIndexVector_BareResize), Original_LobbyPlayerIndexVector_BareResize,
          LobbyPlayerIndexVector_BareResize);
S3RE_HOOK(0x0060b2e0, LobbyMessageBlockVector_BareResize, decltype(&LobbyMessageBlockVector_BareResize), Original_LobbyMessageBlockVector_BareResize,
          LobbyMessageBlockVector_BareResize);
S3RE_HOOK(0x0060a390, LobbyMessageVector_IndexCheck, decltype(&LobbyMessageVector_IndexCheck), Original_LobbyMessageVector_IndexCheck,
          LobbyMessageVector_IndexCheck);
S3RE_HOOK(0x0060a940, LobbyPlayerIndexVector_IndexCheck, decltype(&LobbyPlayerIndexVector_IndexCheck), Original_LobbyPlayerIndexVector_IndexCheck,
          LobbyPlayerIndexVector_IndexCheck);
S3RE_HOOK(0x0060ae10, LobbyMessageBlockVector_IndexCheck, decltype(&LobbyMessageBlockVector_IndexCheck),
          Original_LobbyMessageBlockVector_IndexCheck, LobbyMessageBlockVector_IndexCheck);
using VectorInsertFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::int32_t index, std::uint32_t value);
S3RE_HOOK(0x0060a420, LobbyMessageVector_InsertAt, decltype(&LobbyMessageVector_InsertAt), Original_LobbyMessageVector_InsertAt,
          LobbyMessageVector_InsertAt);
S3RE_HOOK(0x0060a9d0, LobbyPlayerIndexVector_InsertAt, decltype(&LobbyPlayerIndexVector_InsertAt), Original_LobbyPlayerIndexVector_InsertAt,
          LobbyPlayerIndexVector_InsertAt);
S3RE_HOOK(0x0060aea0, LobbyMessageBlockVector_InsertAt, decltype(&LobbyMessageBlockVector_InsertAt), Original_LobbyMessageBlockVector_InsertAt,
          LobbyMessageBlockVector_InsertAt);
using VectorCopyFn = decltype(&LobbyMessageVector_CopyPart);
S3RE_HOOK(0x0060b0c0, LobbyMessageVector_CopyPart, VectorCopyFn, Original_LobbyMessageVector_CopyPart,
          LobbyMessageVector_CopyPart);

}  // namespace s3re::watcom
