// Lobby::CLMMessageBlock::GetMessages (0x00601810, Dirk\protocol.cpp; was
// Lobby_sub_601810; r19-part7): (hidden result WCValOrderedVector<CLMGeneric>*)
// ret 4, on a CLMMessageBlock (its bytes, a CMemoryBlock, at +4): splits the
// block into its messages.
//
// A local WCValOrderedVector<CLMGeneric>: WCVectorBase<CLMGeneric>(10, 5)
// 0x60a070, vtable 0x65d518, +4 = 0x6a; a local CLMGeneric() 0x601e40. Then,
// for pos = 0 while pos < Size() (0x601270):
// - check "data.Length () - iPos >= 4" (line 311; ThrowDataErrorFormatted
//   with "Ungültige Länge der Nachricht (kein Platz für Header) %i %i", pos,
//   Size());
// - a temporary CLMGeneric(CheckedAt(pos), 0, Size() - pos) 0x601ef0 whose
//   bytes are assigned to the local's (CMemoryBlock::operator= 0x600e80),
//   then destroyed (0x602190);
// - unless the message is a CLMMessageId (GetId 0x6021a0 == 2) it is
//   appended: insertAt(length, &message) 0x60a420;
// - pos += GetSize() 0x6021b0; check "iPos <= data.Length ()" (line 323,
//   "Ungültige Länge der Nachricht %i %i", pos, Size()).
// The result: WCVectorBase<CLMGeneric>(0, 0), vtable 0x65d518, assigned from
// the local (0x60a350). The local message destroyed (0x602190), the local
// vector: vtable 0x65d504, ~WCBareVectorBase 0x60a590. EAX = result.
//
// The loop is a try block with catch(...): DebugLog "LOB: Ungültige Länge
// der Nachricht", for each collected message "LOB: Message %i Size %i" (id,
// size; the element is looked up twice through the index check 0x60a390),
// "LOB: Nun folgt ein Dump der Nachricht", for each byte of the block "DUMP:
// %i %x" (index, CheckedAt), then rethrow. Ours: msvc6::CatchAllCleanUpRethrow
// (the loop's temporary is destroyed first, then the logs, then the same
// exception goes on; b2-part4, was an SEH filter). The original's unwinding
// (FuncInfo 0x68c5e0) destroys the temporary message (0x602190), a result
// whose construction had begun (0x60a630), the local message (0x602190) and
// the local vector (0x609940); ours does the same with __finally blocks.
// The two checks' strings leak in ours (as in the other protocol checks,
// known-differences.md); the original builds them with its inlined string
// constructors. The test does not generate those two cases (a block ending
// with 1..3 bytes after its last message; the second check cannot fail,
// since a message never extends past the block: the constructor's check
// line 411 throws first).

#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/framework_layout.h"
#include "game/net/protocol.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Lobby_MemoryBlock_Size(void* self, void*);  // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_ConstructFromData(
    void* self, void*, const void* data, std::uint32_t size,
    std::int32_t maxSize);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_MemoryBlock_Assign(void* self, void*,
                                                  std::uint32_t other);       // game/framework/framework_small.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_Destroy(void* self, void*);         // game/net/lobby_memory_block.cpp
std::uint32_t __fastcall Lobby_CLMGeneric_ConstructEmpty(void* self, void*);  // game/net/protocol_messages.cpp
std::uint32_t __fastcall Lobby_MessageVector_CopyContents_60a350(
    void* self, void*, std::uint32_t other);  // game/net/protocol_lists.cpp
std::uint32_t __fastcall GetMemberDword14(void* self, void*);  // game/framework/folded_getters.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_FirstMessageId(void* self, void* edx);  // protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Construct(void* self, void*, std::uint32_t key,
                                                         std::uint32_t messageId);  // protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Copy(void* self, void*,
                                                    std::uint32_t other);  // game/framework/framework_small.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_Destroy(void* self, void* edx);  // protocol_messages.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_AppendMessage(void* self, void* edx,
                                                             const void* message);  // protocol_messages.cpp
