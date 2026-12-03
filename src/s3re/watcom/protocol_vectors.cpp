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

#include "watcom/vector_base.h"

#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {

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

using Copy1Fn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t other);

std::uint32_t CallCopy(std::uintptr_t address, std::uint32_t to, std::uint32_t from) {
    return reinterpret_cast<Copy1Fn>(address)(to, nullptr, from);
}

// The inlined CLMGeneric copy constructor.
void CopyGeneric(std::uint32_t to, std::uint32_t from) {
    CallCopy(kMemoryBlockCopy, to + kGenericBlockOffset, from + kGenericBlockOffset);
    *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(to)) = game::vtables::kCLMGeneric;
}

void CopyPlayerIndex(std::uint32_t to, std::uint32_t from) { CallCopy(kPlayerIndexCopy, to, from); }
void CopyMessageBlock(std::uint32_t to, std::uint32_t from) { CallCopy(kMessageBlockCopy, to, from); }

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

std::uint32_t IndexCheck(VectorBase* self, std::int32_t index, std::uintptr_t resize) {
    using ResizeFn = std::uint32_t(__fastcall*)(VectorBase*, void*, std::uint32_t);
    return CheckedIndex(self, index, [&] { return reinterpret_cast<ResizeFn>(resize)(self, nullptr, 1); });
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
    return IndexCheck(self, index, kGenericResize);
}

// Purpose: The valid index nearest to `index` in the player index vector.
std::uint32_t __fastcall LobbyPlayerIndexVector_IndexCheck(VectorBase* self, void* /*edx*/, std::int32_t index) {
    return IndexCheck(self, index, kPlayerIndexResize);
}

// Purpose: The valid index nearest to `index` in a vector of message
// blocks.
std::uint32_t __fastcall LobbyMessageBlockVector_IndexCheck(VectorBase* self, void* /*edx*/, std::int32_t index) {
    return IndexCheck(self, index, kMessageBlockResize);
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

using VectorNFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::uint32_t n);
using VectorIndexFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, std::int32_t index);
using VectorCopyFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, const VectorBase* from);

S3RE_HOOK(0x0060a1d0, LobbyMessageVector_BareResize, VectorNFn, Original_LobbyMessageVector_BareResize,
          LobbyMessageVector_BareResize);
S3RE_HOOK(0x0060a820, LobbyPlayerIndexVector_BareResize, VectorNFn, Original_LobbyPlayerIndexVector_BareResize,
          LobbyPlayerIndexVector_BareResize);
S3RE_HOOK(0x0060b2e0, LobbyMessageBlockVector_BareResize, VectorNFn, Original_LobbyMessageBlockVector_BareResize,
          LobbyMessageBlockVector_BareResize);
S3RE_HOOK(0x0060a390, LobbyMessageVector_IndexCheck, VectorIndexFn, Original_LobbyMessageVector_IndexCheck,
          LobbyMessageVector_IndexCheck);
S3RE_HOOK(0x0060a940, LobbyPlayerIndexVector_IndexCheck, VectorIndexFn, Original_LobbyPlayerIndexVector_IndexCheck,
          LobbyPlayerIndexVector_IndexCheck);
S3RE_HOOK(0x0060ae10, LobbyMessageBlockVector_IndexCheck, VectorIndexFn,
          Original_LobbyMessageBlockVector_IndexCheck, LobbyMessageBlockVector_IndexCheck);
S3RE_HOOK(0x0060b0c0, LobbyMessageVector_CopyPart, VectorCopyFn, Original_LobbyMessageVector_CopyPart,
          LobbyMessageVector_CopyPart);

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
    int kind;  // 0 resize, 1 index check, 2 copy part
};

template <typename Fn>
std::uintptr_t Raw(Fn fn) {
    return reinterpret_cast<std::uintptr_t>(fn);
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
        const std::uint32_t arg = op.kind == 2   ? test::scene::SceneAt(kFrom)
                                  : op.kind == 1 ? (rng.Chance(1, 8) ? rng.Next32() : static_cast<std::uint32_t>(rng.Range(-3, 8)))
                                                 : (rng.Chance(1, 8) ? rng.Next32() : rng.Below(8));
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
            return test::scene::Run(
                initial.data(), options,
                [&] {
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

}  // namespace s3re::watcom
