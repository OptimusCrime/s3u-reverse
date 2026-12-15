// Lobby::priv::CPlayerProtocol::ReceivedAcknowledge (0x006051d0,
// Dirk\protocol.cpp; was Lobby_sub_6051d0; r19-part7; our name): (msgid)
// ret 4, on a CPlayerProtocol: the other side acknowledged message block
// msgid. EAX: callers ignore it.
//
// The acknowledged ids: msgid == +0x198 + 1 (the next one in sequence):
// +0x198 = msgid, then while the sorted dword vector +0x140 (length +0x154)
// is not empty and its first entry (IndexCheck(0) 0x428ee0) is +0x198 + 1:
// the entry is removed (RemoveAt(IndexCheck(0)) 0x60b1e0; the vector cannot
// be empty there) and +0x198 += 1. msgid above +0x198 + 1: unless the vector
// holds it already (slot 3 (&msgid, 0, &index), skipped when empty; found:
// return at once) it is inserted sorted (slot 3 (&msgid, 3, &index) unless
// empty, insertAt(index, &msgid) 0x428d10). msgid below: return at once.
// Then: state +0x278 2 and msgid 1: state 3. The block must be in the
// dictionary of unacknowledged blocks +0x20 (a WCValSkipListDict<uint,
// CLMMessageBlock>; key slot +0x78 = msgid, base_find 0x60bab0): else
// CheckFailedFormatted("vNonAckMessages.contains (msgid)", 1291, "Ungültige
// ID %i", msgid). Then the statistics, each dictionary access a find-or-
// insert (the key into the dictionary's +0x78, base_find, else base_insert
// 0x60bbe0; the value just before the node, or null when the insert fails):
// sends = the resend counter dictionary +0xc0's value (a dword at node - 4);
// +0x294 += GetSize(the block at node - 0x24 of +0x20) 0x601550 * sends;
// +0x288 += +0xc0's value; +0x28c += 1; +0x290 = max(+0x290, *0x60a7a0(
// +0xc0, &msgid)) (signed, read twice); then msgid is removed from +0xc0 and
// +0x20 (0x609c10).
// The failed check's strings leak in ours (as in the other protocol checks,
// known-differences.md); the original's unwinding destroys them (FuncInfo
// 0x68cf88). The library's empty error-hook call (0x59f200) is left out.

#include "game/call.h"
#include "game/net/protocol.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall WCSkipNonTempBase_BaseFind(void* self, void*,
                                                    std::uint32_t key);  // watcom/skiplist_ops.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseInsert(void* self, void*,
                                                      std::uint32_t key);  // watcom/skiplist_ops.cpp
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            std::uint32_t value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __fastcall Lobby_DwordVector_RemoveAt_60b1e0(void* self, void*,
                                                           std::uint32_t index);  // game/net/protocol_lists.cpp
std::uint32_t __fastcall Lobby_CLMMessageBlock_GetSize(void* self, void* edx);    // game/net/protocol_lifetime.cpp
std::uint32_t __fastcall Lobby_DictFindOrInsert_60a7a0(void* self, void*,
                                                       std::uint32_t key);  // game/net/protocol_lists.cpp
std::uint32_t __fastcall Lobby_RemoveKey_609c10(void* self, void*,
                                                std::uint32_t key);  // game/net/protocol_players.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using watcom::VectorBase;

constexpr std::uint32_t kDictKeySlot = 0x78;  // a WCValSkipListDict's key slot (the key looked for)

#pragma pack(push, 1)
struct SkipDict {
    std::uint8_t unk00[kDictKeySlot];
    std::uint32_t key;  // +0x78
    std::uint8_t unk7c[4];
};
// Lobby::priv::CPlayerProtocol: the fields used here.
struct PlayerAckFields {
    std::uint8_t unk000[0x20];
    SkipDict unacknowledged;      // +0x020 WCValSkipListDict<uint, CLMMessageBlock> (vNonAckMessages)
    std::uint8_t unk0a0[0x20];
    SkipDict sends;               // +0x0c0 WCValSkipListDict<uint, uint>: how often each block was sent
    VectorBase outOfOrder;        // +0x140 WCValSortedVector<uint>: ids acknowledged ahead of +0x198
    std::uint8_t unk15c[0x3c];
    std::uint32_t acknowledged;   // +0x198 the last id acknowledged in sequence
    std::uint8_t unk19c[0xdc];
    std::int32_t state;           // +0x278
    std::uint8_t unk27c[0xc];
    std::uint32_t ackedSends;     // +0x288 the sends of the acknowledged blocks
    std::uint32_t ackedBlocks;    // +0x28c the blocks acknowledged
    std::int32_t maxSends;        // +0x290 the most sends of one block
    std::uint32_t ackedBytes;     // +0x294 bytes sent of the acknowledged blocks (resends included)
};
#pragma pack(pop)
static_assert(offsetof(PlayerAckFields, unacknowledged) == 0x20);
static_assert(offsetof(PlayerAckFields, sends) == 0xc0);
static_assert(offsetof(PlayerAckFields, outOfOrder) == 0x140);
static_assert(offsetof(PlayerAckFields, acknowledged) == 0x198);
static_assert(offsetof(PlayerAckFields, state) == 0x278);
static_assert(offsetof(PlayerAckFields, ackedSends) == 0x288);
static_assert(offsetof(PlayerAckFields, ackedBytes) == 0x294);

