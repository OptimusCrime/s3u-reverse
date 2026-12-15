// CPlayerProtocol::TakeInSequence (0x00605a40, Dirk\protocol.cpp; was
// Lobby_sub_605a40; r18-part7; our name, as protocol_player_state.cpp
// calls it): (unsigned msgid) ret 4, called by ReceiveBlock 0x605970 and
// 0x6079d0. Layout as in protocol_player_state.cpp: +0x15c a sorted dword
// vector of ids received out of order (length +0x170), +0x178 the ids
// waiting for an acknowledgement (length +0x18c), +0x194 the last id taken
// in sequence, +0x270 the most out-of-order ids seen.
//
// The check "msgid < UINT_MAX" (line 1430; protocol::CheckFailed). Then:
//   msgid == +0x194 + 1: +0x194 = msgid, taken; then while the out-of-order
//     vector is not empty and its first entry (IndexCheck(0) 0x428ee0) is
//     +0x194 + 1: it is removed (an empty vector: the error hook 0x59f200;
//     else RemoveAt(IndexCheck(0)) 0x60b1e0) and +0x194 += 1.
//   msgid above that (unsigned): unless the vector is not empty and its
//     slot 3 (find (&msgid, 0, &at)) finds it: at = 0, slot 3 (&msgid, 3,
//     &at) when not empty (the insert position), insertAt(at, &msgid)
//     0x428d10; taken.
//   below: nothing.
// +0x270 = max(+0x270, the out-of-order vector's length) (unsigned). When
// taken: at = 0, the acknowledgement vector's slot 3 (&msgid, 3, &at) when
// not empty, insertAt(at, &msgid). AL = taken (callers read AL only).
// The pointers passed are the original's argument slot; ours pass a local
// copy (the callees only read it).
// Known difference: the failed check leaks its two strings (as the other
// protocol checks); the test does not generate it.

#include "game/call.h"
#include "game/net/protocol.h"
#include "game/texts.h"
#include "hooks.h"
#include "test/difftest.h"
#include "test/scene.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            std::uint32_t value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom
namespace s3re::game {
void NoOp();  // game/ai/ai_constant_slots.cpp
std::uint32_t __fastcall Lobby_DwordVector_RemoveAt_60b1e0(void* self, void*,
                                                           std::uint32_t index);  // game/net/protocol_lists.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

using watcom::VectorBase;

#pragma pack(push, 1)
struct SequenceState {
    std::uint8_t unk000[0x15c];
    VectorBase outOfOrder;      // +0x15c sorted ids received ahead of sequence
    VectorBase pending;         // +0x178 ids waiting for an acknowledgement
    std::uint32_t nextReceived;  // +0x194 the last id taken in sequence
    std::uint8_t unk198[0x270 - 0x198];
    std::uint32_t maxOutOfOrder;  // +0x270
};
#pragma pack(pop)
static_assert(offsetof(SequenceState, outOfOrder) == 0x15c);
static_assert(offsetof(SequenceState, pending) == 0x178);
static_assert(offsetof(SequenceState, nextReceived) == 0x194);
static_assert(offsetof(SequenceState, maxOutOfOrder) == 0x270);

constexpr std::uint32_t kMaxId = 0xFFFFFFFFu;  // UINT_MAX
constexpr std::int32_t kLineMsgId = 1430;
constexpr std::uint32_t kSlotFind = 3;  // +0xc: (const T*, mode, int* at)
constexpr std::uint32_t kFindContains = 0;
constexpr std::uint32_t kFindInsertAt = 3;

constexpr std::uintptr_t kIndexCheck = 0x00428ee0;   // watcom::PtrVector::IndexCheck(i)
constexpr std::uintptr_t kRemoveAt = 0x0060b1e0;     // Lobby_DwordVector_RemoveAt_60b1e0
constexpr std::uintptr_t kInsertAt = 0x00428d10;     // insertAt(index, &value)
constexpr std::uintptr_t kErrorHook = 0x0059f200;    // the library's empty error hook

using Fn0 = std::uint32_t(__fastcall*)(VectorBase* self, void* edx);
using FindFn = std::uint32_t(__fastcall*)(VectorBase* self, void* edx, const std::uint32_t* value,
                                          std::uint32_t mode, std::int32_t* at);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

std::uint32_t Find(VectorBase* v, const std::uint32_t* value, std::uint32_t mode, std::int32_t* at) {
    const auto* vtable = reinterpret_cast<const FindFn*>(static_cast<std::uintptr_t>(v->vtable));
    return vtable[kSlotFind](v, nullptr, value, mode, at);
}

// The sorted insert: at = 0, the position from slot 3 when not empty.
void InsertSorted(VectorBase* v, const std::uint32_t* value) {
    std::int32_t at = 0;
    if (v->length != 0) {
        Find(v, value, kFindInsertAt, &at);
    }
    S3RE_CALL(kInsertAt, watcom::WordVectorInsertAt)(v, nullptr, static_cast<std::uint32_t>(at), Word(value));
}

}  // namespace

using TakeInSequenceFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t msgid);

// Purpose: Records a received message id of a lobby player connection:
// advances the in-sequence counter (also over ids that arrived early),
// remembers ids that arrived ahead of sequence, and queues the id for
// acknowledgement; tells whether the id was new.
std::uint32_t __fastcall Lobby_CPlayerProtocol_TakeInSequence(void* selfPtr, void* /*edx*/, std::uint32_t msgid) {
    auto* self = static_cast<SequenceState*>(selfPtr);
    const std::uint32_t id = msgid;
    if (id >= kMaxId) {
        protocol::CheckFailed(texts::kMsgIdBelowMax, kLineMsgId);
    }
    bool taken = false;
    VectorBase* const early = &self->outOfOrder;
    if (id == self->nextReceived + 1) {
        self->nextReceived = id;
        taken = true;
        while (early->length != 0) {
            const std::uint32_t first = S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
                reinterpret_cast<watcom::PtrVector*>(early), nullptr, 0);
            const auto* data = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(early->data));
            if (data[first] != self->nextReceived + 1) {
                break;
            }
            if (early->length == 0) {
                S3RE_CALL_AS(kErrorHook, NoOp, Fn0)(early, nullptr);
            } else {
                const std::uint32_t at = S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(
                    reinterpret_cast<watcom::PtrVector*>(early), nullptr, 0);
                S3RE_CALL(kRemoveAt, Lobby_DwordVector_RemoveAt_60b1e0)(early, nullptr, at);
            }
            ++self->nextReceived;
        }
    } else if (id > self->nextReceived + 1) {
        std::int32_t at = 0;
        if (early->length == 0 || Find(early, &id, kFindContains, &at) == 0) {
            InsertSorted(early, &id);
            taken = true;
        }
    }
    if (self->maxOutOfOrder <= early->length) {
        self->maxOutOfOrder = early->length;
    }
    if (taken) {
        InsertSorted(&self->pending, &id);
    }
    return taken ? 1 : 0;
}

S3RE_HOOK(0x00605a40, Lobby_CPlayerProtocol_TakeInSequence, TakeInSequenceFn,
          Original_Lobby_CPlayerProtocol_TakeInSequence, Lobby_CPlayerProtocol_TakeInSequence);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (test/scene.h): the protocol at scene 0x100; both vectors with the
// fake thiscall vtable (slot 3 records and returns 0/1 by the run's Rng,
// writing a valid position), their blocks in the scene (capacity 8, 0..6
// entries; the out-of-order one often holding the ids that follow +0x194);
// IndexCheck, RemoveAt and insertAt are the real ones. msgid around +0x194
// + 1 or random (not UINT_MAX). Compared: AL, the scene, the heap and the
// logs.
// ---------------------------------------------------------------------------