void __cdecl Lobby_DestroyMessageBlockAt4();  // game/framework/forwarding_thunks.cpp (naked)
}  // namespace s3re::game
namespace s3re::watcom {
std::uint32_t __fastcall LobbyMessageVector_IndexCheck(::s3re::watcom::VectorBase* self, void*,
                                                       std::int32_t index);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall LobbyMessageVector_InsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                                     std::uint32_t value);  // watcom/protocol_vectors.cpp
::s3re::watcom::VectorBase* __fastcall VectorConstructor_60a070(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_60a630(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_60a590(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_609940(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall ElementVectorDestructor_60a130(::s3re::watcom::VectorBase* self,
                                                        void*);  // watcom/element_vectors.cpp
std::uint32_t __fastcall LobbyMessageVector_BareResize(::s3re::watcom::VectorBase* self, void* edx,
                                                       std::uint32_t n);  // watcom/protocol_vectors.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseInsert(void* self, void* edx,
                                                      std::uint32_t key);  // watcom/skiplist_ops.cpp
void __fastcall WCSkipNonTempBase_Destroy(std::uint32_t* self, void*);  // watcom/list_iterators.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using framework::CLMGeneric;
using watcom::VectorBase;

constexpr std::uintptr_t kBlockSize = 0x00601270;          // CMemoryBlock::Size
constexpr std::uintptr_t kBlockAssign = 0x00600e80;        // CMemoryBlock::operator=
constexpr std::uintptr_t kGenericEmpty = 0x00601e40;       // CLMGeneric()
constexpr std::uintptr_t kGenericFromData = 0x00601ef0;    // CLMGeneric(data, size, maxSize)
constexpr std::uintptr_t kGenericDestroy = 0x00602190;     // ~CLMGeneric
constexpr std::uintptr_t kVectorConstruct = 0x0060a070;    // WCVectorBase<CLMGeneric>(capacity, grow)
constexpr std::uintptr_t kVectorInsertAt = 0x0060a420;     // insertAt(index, const CLMGeneric*)
constexpr std::uintptr_t kVectorAssign = 0x0060a350;       // operator= (contents)
constexpr std::uintptr_t kVectorIndexCheck = 0x0060a390;   // the checked index
constexpr std::uintptr_t kVectorDestroy = 0x0060a590;      // ~WCBareVectorBase<CLMGeneric>
constexpr std::uintptr_t kResultUnwind = 0x0060a630;       // the result's destructor (unwinding)
constexpr std::uintptr_t kListUnwind = 0x00609940;         // the local's destructor (unwinding)

constexpr std::uint32_t kListCapacity = 10;
constexpr std::uint32_t kListGrow = 5;
constexpr std::uint32_t kOrderedTag = 0x6a;  // the local's +4
constexpr std::uint32_t kHeaderBytes = 4;    // sizeof (MsgHeader)
constexpr std::uint8_t kMessageIdMessage = 2;  // CLMMessageId (not collected)
constexpr std::int32_t kLineRoomForHeader = 311;
constexpr std::int32_t kLineWithinBlock = 323;

using Fn0 = std::uint32_t(__fastcall*)(void* self, void* edx);
using Fn1 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

void* Ptr(std::uint32_t p) {
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(p));
}

std::uint32_t BlockSize(void* block) {
    return S3RE_CALL(kBlockSize, Lobby_MemoryBlock_Size)(block, nullptr);
}

std::uint32_t BlockCheckedAt(void* block, std::uint32_t index) {
    return reinterpret_cast<Fn1>(protocol::kBlockCheckedAt)(block, nullptr, index);
}

// The catch(...) block's log: the messages collected so far, then a dump of
// the block's bytes.
void DumpMessages(void* block, VectorBase* list) {
    GameDebugLog(texts::kLobInvalidMessageLength);
    for (std::uint32_t i = 0; i < list->length; ++i) {
        const std::uint32_t sizeIndex = S3RE_CALL(kVectorIndexCheck, watcom::LobbyMessageVector_IndexCheck)(
            reinterpret_cast<watcom::VectorBase*>(list), nullptr, i);
        void* const forSize = Ptr(list->data + sizeIndex * sizeof(CLMGeneric));
        const std::uint32_t idIndex = S3RE_CALL(kVectorIndexCheck, watcom::LobbyMessageVector_IndexCheck)(
            reinterpret_cast<watcom::VectorBase*>(list), nullptr, i);
        void* const forId = Ptr(list->data + idIndex * sizeof(CLMGeneric));
        const std::uint32_t size = reinterpret_cast<Fn0>(protocol::kGetSize)(forSize, nullptr);
        const std::uint32_t id = reinterpret_cast<Fn0>(protocol::kGetId)(forId, nullptr) & 0xff;
        GameDebugLog(texts::kLobMessageIdSize, id, size);
    }
    GameDebugLog(texts::kLobMessageDumpFollows);
    for (std::uint32_t i = 0; i < BlockSize(block); ++i) {
        const std::uint32_t byte = *static_cast<const std::uint8_t*>(Ptr(BlockCheckedAt(block, i)));
        GameDebugLog(texts::kLobDumpByte, i, byte);
    }
}


// One step of the loop: the message at pos into `message`; collected unless
// it is a CLMMessageId. Returns the new position.
std::uint32_t TakeMessage(void* block, CLMGeneric* message, VectorBase* list, std::uint32_t pos) {
    if (BlockSize(block) - pos < kHeaderBytes) {
        protocol::CheckFailedFormatted(texts::kDataLengthRoomForHeader, kLineRoomForHeader,
                                       texts::kInvalidMessageLengthNoHeader, pos, BlockSize(block));
    }
    const std::uint32_t at = BlockCheckedAt(block, pos);
    CLMGeneric temporary;
    S3RE_CALL(kGenericFromData, Lobby_CLMGeneric_ConstructFromData)(&temporary, nullptr, Ptr(at), 0,
                                                                    BlockSize(block) - pos);
    __try {
        S3RE_CALL(kBlockAssign, Lobby_MemoryBlock_Assign)(&message->block, nullptr, Word(&temporary.block));
    } __finally {
        S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(&temporary, nullptr);
    }
    if (static_cast<std::uint8_t>(reinterpret_cast<Fn0>(protocol::kGetId)(message, nullptr)) != kMessageIdMessage) {
        S3RE_CALL(kVectorInsertAt, watcom::LobbyMessageVector_InsertAt)(
            reinterpret_cast<watcom::VectorBase*>(list), nullptr, list->length, Word(message));
    }
    pos += reinterpret_cast<Fn0>(protocol::kGetSize)(message, nullptr);
    if (pos > BlockSize(block)) {
        protocol::CheckFailedFormatted(texts::kPosWithinDataLength, kLineWithinBlock, texts::kInvalidMessageLength,
                                       pos, BlockSize(block));
    }
    return pos;
}

// The loop inside try { } catch (...) { dump; throw; }.
void TakeMessages(void* block, CLMGeneric* message, VectorBase* list) {
    msvc6::CatchAllCleanUpRethrow(
        [&] {
            std::uint32_t pos = 0;
            while (pos < BlockSize(block)) {
                pos = TakeMessage(block, message, list, pos);
            }
        },
        [&] { DumpMessages(block, list); });
}

}  // namespace

using GetMessagesFn = VectorBase*(__fastcall*)(void* self, void* edx, VectorBase* result);

// Purpose: Splits a received block of lobby protocol bytes into its
// messages (all but the message-number ones), for the receiver to handle.
VectorBase* __fastcall Lobby_CLMMessageBlock_GetMessages(void* self, void* /*edx*/, VectorBase* result) {
    void* const block = static_cast<std::uint8_t*>(self) + 4;
    VectorBase list;
    CLMGeneric message;
    bool resultBegun = false;
    bool done = false;
    S3RE_CALL(kVectorConstruct, watcom::VectorConstructor_60a070)(reinterpret_cast<watcom::VectorBase*>(&list),
                                                                  nullptr, kListCapacity, kListGrow);
    list.vtable = vtables::kWCValOrderedVector_CLMGeneric;
    S3RE_CALL(kGenericEmpty, Lobby_CLMGeneric_ConstructEmpty)(&message, nullptr);
    list.unk04 = kOrderedTag;
    __try {
        TakeMessages(block, &message, &list);
        resultBegun = true;
        S3RE_CALL(kVectorConstruct, watcom::VectorConstructor_60a070)(
            reinterpret_cast<watcom::VectorBase*>(result), nullptr, 0, 0);
        result->vtable = vtables::kWCValOrderedVector_CLMGeneric;
        S3RE_CALL(kVectorAssign, Lobby_MessageVector_CopyContents_60a350)(result, nullptr, Word(&list));
        done = true;
    } __finally {
        if (!done && resultBegun) {
            S3RE_CALL(kResultUnwind, watcom::ElementVectorDestructor_60a630)(
                reinterpret_cast<watcom::VectorBase*>(result), nullptr);
        }
        S3RE_CALL(kGenericDestroy, Lobby_CLMGeneric_Destroy)(&message, nullptr);
        if (done) {
            list.vtable = vtables::kWCOrderedVectorBase_CLMGeneric;
            S3RE_CALL(kVectorDestroy, watcom::ElementVectorDestructor_60a590)(
                reinterpret_cast<watcom::VectorBase*>(&list), nullptr);
        } else {
            S3RE_CALL(kListUnwind, watcom::ElementVectorDestructor_609940)(
                reinterpret_cast<watcom::VectorBase*>(&list), nullptr);
        }
    }
    return result;
}

S3RE_HOOK(0x00601810, Lobby_CLMMessageBlock_GetMessages, GetMessagesFn, Original_Lobby_CLMMessageBlock_GetMessages,
          Lobby_CLMMessageBlock_GetMessages);

// ---------------------------------------------------------------------------
// Tests (test/scene.h heap): a CLMMessageBlock at scene 0x100 whose bytes
// (+4: CMemoryBlock {vtable, data, reserved, used}) are a buffer at 0x400
// holding 0..6 messages (header: id, 0, size word; random payload), the id
// often 2 (skipped); sometimes a message's size word is broken (0..3: the
// GetId / GetSize checks throw; larger than the rest: the constructor's
// check throws, and the catch block's dump runs). Compared: EAX (relative),
// the scene and heap (the result at 0x200), the heap and DebugLog logs and a
// thrown exception.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kBlock = 0x100;
constexpr std::size_t kResult = 0x200;
constexpr std::size_t kBuffer = 0x400;

void Compare(test::Context& ctx, GetMessagesFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        std::memset(initial.data(), 0, initial.size());
        rng.Fill(initial.data() + kResult, 0x1c);
        std::vector<std::uint8_t> bytes;
        const std::uint32_t count = rng.Below(7);
        for (std::uint32_t m = 0; m < count; ++m) {
            const std::uint32_t payload = rng.Below(12);
            std::uint32_t size = kHeaderBytes + payload;
            const std::uint8_t id = rng.Chance(1, 3) ? kMessageIdMessage : static_cast<std::uint8_t>(rng.Next32());
            std::uint32_t written = size;
            if (rng.Chance(1, 20)) {
                written = rng.Chance(1, 2) ? rng.Below(4) : size + 1 + rng.Below(40);
            }
            bytes.push_back(id);
            bytes.push_back(0);
            bytes.push_back(static_cast<std::uint8_t>(written));
            bytes.push_back(static_cast<std::uint8_t>(written >> 8));
            for (std::uint32_t i = 0; i < payload; ++i) {
                bytes.push_back(static_cast<std::uint8_t>(rng.Next32()));
            }
            if (written > size && m + 1 < count) {
                break;  // (a message past the block's end must be the last)
            }
        }
        const std::uint32_t used = static_cast<std::uint32_t>(bytes.size());
        if (!bytes.empty()) {
            std::memcpy(initial.data() + kBuffer, bytes.data(), bytes.size());
        }
        auto run = [&](GetMessagesFn f) {
            test::scene::RunOptions options;
            return test::scene::Run(initial.data(), options, [&] {
                test::scene::Put32(kBlock + 8, test::scene::SceneAt(kBuffer));
                test::scene::Put32(kBlock + 0xc, used);
                test::scene::Put32(kBlock + 0x10, used);
                return Word(f(test::scene::ScenePtr(kBlock), nullptr,
                              reinterpret_cast<VectorBase*>(test::scene::ScenePtr(kResult)))) -
                       test::scene::SceneAt(0);
            });
        };
        const test::scene::Result a = run(Original_Lobby_CLMMessageBlock_GetMessages);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, a.caught.threw ? 0 : 0xffffffffu, "GetMessages", n)) {
            return;
        }
    }
}

