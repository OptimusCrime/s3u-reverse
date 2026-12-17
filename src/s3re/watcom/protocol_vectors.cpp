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

#include "watcom/vector_base.h"
#include "game/net/protocol_layout.h"

#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {
// Our replacements called here (S3RE_CALL, game/call.h); CallCopy calls them
// as Copy1Fn (S3RE_CALL_AS).
s3re::game::framework::CMemoryBlock* __fastcall Lobby_MemoryBlock_Copy(framework::CMemoryBlock* self, void*, const void* other);  // net/lobby_memory_block.cpp
s3re::game::framework::CMemoryBlock* __fastcall Lobby_MemoryBlock_Assign(framework::CMemoryBlock* self, void*,
                                                  std::uint32_t other);  // framework/framework_small.cpp
void* __fastcall Lobby_CPlayerIndex_Copy(void* selfPtr, void*,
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

constexpr std::uint32_t kGenericSize = 0x14;
constexpr std::uint32_t kPlayerIndexSize = 0xc;
constexpr std::uint32_t kMessageBlockSize = 0x24;
constexpr std::uint32_t kGenericBlockOffset = 4;  // CLMGeneric's CMemoryBlock
constexpr std::uintptr_t kMemoryBlockAssign = 0x00600e80;  // Lobby::CMemoryBlock::Assign
constexpr std::uintptr_t kPlayerIndexAssign = 0x00606ae0;  // CPlayerIndex::operator= (0x606ae0)
constexpr std::uintptr_t kMessageBlockAssign = 0x00601510; // Lobby::CLMMessageBlock::operator=

using Copy1Fn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t other);

std::uint32_t Address(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

std::uint32_t CallCopy(Copy1Fn function, std::uint32_t to, std::uint32_t from) {
    return function(to, nullptr, from);
}

// The inlined CLMGeneric copy constructor.
void CopyGeneric(std::uint32_t to, std::uint32_t from) {
    CallCopy(S3RE_CALL_AS(kMemoryBlockCopy, game::Lobby_MemoryBlock_Copy, Copy1Fn), to + kGenericBlockOffset,
             from + kGenericBlockOffset);
    *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(to)) = game::vtables::kCLMGeneric;
}

void CopyPlayerIndex(std::uint32_t to, std::uint32_t from) {
    CallCopy(S3RE_CALL_AS(kPlayerIndexCopy, game::Lobby_CPlayerIndex_Copy, Copy1Fn), to, from);
}
void CopyMessageBlock(std::uint32_t to, std::uint32_t from) {
    CallCopy(S3RE_CALL_AS(kMessageBlockCopy, game::Lobby_CLMMessageBlock_Copy, Copy1Fn), to, from);
}

template <typename CopyElement>
std::uint32_t BareResize(VectorBase* self, std::uint32_t n, std::uint32_t size, CopyElement copyElement) {
    const std::int32_t keep = self->filled < static_cast<std::int32_t>(n) ? self->filled : static_cast<std::int32_t>(n);
    std::uint32_t block = 0;
    if (n != 0) {
        block = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(msvc6::GameOperatorNew(n * size)));
        if (block == 0) {
            return 0;
        }
        for (std::int32_t i = 0; i < keep; ++i) {
            const std::uint32_t to = block + static_cast<std::uint32_t>(i) * size;
            if (to != 0) {
                copyElement(to, self->data + static_cast<std::uint32_t>(i) * size);
            }
        }
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        const std::uint32_t element = self->data + static_cast<std::uint32_t>(i) * size;
        const auto* vtable = *reinterpret_cast<const std::uint32_t* const*>(static_cast<std::uintptr_t>(element));
        using DeletingFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t flags);
        reinterpret_cast<DeletingFn>(static_cast<std::uintptr_t>(vtable[0]))(element, nullptr, 0);
    }
    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(self->data)));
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
    return BareResize(self, n, kGenericSize, CopyGeneric);
}

// Purpose: Resizes the lobby protocol's vector of player index entries.
std::uint32_t __fastcall LobbyPlayerIndexVector_BareResize(VectorBase* self, void* /*edx*/, std::uint32_t n) {
    return BareResize(self, n, kPlayerIndexSize, CopyPlayerIndex);
}

// Purpose: Resizes a vector of lobby message blocks.
std::uint32_t __fastcall LobbyMessageBlockVector_BareResize(VectorBase* self, void* /*edx*/, std::uint32_t n) {
    return BareResize(self, n, kMessageBlockSize, CopyMessageBlock);
}