constexpr std::uintptr_t kIndexCheck = 0x00428ee0;    // the dword vector's IndexCheck
constexpr std::uintptr_t kInsertAt = 0x00428d10;      // insertAt(index, &value)
constexpr std::uintptr_t kRemoveAt = 0x0060b1e0;      // Lobby_DwordVector_RemoveAt_60b1e0
constexpr std::uintptr_t kBaseFind = 0x0060bab0;      // WCSkipNonTempBase::base_find(&key) -> node
constexpr std::uintptr_t kBaseInsert = 0x0060bbe0;    // WCSkipNonTempBase::base_insert(&key) -> node
constexpr std::uintptr_t kFindOrInsert = 0x0060a7a0;  // Lobby_DictFindOrInsert_60a7a0(&key) -> value*
constexpr std::uintptr_t kRemoveKey = 0x00609c10;     // Lobby_RemoveKey_609c10(&key)
constexpr std::uintptr_t kBlockSize = 0x00601550;     // CLMMessageBlock::GetSize
constexpr std::uint32_t kSlotFind = 3;                // the vector's +0xc: (const T*, mode, int* index)
constexpr std::uint32_t kFindContains = 0;
constexpr std::uint32_t kFindInsertPosition = 3;
constexpr std::int32_t kStateAnswered = 2;  // an incoming open answered (protocol_player_state.cpp lists the states)
constexpr std::int32_t kStateOpen = 3;
constexpr std::uint32_t kOpeningMessageId = 1;
constexpr std::int32_t kLineContains = 1291;
constexpr std::uint32_t kBlockBeforeNode = 0x24;      // the CLMMessageBlock value before a +0x20 node
constexpr std::uint32_t kCountBeforeNode = 4;         // the dword value before a +0xc0 node

using Fn3 = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

void* Ptr(std::uint32_t p) {
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(p));
}

std::uint32_t Find(SkipDict* dict, std::uint32_t key) {
    dict->key = key;
    return S3RE_CALL(kBaseFind, watcom::WCSkipNonTempBase_BaseFind)(dict, nullptr, Word(&dict->key));
}

// The dictionary's operator[]: the node of key (inserted when missing; 0
// when that fails).
std::uint32_t FindOrInsertNode(SkipDict* dict, std::uint32_t key) {
    const std::uint32_t node = Find(dict, key);
    if (node != 0) {
        return node;
    }
    return S3RE_CALL(kBaseInsert, watcom::WCSkipNonTempBase_BaseInsert)(dict, nullptr, Word(&dict->key));
}

std::uint32_t ValueBefore(std::uint32_t node, std::uint32_t offset) {
    return node != 0 ? node - offset : 0;
}

std::uint32_t FindInVector(VectorBase* v, std::uint32_t* value, std::uint32_t mode, std::uint32_t* index) {
    const auto* vtable = static_cast<const Fn3*>(Ptr(v->vtable));
    return vtable[kSlotFind](v, nullptr, Word(value), mode, Word(index));
}

// The ids acknowledged so far; false: msgid was acknowledged before.
bool RecordAcknowledged(PlayerAckFields* p, std::uint32_t* msgid) {
    VectorBase* const ids = &p->outOfOrder;
    if (*msgid == p->acknowledged + 1) {
        p->acknowledged = *msgid;
        while (ids->length != 0) {
            const std::uint32_t first = S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
                reinterpret_cast<watcom::PtrVector*>(ids), nullptr, 0);
            if (static_cast<const std::uint32_t*>(Ptr(ids->data))[first] != p->acknowledged + 1) {
                break;
            }
            S3RE_CALL(kRemoveAt, Lobby_DwordVector_RemoveAt_60b1e0)(
                ids, nullptr,
                S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(reinterpret_cast<watcom::PtrVector*>(ids), nullptr,
                                                                0));
            p->acknowledged += 1;
        }
        return true;
    }
    if (*msgid <= p->acknowledged + 1) {
        return false;
    }
    std::uint32_t index = 0;
    if (ids->length != 0 && FindInVector(ids, msgid, kFindContains, &index) != 0) {
        return false;
    }
    index = 0;
    if (ids->length != 0) {
        FindInVector(ids, msgid, kFindInsertPosition, &index);
    }
    S3RE_CALL(kInsertAt, watcom::WordVectorInsertAt)(reinterpret_cast<watcom::VectorBase*>(ids), nullptr, index,
                                                     Word(msgid));
    return true;
}

}  // namespace

using ReceivedAcknowledgeFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t msgid);

// Purpose: Handles the acknowledgement of a sent message block: advances
// the in-sequence acknowledgement counter, adds the block's sends and bytes
// to the statistics and forgets the block.
std::uint32_t __fastcall Lobby_CPlayerProtocol_ReceivedAcknowledge(void* self, void* /*edx*/, std::uint32_t msgid) {
    auto* const p = static_cast<PlayerAckFields*>(self);
    if (!RecordAcknowledged(p, &msgid)) {
        return 0;
    }
    if (p->state == kStateAnswered && msgid == kOpeningMessageId) {
        p->state = kStateOpen;
    }
    if (Find(&p->unacknowledged, msgid) == 0) {
        protocol::CheckFailedFormatted(texts::kNonAckContainsMsgid, kLineContains, texts::kInvalidId, msgid);
    }
    const std::uint32_t* const sends =
        static_cast<const std::uint32_t*>(Ptr(ValueBefore(FindOrInsertNode(&p->sends, msgid), kCountBeforeNode)));
    void* const block = Ptr(ValueBefore(FindOrInsertNode(&p->unacknowledged, msgid), kBlockBeforeNode));
    p->ackedBytes += S3RE_CALL(kBlockSize, Lobby_CLMMessageBlock_GetSize)(block, nullptr) * *sends;
    p->ackedSends += *static_cast<const std::uint32_t*>(
        Ptr(ValueBefore(FindOrInsertNode(&p->sends, msgid), kCountBeforeNode)));
    p->ackedBlocks += 1;
    const auto* most = static_cast<const std::int32_t*>(
        Ptr(S3RE_CALL(kFindOrInsert, Lobby_DictFindOrInsert_60a7a0)(&p->sends, nullptr, Word(&msgid))));
    if (p->maxSends < *most) {
        p->maxSends = *static_cast<const std::int32_t*>(
            Ptr(S3RE_CALL(kFindOrInsert, Lobby_DictFindOrInsert_60a7a0)(&p->sends, nullptr, Word(&msgid))));
    }
    S3RE_CALL(kRemoveKey, Lobby_RemoveKey_609c10)(&p->sends, nullptr, Word(&msgid));
    return S3RE_CALL(kRemoveKey, Lobby_RemoveKey_609c10)(&p->unacknowledged, nullptr, Word(&msgid));
}