// Wrong: the result's +4 differs.
VectorBase* __fastcall WrongGetMessages(void* self, void* edx, VectorBase* result) {
    Lobby_CLMMessageBlock_GetMessages(self, edx, result);
    result->unk04 ^= 1;
    return result;
}

}  // namespace

S3RE_TEST(LobbyBlockMessages_MatchOriginal) {
    Compare(ctx, &Lobby_CLMMessageBlock_GetMessages, 2000);
}

S3RE_TEST(LobbyBlockMessages_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongGetMessages, 300);
    S3RE_EXPECT(probe.failures() > 0);
}


// ===========================================================================
// Lobby::priv::CPlayerProtocol::HoldBackMessagesFrom (0x00605600; was
// Lobby_sub_605600; r19-part7): (const CLMMessageBlock* block, index) ret 8.
// A new block out = CLMMessageBlock(block->key (0x49f590), block's
// FirstMessageId) 0x601370 (on the stack); a local
// WCValOrderedVector<CLMGeneric> list (WCVectorBase(10, 5) 0x60a070, vtable
// 0x65d518) is assigned block->GetMessages() (0x601810; the inlined
// operator=: bare_resize(0) 0x60a1d0 and, when it succeeds, length 0 (only
// written when not 0); then 0x60a350), the temporary vector destroyed
// (vtable 0x65d5a4, 0x60a130). For i = index while i < length (unsigned):
// out.AppendMessage(&list[i]) 0x6017f0 (the inlined checked index: its out
// of range branch cannot run inside the unsigned loop). Then a pair {out's
// FirstMessageId, a copy of out (0x601470)} is inserted into the dictionary
// +0x1a4 (WCSkipNonTempBase::base_insert 0x60bbe0, result unused), the
// pair's block destroyed (0x6014b0); +0x244 = out's FirstMessageId again.
// The list destroyed inline: vtable 0x65d5e0; with a block: NoOp 0x59f200,
// each of the `filled` elements' virtual destructor (slot 0, flag 0),
// operator delete of the block; vtable 0x655438 (WCExcept). Then out
// destroyed (0x6014b0). No EAX (callers ignore it).
// The original's unwinding (FuncInfo 0x68d000) destroys the pair (0x60b2d0),
// the temporary vector and the list (0x609940; while the list is destroyed
// inline: 0x423a10) and out (0x6014b0); ours does the same in __finally
// blocks.
// ===========================================================================