// Purpose: The valid index nearest to `index` in a vector of lobby messages
// (an empty vector first gets one entry).
std::uint32_t __fastcall LobbyMessageVector_IndexCheck(VectorBase* self, void* /*edx*/, std::int32_t index) {
    return IndexCheck(self, index, S3RE_CALL_AS(kGenericResize, LobbyMessageVector_BareResize, IndexResizeFn));
}

// Purpose: The valid index nearest to `index` in the player index vector.
std::uint32_t __fastcall LobbyPlayerIndexVector_IndexCheck(VectorBase* self, void* /*edx*/, std::int32_t index) {
    return IndexCheck(self, index, S3RE_CALL_AS(kPlayerIndexResize, LobbyPlayerIndexVector_BareResize, IndexResizeFn));
}

// Purpose: The valid index nearest to `index` in a vector of message
// blocks.
std::uint32_t __fastcall LobbyMessageBlockVector_IndexCheck(VectorBase* self, void* /*edx*/, std::int32_t index) {
    return IndexCheck(self, index,
                      S3RE_CALL_AS(kMessageBlockResize, LobbyMessageBlockVector_BareResize, IndexResizeFn));
}

// Purpose: Copies a vector of lobby messages (the copy constructor's part
// after the vtable).
std::uint32_t __fastcall LobbyMessageVector_CopyPart(VectorBase* self, void* /*edx*/, const VectorBase* from) {
    self->unk04 = from->unk04;
    self->filled = from->filled;
    self->capacity = from->capacity;
    if (static_cast<std::int32_t>(self->capacity) <= 0) {
        self->data = 0;
        return self->capacity;
    }
    self->data =
        static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(msvc6::GameOperatorNew(self->capacity * kGenericSize)));
    if (self->data == 0) {
        self->filled = 0;
        self->capacity = 0;
        return 0;
    }
    for (std::int32_t i = 0; i < self->filled; ++i) {
        const std::uint32_t to = self->data + static_cast<std::uint32_t>(i) * kGenericSize;
        if (to != 0) {
            CopyGeneric(to, from->data + static_cast<std::uint32_t>(i) * kGenericSize);
        }
    }
    return static_cast<std::uint32_t>(self->filled);
}

