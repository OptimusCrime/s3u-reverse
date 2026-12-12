// CNetThread::OnLogicCurrentStep (0x0046c170, Dirk\Net.cpp; was
// Net_sub_46c170; r18-part3). thiscall (const message*) ret 4; message
// type 0x20 of CNetThread::Step (net_thread_step.cpp). Named from its DebugLog.
//
//   tick = message dword +4; +0x84 counted up; +0x1d4[+0x9c] = tick; with
//   the byte +0x88 a DebugLog 0x428720 (0x69cb80, tick, +0x224). When tick
//   < +0x224 and the skip map +0xc8 finds tick + 1 (key at +0x140,
//   base_find 0x60bab0): each pointer of that entry's vector (the map's
//   "find, else insert" 0x60bab0 / 0x60bbe0 looked up again for every
//   access; node - 0x1c is the vector) passed on: MessageQueue::Push
//   0x4309c0 on +0x4c (*element, size byte of **element / 4, 0); then the
//   entry's pointers deleted (0x49d980 and operator delete), the vector
//   resized to 0 (0x429a00), its length 0 and the key removed (base_remove
//   0x60be20). Then when tick >= +0x224, +0x80 counted up; with the byte
//   +0x8a and tick + 1 == +0x8c a local message {4, 0, 4, 1} pushed (1
//   dword, 0); finally a local message {2, 0, 8, 1, +0x224} pushed (2
//   dwords, 1). EAX: the last Push's.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/texts.h"
#include "game/ui/member_test_kit.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
std::uint32_t __fastcall WCSkipNonTempBase_BaseFind(void* self, void*,
                                                    std::uint32_t key);  // watcom/skiplist_ops.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseInsert(void* self, void*,
                                                      std::uint32_t key);  // watcom/skiplist_ops.cpp
std::uint32_t __fastcall WCSkipNonTempBase_BaseRemove(void* self, void*,
                                                      std::uint32_t key);  // watcom/skiplist_ops.cpp
}  // namespace s3re::watcom
namespace s3re::game {
std::uint32_t __fastcall Net_DeletePointee_49d980(void* self, void*);  // game/framework/framework_helpers.cpp
}  // namespace s3re::game

namespace s3re::game {

namespace {

constexpr std::uintptr_t kDebugLog = 0x00428720;       // DebugLog (cdecl)
constexpr std::uintptr_t kMapFind = 0x0060bab0;        // WCSkipNonTempBase::base_find
constexpr std::uintptr_t kMapInsert = 0x0060bbe0;      // WCSkipNonTempBase::base_insert
constexpr std::uintptr_t kMapRemove = 0x0060be20;      // WCSkipNonTempBase::base_remove
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;     // watcom::PtrVector::IndexCheck
constexpr std::uintptr_t kQueuePush = 0x004309c0;      // MessageQueue::Push(data, dwords, flag)
constexpr std::uintptr_t kDeletePointee = 0x0049d980;  // Net::DeletePointee_49d980
constexpr std::uintptr_t kPtrVectorResize = 0x00429a00;  // watcom::PtrVector::resize
const std::uint32_t kTickLogFormat = texts::kNetOnLogicCurrentStep.address();
constexpr std::uint32_t kNodeValue = 0x1c;             // a map node's value lies 0x1c before the returned pointer
constexpr std::uint32_t kHistory = 0x1d4;

#pragma pack(push, 1)
struct NetThreadTickView {
    std::uint8_t unk000[0x4c];
    std::uint32_t queue;  // +0x4c the logic message queue
    std::uint8_t unk050[0x80 - 0x50];
    std::uint32_t late_ticks;   // +0x80
    std::uint32_t tick_count;   // +0x84
    std::uint8_t log_ticks;     // +0x88
    std::uint8_t unk089;
    std::uint8_t ack_enabled;   // +0x8a
    std::uint8_t unk08b;
    std::uint32_t ack_tick;     // +0x8c
    std::uint8_t unk090[0x9c - 0x90];
    std::uint32_t history_slot;  // +0x9c
    std::uint8_t unk0a0[0xc8 - 0xa0];
    std::uint8_t map[0x78];      // +0xc8 the skip map (tick -> vector of messages)
    std::uint32_t map_key;       // +0x140
    std::uint8_t unk144[0x224 - 0x144];
    std::uint32_t limit;         // +0x224
};
struct TickMessage {
    std::uint8_t type;
    std::uint8_t unk1;
    std::uint8_t size;
    std::uint8_t unk3;
    std::uint32_t value;
};
#pragma pack(pop)
static_assert(offsetof(NetThreadTickView, map_key) == 0x140);
static_assert(offsetof(NetThreadTickView, limit) == 0x224);

using Member1 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a);
using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t Push(std::uint32_t queue, std::uint32_t data, std::uint32_t dwords, std::uint32_t flag) {
    return reinterpret_cast<Member3>(kQueuePush)(queue, nullptr, data, dwords, flag);
}

// The map entry of `key` (find, else insert); null when both fail.
watcom::VectorBase* Entry(NetThreadTickView* thread, std::uint32_t key) {
    thread->map_key = key;
    std::uint32_t node =
        S3RE_CALL(kMapFind, watcom::WCSkipNonTempBase_BaseFind)(thread->map, nullptr, Word(&thread->map_key));
    if (node == 0) {
        node = S3RE_CALL(kMapInsert, watcom::WCSkipNonTempBase_BaseInsert)(thread->map, nullptr,
                                                                           Word(&thread->map_key));
        if (node == 0) {
            return nullptr;
        }
    }
    return reinterpret_cast<watcom::VectorBase*>(static_cast<std::uintptr_t>(node - kNodeValue));
}

// &vector[index] through the bounds check.
std::uint32_t* Element(watcom::VectorBase* v, std::uint32_t index) {
    const std::uint32_t at =
        S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(reinterpret_cast<watcom::PtrVector*>(v), nullptr, index);
    return reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(v->data)) + at;
}

}  // namespace