namespace {

constexpr std::uintptr_t kGetKey = 0x0049f590;            // GetMemberDword14 (the block's key)
constexpr std::uintptr_t kFirstMessageId = 0x00601d70;    // CLMMessageBlock::FirstMessageId
constexpr std::uintptr_t kMessageBlockConstruct = 0x00601370;  // CLMMessageBlock(key, messageId)
constexpr std::uintptr_t kMessageBlockCopy = 0x00601470;  // CLMMessageBlock copy constructor
constexpr std::uintptr_t kMessageBlockDestroy = 0x006014b0;  // ~CLMMessageBlock
constexpr std::uintptr_t kAppendMessage = 0x006017f0;     // CLMMessageBlock::AppendMessage
constexpr std::uintptr_t kGetMessages = 0x00601810;       // CLMMessageBlock::GetMessages
constexpr std::uintptr_t kVectorBareResize = 0x0060a1d0;  // WCValOrderedVector<CLMGeneric>::bare_resize
constexpr std::uintptr_t kTemporaryDestroy = 0x0060a130;  // ~WCBareVectorBase<CLMGeneric> (the temporary)
constexpr std::uintptr_t kDictInsert = 0x0060bbe0;        // WCSkipNonTempBase::base_insert(&pair)
constexpr std::uintptr_t kPairUnwind = 0x0060b2d0;        // the pair's destructor (unwinding)
constexpr std::uintptr_t kBareListUnwind = 0x00423a10;    // the list's destructor while destroyed inline

// The CPlayerProtocol fields used here (layout in protocol_player_state.cpp).
struct HoldBackFields {
    std::uint8_t unknown000[0x1a4];
    std::uint8_t blocks[0xa0];    // +0x1a4 WCValSkipListDict<uint, CLMMessageBlock>
    std::uint32_t pendingBlocks;  // +0x244 the highest id of a block held back
};
static_assert(offsetof(HoldBackFields, blocks) == 0x1a4);
static_assert(offsetof(HoldBackFields, pendingBlocks) == 0x244);

// The dictionary's key/value pair.
struct BlockPair {
    std::uint32_t id;
    framework::CLMMessageBlock block;
};

std::uint32_t FirstMessageId(void* block) {
    return S3RE_CALL(kFirstMessageId, Lobby_CLMMessageBlock_FirstMessageId)(block, nullptr);
}

// The local list's inlined destructor (WCBareVectorBase<CLMGeneric>).
void DestroyListInline(VectorBase* list) {
    list->vtable = vtables::kWCBareVectorBase_CLMGeneric;
    if (list->data != 0) {
        for (std::int32_t i = 0; i < list->filled; ++i) {
            void* const element = Ptr(list->data + static_cast<std::uint32_t>(i) * sizeof(CLMGeneric));
            const auto* vtable = static_cast<const Fn1*>(Ptr(*static_cast<const std::uint32_t*>(element)));
            vtable[0](element, nullptr, 0);
        }
        msvc6::GameOperatorDelete(Ptr(list->data));
    }
    list->vtable = vtables::kWCExcept;
}

}  // namespace