namespace {

// insertAt(index, value) of these vectors; `resize(n)` grows a full vector.
template <typename Copy, typename Assign, typename Resize>
std::uint32_t InsertAt(VectorBase* self, std::int32_t index, std::uint32_t value, std::uint32_t size,
                       Copy copyElement, Assign assignElement, Resize resize) {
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
    const auto element = [self, size](std::uint32_t i) { return self->data + i * size; };
    if (static_cast<std::uint32_t>(index) == self->length) {
        if (element(index) != 0) {
            copyElement(element(index), value);
        }
    } else {
        const std::uint32_t end = element(self->length);
        if (end != 0) {
            copyElement(end, end - size);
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
void AssignGeneric(std::uint32_t to, std::uint32_t from) {
    CallCopy(S3RE_CALL_AS(kMemoryBlockAssign, game::Lobby_MemoryBlock_Assign, Copy1Fn), to + kGenericBlockOffset,
             from + kGenericBlockOffset);
}
void AssignPlayerIndex(std::uint32_t to, std::uint32_t from) {
    CallCopy(S3RE_CALL_AS(kPlayerIndexAssign, game::Lobby_CPlayerIndex_Assign, Copy1Fn), to, from);
}
void AssignMessageBlock(std::uint32_t to, std::uint32_t from) {
    CallCopy(S3RE_CALL_AS(kMessageBlockAssign, game::Lobby_CLMMessageBlock_Assign, Copy1Fn), to, from);
}

}  // namespace

// Purpose: Inserts a message into a vector of lobby messages (the
// protocol's send queue: CPlayerProtocol::Send).
std::uint32_t __fastcall LobbyMessageVector_InsertAt(VectorBase* self, void* /*edx*/, std::int32_t index,
                                                     std::uint32_t value) {
    return InsertAt(self, index, value, kGenericSize, CopyGeneric, AssignGeneric, [self](std::uint32_t n) {
        return CallCopy(S3RE_CALL_AS(kGenericResize, LobbyMessageVector_BareResize, Copy1Fn), Address(self), n);
    });
}

// Purpose: Inserts an entry into the lobby protocol's player index.
std::uint32_t __fastcall LobbyPlayerIndexVector_InsertAt(VectorBase* self, void* /*edx*/, std::int32_t index,
                                                         std::uint32_t value) {
    return InsertAt(self, index, value, kPlayerIndexSize, CopyPlayerIndex, AssignPlayerIndex,
                    [self](std::uint32_t n) { return BareResize(self, n, kPlayerIndexSize, CopyPlayerIndex); });
}

// Purpose: Inserts a block into a vector of message blocks.
std::uint32_t __fastcall LobbyMessageBlockVector_InsertAt(VectorBase* self, void* /*edx*/, std::int32_t index,
                                                          std::uint32_t value) {
    return InsertAt(self, index, value, kMessageBlockSize, CopyMessageBlock, AssignMessageBlock,
                    [self](std::uint32_t n) { return BareResize(self, n, kMessageBlockSize, CopyMessageBlock); });
}

using VectorNFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t n);
using VectorIndexFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::int32_t index);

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

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the vector at scene 0x100, a source vector at 0x200,
// their blocks at 0x400 / 0x800 (elements with the scene's fake thiscall
// vtable: slot 0, the deleting destructor, is recorded; so is the vector's
// slot 1). The element copy constructors are recording stubs; the heap is
// the scene's. Compared: EAX, the scene, the heap and all calls.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kSelf = 0x100;
constexpr std::size_t kFrom = 0x200;
constexpr std::size_t kBlock = 0x400;
constexpr std::size_t kFromBlock = 0x800;

struct Op {
    const char* name;
    std::uintptr_t original;
    std::uintptr_t ours;
    std::uint32_t size;
    int kind;  // 0 resize, 1 index check, 2 copy part, 3 insertAt
};

template <typename Fn>
std::uintptr_t Raw(Fn fn) {
    return test::AnyFunction(fn).address();
}

// Wrong versions: the resize keeps `n` elements instead of min(filled, n);
// the copy forgets +4.
std::uint32_t __fastcall WrongResize(VectorBase* self, void* edx, std::uint32_t n) {
    const std::int32_t filled = self->filled;
    const std::uint32_t result = LobbyPlayerIndexVector_BareResize(self, edx, n);
    if (result != 0 && filled > 0) {
        self->filled = static_cast<std::int32_t>(n);
    }
    return result;
}

std::uint32_t __fastcall WrongCopy(VectorBase* self, void* edx, const VectorBase* from) {
    const std::uint32_t keep = self->unk04;
    const std::uint32_t result = LobbyMessageVector_CopyPart(self, edx, from);
    self->unk04 = keep;
    return result;
}

std::vector<Op> Ops(bool wrong) {
    return {
        {"MessageResize", Raw(Original_LobbyMessageVector_BareResize), Raw(&LobbyMessageVector_BareResize),
         kGenericSize, 0},
        {"PlayerIndexResize", Raw(Original_LobbyPlayerIndexVector_BareResize),
         wrong ? Raw(&WrongResize) : Raw(&LobbyPlayerIndexVector_BareResize), kPlayerIndexSize, 0},
        {"MessageBlockResize", Raw(Original_LobbyMessageBlockVector_BareResize),
         Raw(&LobbyMessageBlockVector_BareResize), kMessageBlockSize, 0},
        {"MessageIndex", Raw(Original_LobbyMessageVector_IndexCheck), Raw(&LobbyMessageVector_IndexCheck),
         kGenericSize, 1},
        {"PlayerIndexIndex", Raw(Original_LobbyPlayerIndexVector_IndexCheck),
         Raw(&LobbyPlayerIndexVector_IndexCheck), kPlayerIndexSize, 1},
        {"MessageBlockIndex", Raw(Original_LobbyMessageBlockVector_IndexCheck),
         Raw(&LobbyMessageBlockVector_IndexCheck), kMessageBlockSize, 1},
        {"MessageCopy", Raw(Original_LobbyMessageVector_CopyPart),
         wrong ? Raw(&WrongCopy) : Raw(&LobbyMessageVector_CopyPart), kGenericSize, 2},
        {"MessageInsertAt", Raw(Original_LobbyMessageVector_InsertAt), Raw(&LobbyMessageVector_InsertAt), kGenericSize,
         3},
        {"PlayerIndexInsertAt", Raw(Original_LobbyPlayerIndexVector_InsertAt), Raw(&LobbyPlayerIndexVector_InsertAt),
         kPlayerIndexSize, 3},
        {"MessageBlockInsertAt", Raw(Original_LobbyMessageBlockVector_InsertAt),
         Raw(&LobbyMessageBlockVector_InsertAt), kMessageBlockSize, 3},
    };
}

void RandomVector(test::Rng& rng, std::size_t at, std::size_t block, std::uint32_t size) {
    using test::scene::Put32;
    const std::int32_t capacity = rng.Chance(1, 8) ? static_cast<std::int32_t>(rng.Next32()) : rng.Range(-2, 6);
    const std::int32_t room = capacity > 0 && capacity <= 6 ? capacity : 0;
    Put32(at, test::scene::ThisVtableAddress());
    Put32(at + 8, rng.Chance(1, 6) && room == 0 ? 0 : test::scene::SceneAt(block));
    Put32(at + 0xc, static_cast<std::uint32_t>(capacity));
    Put32(at + 0x10, static_cast<std::uint32_t>(rng.Range(-1, room)));
    Put32(at + 0x14, rng.Chance(1, 3) ? 0 : (rng.Chance(1, 8) ? rng.Next32() : rng.Below(8)));
    for (std::uint32_t k = 0; k < 8; ++k) {
        Put32(block + k * size, test::scene::ThisVtableAddress());
    }
}

int Compare(test::Context& ctx, bool wrong, int cases) {
    const std::vector<Op> ops = Ops(wrong);
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    test::scene::State& state = test::scene::Current();
    test::scene::ThisSlot(0x00, 1);
    test::scene::ThisSlot(0x04, 1);
    state.thisResult = [](int, std::uint32_t, std::uint32_t*) { return test::scene::Current().rng.Next32(); };
    int failures = 0;
    for (int i = 0; i < cases && failures < 3; ++i) {
        test::Rng& rng = ctx.rng();
        const Op& op = ops[rng.Below(static_cast<std::uint32_t>(ops.size()))];
        rng.Fill(state.scene, test::scene::kSceneBytes);
        RandomVector(rng, kSelf, kBlock, op.size);
        RandomVector(rng, kFrom, kFromBlock, op.size);
        const std::uint32_t arg = op.kind == 3   ? static_cast<std::uint32_t>(rng.Range(-2, 8))
                                  : op.kind == 2 ? test::scene::SceneAt(kFrom)
                                  : op.kind == 1 ? (rng.Chance(1, 8) ? rng.Next32() : static_cast<std::uint32_t>(rng.Range(-3, 8)))
                                                 : (rng.Chance(1, 8) ? rng.Next32() : rng.Below(8));
        if (op.kind == 3) {  // a consistent vector: length <= capacity <= 6, a step (sometimes -1)
            const std::uint32_t capacity = rng.Below(7);
            test::scene::Put32(kSelf + 0xc, capacity);
            test::scene::Put32(kSelf + 0x14, rng.Chance(1, 3) ? capacity : rng.Below(capacity + 1));
            test::scene::Put32(kSelf + 0x18, rng.Chance(1, 3) ? 0 : (rng.Chance(1, 4) ? 0xFFFFFFFFu : rng.Below(3)));
        }
        std::memcpy(initial.data(), state.scene, initial.size());
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        if (rng.Chance(1, 6)) {
            options.failAllocation = 0;
        }
        const auto run = [&](std::uintptr_t fn) {
            test::CalleeStubs stubs;
            stubs.Install<1, kMemoryBlockCopy>();
            stubs.Install<1, kPlayerIndexCopy>();
            stubs.Install<1, kMessageBlockCopy>();
            stubs.Install<1, kMemoryBlockAssign>();
            stubs.Install<1, kPlayerIndexAssign>();
            stubs.Install<1, kMessageBlockAssign>();
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    if (op.kind == 3) {
                        return reinterpret_cast<VectorInsertFn>(fn)(
                            reinterpret_cast<VectorBase*>(test::scene::ScenePtr(kSelf)), nullptr,
                            static_cast<std::int32_t>(arg), test::scene::SceneAt(kFrom));
                    }
                    return reinterpret_cast<VectorNFn>(fn)(
                        reinterpret_cast<VectorBase*>(test::scene::ScenePtr(kSelf)), nullptr, arg);
                },
                &stubs);
        };
        const test::scene::Result a = run(op.original);
        const test::scene::Result b = run(op.ours);
        if (!test::scene::Same(ctx, a, b, 0xFFFFFFFFu, op.name, i)) {
            ++failures;
        }
    }
    state.thisResult = nullptr;
    return failures;
}

}  // namespace

S3RE_TEST(WatcomProtocolVectors_MatchOriginal) {
    Compare(ctx, false, 6000);
}

S3RE_TEST(WatcomProtocolVectors_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(Compare(probe, true, 600) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::watcom