using OnLogicCurrentStepFn = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, const TickMessage* message);

std::uint32_t __fastcall CNetThread_OnLogicCurrentStep(std::uint32_t self, void* edx, const TickMessage* message);

S3RE_HOOK(0x0046c170, CNetThread_OnLogicCurrentStep, OnLogicCurrentStepFn, Original_CNetThread_OnLogicCurrentStep,
          CNetThread_OnLogicCurrentStep);

// Purpose: Probably the net thread's handling of a "tick" message: passes
// the commands stored for the next tick on to the logic and acknowledges.
std::uint32_t __fastcall CNetThread_OnLogicCurrentStep(std::uint32_t self, void*, const TickMessage* message) {
    auto* const thread = reinterpret_cast<NetThreadTickView*>(static_cast<std::uintptr_t>(self));
    TickMessage ack{4, 0, 4, 1, 0};
    TickMessage done{2, 0, 8, 1, 0};
    const std::uint32_t tick = message->value;
    ack.value = tick;
    ++thread->tick_count;
    reinterpret_cast<std::uint32_t*>(reinterpret_cast<std::uint8_t*>(thread) + kHistory)[thread->history_slot] =
        tick;  // raw-ok: the tick history array
    if (thread->log_ticks != 0) {
        S3RE_CALL_AS(kDebugLog, Hooked_DebugLog, void(__cdecl*)(std::uint32_t, std::uint32_t, std::uint32_t))(
            kTickLogFormat, tick, thread->limit);
    }
    if (tick < thread->limit) {
        thread->map_key = tick + 1;
        if (S3RE_CALL(kMapFind, watcom::WCSkipNonTempBase_BaseFind)(thread->map, nullptr,
                                                                    Word(&thread->map_key)) != 0) {
            // 0x46c21d: pass each stored message on.
            for (std::uint32_t j = 0;; ++j) {
                watcom::VectorBase* const v = Entry(thread, tick + 1);
                if (j >= v->length) {
                    break;
                }
                const std::uint32_t* const first = Element(Entry(thread, tick + 1), j);
                const std::uint32_t* const second = Element(Entry(thread, tick + 1), j);
                const std::uint32_t inner = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(*first));
                const std::uint32_t dwords = reinterpret_cast<const TickMessage*>(static_cast<std::uintptr_t>(inner))->size >> 2;
                const std::uint32_t data = *reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(*second));
                Push(thread->queue, data, dwords, 0);
            }
            // 0x46c2e7: delete them and forget the tick.
            watcom::VectorBase* const v = Entry(thread, tick + 1);
            for (std::uint32_t k = 0; k < v->length; ++k) {
                const std::uint32_t object = reinterpret_cast<const std::uint32_t*>(static_cast<std::uintptr_t>(v->data))[k];
                if (object != 0) {
                    S3RE_CALL(kDeletePointee, Net_DeletePointee_49d980)(
                        reinterpret_cast<void*>(static_cast<std::uintptr_t>(object)), nullptr);
                    msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(object)));
                }
            }
            S3RE_CALL(kPtrVectorResize, watcom::PtrVector_Resize)(reinterpret_cast<watcom::PtrVector*>(v), nullptr,
                                                                  0);
            v->length = 0;
            thread->map_key = tick + 1;
            S3RE_CALL(kMapRemove, watcom::WCSkipNonTempBase_BaseRemove)(thread->map, nullptr,
                                                                        Word(&thread->map_key));
        }
    }
    if (tick >= thread->limit) {
        ++thread->late_ticks;
    }
    if (thread->ack_enabled != 0 && tick + 1 == thread->ack_tick) {
        Push(thread->queue, Word(&ack), 1, 0);
    }
    done.value = thread->limit;
    return Push(thread->queue, Word(&done), done.size >> 2, 1);
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::size_t kMessage = 0x3000;
constexpr std::size_t kVector = 0x3020;   // the map entry's vector (node value)
constexpr std::size_t kMode = 0x3060;     // byte: how the map stubs answer
constexpr std::size_t kData = 0x3100;     // the vector's pointers (up to 4)
constexpr std::size_t kCells = 0x3200;    // the objects (each points at a message)
constexpr std::size_t kInner = 0x3300;    // the messages (0x10 each)