using HoldBackFn = void(__fastcall*)(void* self, void* edx, void* block, std::uint32_t index);

// Purpose: Keeps the messages of a received block from `index` on as a
// block of their own, stored under its first message number until the
// messages before it have arrived (probably: an out-of-order block).
void __fastcall Lobby_CPlayerProtocol_HoldBackMessagesFrom(void* self, void* /*edx*/, void* block,
                                                           std::uint32_t index) {
    auto* const fields = static_cast<HoldBackFields*>(self);
    framework::CLMMessageBlock out;
    VectorBase list;
    VectorBase temporary;
    BlockPair pair;
    int stage = 0;  // 1: out, 2: + list, 3: + temporary, 4: + pair, 5: list destroyed inline
    const std::uint32_t firstId = FirstMessageId(block);
    S3RE_CALL(kMessageBlockConstruct, Lobby_CLMMessageBlock_Construct)(
        &out, nullptr, S3RE_CALL(kGetKey, GetMemberDword14)(block, nullptr), firstId);
    stage = 1;
    __try {
        S3RE_CALL(kVectorConstruct, watcom::VectorConstructor_60a070)(&list, nullptr, kListCapacity, kListGrow);
        list.vtable = vtables::kWCValOrderedVector_CLMGeneric;
        stage = 2;
        S3RE_CALL(kGetMessages, Lobby_CLMMessageBlock_GetMessages)(block, nullptr, &temporary);
        stage = 3;
        if (S3RE_CALL(kVectorBareResize, watcom::LobbyMessageVector_BareResize)(&list, nullptr, 0) != 0 &&
            list.length != 0) {
            list.length = 0;
        }
        S3RE_CALL(kVectorAssign, Lobby_MessageVector_CopyContents_60a350)(&list, nullptr, Word(&temporary));
        stage = 2;
        temporary.vtable = vtables::kWCVectorBase_CLMGeneric;
        S3RE_CALL(kTemporaryDestroy, watcom::ElementVectorDestructor_60a130)(&temporary, nullptr);
        for (std::uint32_t i = index; i < list.length; ++i) {
            S3RE_CALL(kAppendMessage, Lobby_CLMMessageBlock_AppendMessage)(
                &out, nullptr, Ptr(list.data + i * sizeof(CLMGeneric)));
        }
        pair.id = FirstMessageId(&out);
        S3RE_CALL(kMessageBlockCopy, Lobby_CLMMessageBlock_Copy)(&pair.block, nullptr, Word(&out));
        stage = 4;
        S3RE_CALL(kDictInsert, watcom::WCSkipNonTempBase_BaseInsert)(fields->blocks, nullptr, Word(&pair));
        stage = 2;
        S3RE_CALL(kMessageBlockDestroy, Lobby_CLMMessageBlock_Destroy)(&pair.block, nullptr);
        fields->pendingBlocks = FirstMessageId(&out);
        stage = 5;
        DestroyListInline(&list);
        stage = 1;
    } __finally {
        if (AbnormalTermination()) {
            if (stage == 4) {
                S3RE_CALL_AS(kPairUnwind, Lobby_DestroyMessageBlockAt4, Fn0)(&pair, nullptr);
            }
            if (stage == 3) {
                S3RE_CALL(kListUnwind, watcom::ElementVectorDestructor_609940)(&temporary, nullptr);
            }
            if (stage >= 2 && stage <= 4) {
                S3RE_CALL(kListUnwind, watcom::ElementVectorDestructor_609940)(&list, nullptr);
            }
            if (stage == 5) {
                S3RE_CALL(kBareListUnwind, watcom::WCSkipNonTempBase_Destroy)(reinterpret_cast<std::uint32_t*>(&list),
                                                                             nullptr);
            }
        }
        S3RE_CALL(kMessageBlockDestroy, Lobby_CLMMessageBlock_Destroy)(&out, nullptr);
    }
}