S3RE_HOOK(0x006051d0, Lobby_CPlayerProtocol_ReceivedAcknowledge, ReceivedAcknowledgeFn,
          Original_Lobby_CPlayerProtocol_ReceivedAcknowledge, Lobby_CPlayerProtocol_ReceivedAcknowledge);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h heap): a CPlayerProtocol at scene 0x100 (random
// bytes), its out-of-order id vector +0x140 (the real
// WCValSortedVector<uint> vtable: real find, insertAt, RemoveAt) holding
// 0..6 sorted ids near +0x198 at 0x1000, msgid near +0x198 (in sequence,
// ahead, behind, or already held). The skip-list operations are recording
// stubs: base_find finds the key in +0x20 always (the failed check is not
// generated) and in +0xc0 mostly (else base_insert); the nodes are scene addresses after a block (at
// 0x2000, with a random size) and a dword count (0x2100); 0x60a7a0 returns
// the count's address. Compared: EAX, the scene, the heap, the logs.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kPlayer = 0x100;
constexpr std::size_t kIds = 0x1000;
constexpr std::size_t kBlock = 0x2000;
constexpr std::size_t kCount = 0x2100;
constexpr std::size_t kInsertedCount = 0x2200;
constexpr std::size_t kBlockBytes = 0x2400;

bool g_sendsFound = true;

std::uint32_t FindEffect(CGameData*, std::uint32_t self, const std::uint32_t*) {
    if (self == kPlayer + offsetof(PlayerAckFields, unacknowledged)) {
        return test::scene::SceneAt(kBlock + kBlockBeforeNode);
    }
    return g_sendsFound ? test::scene::SceneAt(kCount + kCountBeforeNode) : 0;
}

std::uint32_t InsertEffect(CGameData*, std::uint32_t, const std::uint32_t*) {
    return test::scene::SceneAt(kInsertedCount + kCountBeforeNode);
}

std::uint32_t FindOrInsertEffect(CGameData*, std::uint32_t, const std::uint32_t*) {
    return test::scene::SceneAt(kCount);
}

void Compare(test::Context& ctx, ReceivedAcknowledgeFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    for (int n = 0; n < cases; ++n) {
        std::memset(initial.data(), 0, initial.size());
        rng.Fill(initial.data() + kPlayer, sizeof(PlayerAckFields));
        rng.Fill(initial.data() + kCount, 4);
        rng.Fill(initial.data() + kInsertedCount, 4);
        if (rng.Chance(1, 2)) {
            initial[kCount + 1] = initial[kCount + 2] = initial[kCount + 3] = 0;
        }
        auto* p = reinterpret_cast<PlayerAckFields*>(initial.data() + kPlayer);
        const std::uint32_t base = rng.Chance(1, 4) ? rng.Next32() : rng.Below(50);
        p->acknowledged = base;
        if (rng.Chance(1, 3)) {
            p->state = rng.Chance(1, 2) ? kStateAnswered : rng.Below(8);
        }
        std::vector<std::uint32_t> ids;
        std::uint32_t next = base + 2;
        const std::uint32_t count = rng.Below(7);
        for (std::uint32_t i = 0; i < count; ++i) {
            ids.push_back(next);
            next += 1 + (rng.Chance(1, 2) ? 0 : rng.Below(3));
        }
        std::uint32_t msgid = 0;
        switch (rng.Below(5)) {
        case 0: msgid = base + 1; break;
        case 1: msgid = ids.empty() ? base + 3 : ids[rng.Below(count)]; break;
        case 2: msgid = base - rng.Below(3); break;
        case 3: msgid = 1; break;
        default: msgid = base + 2 + rng.Below(10); break;
        }
        const bool sendsFound = rng.Chance(3, 4);
        const std::uint32_t blockSize = 4 + rng.Below(60);
        auto run = [&](ReceivedAcknowledgeFn f) {
            g_sendsFound = sendsFound;
            test::CalleeStubs stubs;
            stubs.Install<1, kBaseFind>(&FindEffect);
            stubs.Install<1, kBaseInsert>(&InsertEffect);
            stubs.Install<1, kFindOrInsert>(&FindOrInsertEffect);
            stubs.Install<1, kRemoveKey>();
            test::scene::RunOptions options;
            return test::scene::Run(
                initial.data(), options,
                [&] {
                    auto* q = reinterpret_cast<PlayerAckFields*>(test::scene::ScenePtr(kPlayer));
                    q->outOfOrder.vtable = vtables::kWCValSortedVector_uint;
                    q->outOfOrder.unk04 = 0x6a;
                    q->outOfOrder.data = test::scene::SceneAt(kIds);
                    q->outOfOrder.capacity = 16;
                    q->outOfOrder.filled = static_cast<std::int32_t>(count);
                    q->outOfOrder.length = count;
                    q->outOfOrder.grow = 5;
                    for (std::uint32_t i = 0; i < count; ++i) {
                        test::scene::Put32(kIds + 4 * i, ids[i]);
                    }
                    // The block: CLMMessageBlock {vtable, CMemoryBlock {vtable, data, reserved, used}, ...}.
                    test::scene::Put32(kBlock, vtables::kCLMMessageBlock);
                    test::scene::Put32(kBlock + 8, test::scene::SceneAt(kBlockBytes));
                    test::scene::Put32(kBlock + 0xc, blockSize);
                    test::scene::Put32(kBlock + 0x10, blockSize);
                    return f(q, nullptr, msgid);
                },
                &stubs);
        };
        const test::scene::Result a = run(Original_Lobby_CPlayerProtocol_ReceivedAcknowledge);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0, "ReceivedAcknowledge", n)) {
            return;
        }
    }
}

// Wrong: the blocks counter is not counted.
std::uint32_t __fastcall WrongReceivedAcknowledge(void* self, void* edx, std::uint32_t msgid) {
    const std::uint32_t before = static_cast<PlayerAckFields*>(self)->ackedBlocks;
    const std::uint32_t r = Lobby_CPlayerProtocol_ReceivedAcknowledge(self, edx, msgid);
    static_cast<PlayerAckFields*>(self)->ackedBlocks = before;
    return r;
}

}  // namespace

S3RE_TEST(LobbyReceivedAcknowledge_MatchOriginal) {
    Compare(ctx, &Lobby_CPlayerProtocol_ReceivedAcknowledge, 3000);
}

S3RE_TEST(LobbyReceivedAcknowledge_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongReceivedAcknowledge, 300);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