std::uint32_t Mode() { return *reinterpret_cast<const std::uint8_t*>(kit::Current().base + kMode) % 4; }
std::uint32_t Node() { return static_cast<std::uint32_t>(kit::Current().base + kVector + kNodeValue); }

std::uint32_t CountOf(std::uint32_t callee) {
    std::uint32_t n = 0;
    for (const kit::Call& c : *kit::Current().log) {
        n += c.callee == callee ? 1 : 0;
    }
    return n;
}

// base_find: mode 0 never; 1 always; 2 and 3 only the first time.
std::uint32_t __fastcall FindStub(std::uint32_t self, void*, std::uint32_t key) {
    const std::uint32_t mode = Mode();
    const bool first = CountOf(static_cast<std::uint32_t>(kMapFind)) == 0;
    const std::uint32_t args[2] = {key, 0};
    kit::Record(static_cast<std::uint32_t>(kMapFind), self, args, 1);
    return mode == 1 || (mode >= 2 && first) ? Node() : 0;
}
// MessageQueue::Push: records a hash of the pushed dwords (the frame bytes
// behind a local message differ).
std::uint32_t __fastcall PushStub(std::uint32_t self, void*, std::uint32_t data, std::uint32_t dwords,
                                  std::uint32_t flag) {
    std::uint32_t hash = 2166136261u;
    for (std::uint32_t i = 0; i < dwords * 4; ++i) {
        hash = (hash ^ reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(data))[i]) * 16777619u;
    }
    const std::uint32_t args[4] = {dwords, flag, hash, 0};
    return kit::Record(static_cast<std::uint32_t>(kQueuePush), self, args, 3, false);
}
// base_insert: always the node.
std::uint32_t __fastcall InsertStub(std::uint32_t self, void*, std::uint32_t key) {
    const std::uint32_t args[2] = {key, 0};
    kit::Record(static_cast<std::uint32_t>(kMapInsert), self, args, 1);
    return Node();
}

void Setup(test::Rng& r, std::uint8_t* b) {
    const std::uint32_t limit = r.Below(40);
    kit::Put(b, kThis + 0x224, limit);
    kit::Put(b, kMessage + 4, r.Below(48));
    kit::Put(b, kThis + 0x9c, r.Below(16));
    kit::Put(b, kThis + 0x8c, r.Below(48));
    if (r.Chance(1, 2)) {
        b[kThis + 0x8a] = 0;
    }
    const std::uint32_t length = r.Below(5);
    kit::Put(b, kVector + 0x14, length);
    kit::Put(b, kVector + 0x10, length);
    kit::Put(b, kVector + 0xc, 4);
    kit::Link(b, kVector + 8, kData);
    for (std::uint32_t k = 0; k < 4; ++k) {
        // Never null: the passing-on loop reads every element (the original
        // would fault on a null one before its delete loop's null check).
        kit::Link(b, kData + 4 * k, kCells + 8 * k);
        kit::Link(b, kCells + 8 * k, kInner + 0x10 * k);
    }
}

int CompareAll(test::Context& ctx, OnLogicCurrentStepFn ours, int cases) {
    const int before = ctx.failures();
    kit::Stubs stubs;
    stubs.Cdecl<kDebugLog, 3>()
        .This<kMapRemove, 1>()
        .This<kDeletePointee, 0>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    test::ScopedJump find(kMapFind, reinterpret_cast<const void*>(&FindStub));
    test::ScopedJump insert(kMapInsert, reinterpret_cast<const void*>(&InsertStub));
    test::ScopedJump push(kQueuePush, reinterpret_cast<const void*>(&PushStub));
    kit::Compare(
        ctx, "OnLogicCurrentStep", cases, Setup,
        [&](std::uintptr_t base, test::Rng&) {
            return Original_CNetThread_OnLogicCurrentStep(static_cast<std::uint32_t>(base + kThis), nullptr,
                                                         reinterpret_cast<const TickMessage*>(base + kMessage));
        },
        [&](std::uintptr_t base, test::Rng&) {
            return ours(static_cast<std::uint32_t>(base + kThis), nullptr,
                        reinterpret_cast<const TickMessage*>(base + kMessage));
        });
    return ctx.failures() - before;
}

// Wrong: the late counter counts the in-time ticks.
std::uint32_t __fastcall WrongLate(std::uint32_t self, void* edx, const TickMessage* message) {
    auto* const thread = reinterpret_cast<NetThreadTickView*>(static_cast<std::uintptr_t>(self));
    const bool late = message->value >= thread->limit;
    const std::uint32_t result = CNetThread_OnLogicCurrentStep(self, edx, message);
    if (!late) {
        ++thread->late_ticks;
    }
    return result;
}

}  // namespace

S3RE_TEST(NetOnLogicCurrentStep_MatchOriginal) {
    S3RE_EXPECT_EQ(CompareAll(ctx, &CNetThread_OnLogicCurrentStep, 2000), 0);
}

S3RE_TEST(NetOnLogicCurrentStep_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareAll(probe, &WrongLate, 2000) > 0);
}

}  // namespace s3re::game