S3RE_HOOK(0x00605600, Lobby_CPlayerProtocol_HoldBackMessagesFrom, HoldBackFn,
          Original_Lobby_CPlayerProtocol_HoldBackMessagesFrom, Lobby_CPlayerProtocol_HoldBackMessagesFrom);

// ---------------------------------------------------------------------------
// Tests (test/scene.h heap): a CPlayerProtocol at scene 0x1000 (random
// bytes), a CLMMessageBlock at 0x100 whose bytes are a buffer at 0x400:
// often a CLMMessageId first, then 0..6 messages (some of them CLMMessageIds,
// dropped by GetMessages), index random up to past the end. The dictionary
// insert 0x60bbe0 is a recording stub whose effect logs the pair (id, the
// block's fields and bytes). Compared: the scene, the heap, the logs.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kHoldBlock = 0x100;
constexpr std::size_t kHoldBuffer = 0x400;
constexpr std::size_t kHoldPlayer = 0x1000;

void PushMessage(std::vector<std::uint8_t>& bytes, std::uint8_t id, const std::vector<std::uint8_t>& payload) {
    const std::uint32_t size = kHeaderBytes + static_cast<std::uint32_t>(payload.size());
    bytes.push_back(id);
    bytes.push_back(0);
    bytes.push_back(static_cast<std::uint8_t>(size));
    bytes.push_back(static_cast<std::uint8_t>(size >> 8));
    bytes.insert(bytes.end(), payload.begin(), payload.end());
}