namespace {

constexpr std::size_t kSelf = 0x100;
constexpr std::size_t kEarlyBlock = 0x600;
constexpr std::size_t kPendingBlock = 0x700;

void PutVector(test::Rng& rng, std::size_t at, std::size_t block, std::uint32_t first, bool consecutive) {
    const std::uint32_t length = rng.Chance(1, 4) ? 0 : 1 + rng.Below(6);
    test::scene::Put32(at, test::scene::ThisVtableAddress());
    test::scene::Put32(at + offsetof(VectorBase, data), test::scene::SceneAt(block));
    test::scene::Put32(at + offsetof(VectorBase, capacity), 8);
    test::scene::Put32(at + offsetof(VectorBase, filled), length);
    test::scene::Put32(at + offsetof(VectorBase, length), length);
    test::scene::Put32(at + offsetof(VectorBase, grow), rng.Below(4));
    for (std::uint32_t i = 0; i < length; ++i) {
        test::scene::Put32(block + 4 * i, consecutive ? first + i : rng.Next32());
    }
}

void Compare(test::Context& ctx, TakeInSequenceFn ours, int cases) {
    test::Rng& rng = ctx.rng();
    test::scene::State& state = test::scene::Current();
    std::vector<std::uint8_t> initial(test::scene::kSceneBytes);
    test::scene::ThisSlot(kSlotFind * 4, 3);
    state.thisResult = [](int, std::uint32_t self, std::uint32_t* args) -> std::uint32_t {
        test::scene::State& s = test::scene::Current();
        std::uint32_t length = 0;
        std::memcpy(&length, reinterpret_cast<const void*>(static_cast<std::uintptr_t>(self) + 0x14), 4);
        const std::int32_t at = static_cast<std::int32_t>(s.rng.Below(length + 1));
        std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(args[2])), &at, 4);
        return s.rng.Chance(1, 3) ? 1 : 0;
    };
    for (int n = 0; n < cases; ++n) {
        rng.Fill(state.scene, 0x800);
        const std::uint32_t next = rng.Chance(1, 8) ? rng.Next32() : rng.Below(100);
        test::scene::Put32(kSelf + 0x194, next);
        PutVector(rng, kSelf + 0x15c, kEarlyBlock, next + 2, rng.Chance(2, 3));
        PutVector(rng, kSelf + 0x178, kPendingBlock, 0, false);
        if (rng.Chance(1, 2)) {
            test::scene::Put32(kSelf + 0x270, rng.Below(8));
        }
        std::memcpy(initial.data(), state.scene, initial.size());
        std::uint32_t msgid = rng.Chance(1, 2) ? next + 1 : next + rng.Below(5) - 2;
        if (rng.Chance(1, 8)) {
            msgid = rng.Next32();
        }
        if (msgid == kMaxId) {
            msgid = 0;
        }
        test::scene::RunOptions options;
        options.seed = rng.Next64();
        auto run = [&](TakeInSequenceFn f) {
            return test::scene::Run(initial.data(), options,
                                    [&] { return f(test::scene::ScenePtr(kSelf), nullptr, msgid); });
        };
        const test::scene::Result a = run(Original_Lobby_CPlayerProtocol_TakeInSequence);
        const test::scene::Result b = run(ours);
        if (!test::scene::Same(ctx, a, b, 0xFFu, "TakeInSequence", n)) {
            break;
        }
    }
    state.thisResult = nullptr;
}

// Wrong: +0x270 is not updated.
std::uint32_t __fastcall WrongTake(void* self, void* edx, std::uint32_t msgid) {
    const std::uint32_t saved = static_cast<SequenceState*>(self)->maxOutOfOrder;
    const std::uint32_t result = Lobby_CPlayerProtocol_TakeInSequence(self, edx, msgid);
    static_cast<SequenceState*>(self)->maxOutOfOrder = saved;
    return result;
}

}  // namespace

S3RE_TEST(LobbyTakeInSequence_MatchOriginal) {
    Compare(ctx, &Lobby_CPlayerProtocol_TakeInSequence, 4000);
}

S3RE_TEST(LobbyTakeInSequence_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, &WrongTake, 500);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