std::uint32_t LogPair(CGameData*, std::uint32_t, const std::uint32_t* args) {
    const auto* pair = static_cast<const BlockPair*>(Ptr(args[0]));
    test::scene::Log({0xb10cu, pair->id, pair->block.vtable, pair->block.block.vtable,
                      test::scene::Norm(Word(pair->block.block.data)), pair->block.block.reserved,
                      pair->block.block.used, pair->block.key, pair->block.firstSent, pair->block.resendAt,
                      static_cast<std::uint32_t>(pair->block.resends)});
    for (std::uint32_t i = 0; i < pair->block.block.used; ++i) {
        test::scene::Log({pair->block.block.data[i]});
    }
    return 0;
}

void CompareHoldBack(test::Context& ctx, HoldBackFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        std::memset(initial.data(), 0, initial.size());
        rng.Fill(initial.data() + kHoldPlayer, 0x2ac);
        rng.Fill(initial.data() + kHoldBlock, 0x24);
        std::vector<std::uint8_t> bytes;
        auto randomPayload = [&](std::uint32_t count) {
            std::vector<std::uint8_t> payload(count);
            for (auto& b : payload) {
                b = static_cast<std::uint8_t>(rng.Next32());
            }
            return payload;
        };
        if (rng.Chance(3, 4)) {
            PushMessage(bytes, kMessageIdMessage, randomPayload(4));
        }
        const std::uint32_t count = (bytes.empty() ? 1 : 0) + rng.Below(7);
        for (std::uint32_t m = 0; m < count; ++m) {
            const bool idMessage = rng.Chance(1, 5);
            PushMessage(bytes, idMessage ? kMessageIdMessage : static_cast<std::uint8_t>(rng.Next32()),
                        randomPayload(idMessage ? 4 : rng.Below(12)));
        }
        const std::uint32_t used = static_cast<std::uint32_t>(bytes.size());
        std::memcpy(initial.data() + kHoldBuffer, bytes.data(), bytes.size());
        const std::uint32_t index = rng.Chance(1, 10) ? rng.Next32() : rng.Below(count + 2);
        auto run = [&](HoldBackFn f) {
            test::CalleeStubs stubs;
            stubs.Install<1, kDictInsert>(&LogPair);
            test::scene::RunOptions options;
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    test::scene::Put32(kHoldBlock + 8, test::scene::SceneAt(kHoldBuffer));
                    test::scene::Put32(kHoldBlock + 0xc, used);
                    test::scene::Put32(kHoldBlock + 0x10, used);
                    f(test::scene::ScenePtr(kHoldPlayer), nullptr, test::scene::ScenePtr(kHoldBlock), index);
                    return 0u;
                },
                &stubs);
        };
        const test::scene::Result a = run(Original_Lobby_CPlayerProtocol_HoldBackMessagesFrom);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0, "HoldBackMessagesFrom", n)) {
            return;
        }
    }
}

// Wrong: +0x244 off by one.
void __fastcall WrongHoldBack(void* self, void* edx, void* block, std::uint32_t index) {
    Lobby_CPlayerProtocol_HoldBackMessagesFrom(self, edx, block, index);
    static_cast<HoldBackFields*>(self)->pendingBlocks += 1;
}

}  // namespace

S3RE_TEST(LobbyHoldBackMessages_MatchOriginal) {
    CompareHoldBack(ctx, &Lobby_CPlayerProtocol_HoldBackMessagesFrom, 1000);
}

S3RE_TEST(LobbyHoldBackMessages_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareHoldBack(probe, &WrongHoldBack, 200);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game
