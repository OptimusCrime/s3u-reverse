// CNetThread::OnPingTimeReceived (0x0046ec90; was Net_sub_46ec90;
// Dirk\Net.cpp, wip/r18-part4). thiscall (player, ping ms) ret 8. Callers:
// CNetThread::OnNetAnnounce and CNetThread::OnNetAcknowledge 0x46d190.
//
//   With debug logging DebugLog "NET: Ping time received %u, %u" (player,
//   ping). The player's ring of the last 30 pings (+0x470 + player * 120;
//   its next index +0x420, its count +0xdd0, its sum +0x3d0): an empty
//   slot (-1) adds the ping to the sum and counts it, a filled one adds
//   ping - old; the slot = ping, the index + 1 modulo 30.
//   The first `count` ring slots are put into a local
//   WCValSortedVector<unsigned long> (0x472920(10, 5), vtable 0x657688;
//   find slot 3 with mode 3 on a non-empty vector, insertAt 0x428d10; the
//   position goes through the ping argument's stack slot, see below).
//   The player's average (+0x380, the field PostStatus reports): 0, then
//   with fewer than 10 sorted pings their sum / their number (operator[]'s
//   check 0x428ee0; no pings: the original divides by zero), otherwise
//   the sum of sorted entries n - 10 .. n - 3 >> 3 (the eight middle
//   ones); the sum is kept in the field while it grows.
//   The worst average: ping (+0x37c) = 0; over the settings' player ids of
//   type 1 (a local WCValVector<int> as in net_thread_min_step.cpp):
//   a larger average becomes ping and its id `worst`; a player with fewer
//   than 2 pings clears the "all measured" flag. All measured (also with no
//   ids): CNetThread::SetTimesFromPing 0x46f100, then with debug logging
//   DebugLog "NET: Timings angepaßt an Spieler %i mit Ping von %u. ..."
//   (worst, ping, +0x22c, +0x228, +0x238, +0x230).
//   `worst` starts as the ping argument's stack slot, which the sorting
//   loop overwrote with each insert position (0 before each find); ours
//   keeps the same value. It only reaches the log.
//   The locals destroyed: the sorted vector (vtable 0x6576a0, its block
//   freed, vtable 0x655438), the ids (vtable 0x655a5c, its block freed).
//   EAX: operator delete's for the ids' block, 0 without one.

#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/member_test_kit.h"
#include "game/vtables.h"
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
namespace s3re::game {
std::uint32_t __fastcall WCIntVector_Construct(void* self, void*, std::uint32_t capacity,
                                               std::uint32_t b);  // game/framework/framework_small.cpp
watcom::VectorBase* __fastcall GameSettings_SortedPlayerIdsOfType1(
    ::s3re::game::GameSettings* self, void*, watcom::VectorBase* result);  // game/ui/game_settings_ids.cpp
std::uint32_t __fastcall WCIntVector_Destroy(void* self, void*);           // game/framework/framework_small.cpp
std::uint32_t __fastcall CNetThread_SetTimesFromPing(::s3re::game::net::NetThread* self,
                                                     void*);  // game/net/net_thread_timing.cpp
}  // namespace s3re::game
namespace s3re::watcom {
::s3re::watcom::VectorBase* __fastcall VectorConstructor_472920(::s3re::watcom::VectorBase* self, void*,
                                                                std::uint32_t capacity,
                                                                std::uint32_t grow);  // watcom/bare_vectors.cpp
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            std::uint32_t value);  // watcom/vector_insert.cpp
std::uint32_t __fastcall DwordVector_Assign(::s3re::watcom::VectorBase* self, void*,
                                            const ::s3re::watcom::VectorBase* from);  // watcom/vector_copies.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using net::NetThread;
using watcom::VectorBase;

constexpr std::uintptr_t kIntVectorConstruct = 0x004376b0;  // WCValVector<int>(capacity, grow)
constexpr std::uintptr_t kSortedConstruct = 0x00472920;     // WCVectorBase<unsigned long>(capacity, grow)
constexpr std::uintptr_t kSortedPlayerIds = 0x00434cd0;     // GameSettings::SortedPlayerIdsOfType1(result)
constexpr std::uintptr_t kIntVectorResize = 0x00429a00;
constexpr std::uintptr_t kIntVectorAssign = 0x00463ab0;
constexpr std::uintptr_t kIntVectorDestroy = 0x00414590;    // ~WCBareVectorBase<int>
constexpr std::uintptr_t kIndexCheck = 0x00428ee0;          // operator[]'s index check
constexpr std::uintptr_t kInsertAt = 0x00428d10;            // insertAt(pos, value*)
constexpr std::uintptr_t kSetTimesFromPing = 0x0046f100;    // CNetThread::SetTimesFromPing
constexpr std::uint32_t kCapacity = 10;
constexpr std::uint32_t kGrow = 5;
constexpr std::uint32_t kRingSize = 30;
constexpr std::uint32_t kEmptySlot = 0xFFFFFFFFu;
constexpr std::uint32_t kFindSlot = 3;
constexpr std::uint32_t kModeInsert = 3;
constexpr std::uint32_t kFewPings = 10;   // below: the plain average
constexpr std::uint32_t kTrimHigh = 2;    // the two largest left out
constexpr std::uint32_t kTrimShift = 3;   // the eight middle ones / 8
constexpr std::uint32_t kMinMeasured = 2;

#pragma pack(push, 1)
// The ping members of CNetThread (besides net_thread_layout.h's).
struct PingView {
    std::uint8_t unk000[0x380];
    std::uint32_t average[net::kNetPlayers];      // +0x380 per player (net_thread_layout.h: average_ping)
    std::uint32_t sum[net::kNetPlayers];          // +0x3d0 the ring's sum
    std::uint32_t next[net::kNetPlayers];         // +0x420 the ring's next index
    std::uint32_t ring[net::kNetPlayers][30];     // +0x470 the last 30 pings (-1: empty)
    std::uint32_t count[net::kNetPlayers];        // +0xdd0 the ring's filled slots
};
#pragma pack(pop)
static_assert(offsetof(PingView, average) == 0x380);
static_assert(offsetof(PingView, sum) == 0x3d0);
static_assert(offsetof(PingView, next) == 0x420);
static_assert(offsetof(PingView, ring) == 0x470);
static_assert(offsetof(PingView, count) == 0xdd0);

using Member3 = std::uint32_t(__fastcall*)(std::uint32_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                           std::uint32_t c);

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}
std::uint32_t* Words(std::uint32_t address) { return reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(address)); }
std::uint32_t At(VectorBase* vector, std::uint32_t i) {
    const std::uint32_t at =
        S3RE_CALL(kIndexCheck, watcom::PtrVector_Index)(reinterpret_cast<watcom::PtrVector*>(vector), nullptr, i);
    return Words(vector->data)[at];
}
void FreeBlock(VectorBase* vector) {
    if (vector->data != 0) {
        msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(vector->data)));
    }
}

}  // namespace

std::uint32_t __fastcall CNetThread_OnPingTimeReceived(NetThread* self, void* edx, std::uint32_t player,
                                                       std::uint32_t ping);
using OnPingFn = decltype(&CNetThread_OnPingTimeReceived);

S3RE_HOOK(0x0046ec90, CNetThread_OnPingTimeReceived, OnPingFn, Original_CNetThread_OnPingTimeReceived,
          CNetThread_OnPingTimeReceived);

// Purpose: Records a player's measured ping, keeps a trimmed average of its
// last pings and, once every player has been measured, adapts the network
// timings to the slowest one.
std::uint32_t __fastcall CNetThread_OnPingTimeReceived(NetThread* self, void*, std::uint32_t player,
                                                       std::uint32_t ping) {
    auto* const view = reinterpret_cast<PingView*>(self);
    VectorBase ids;
    S3RE_CALL(kIntVectorConstruct, WCIntVector_Construct)(&ids, nullptr, kCapacity, kGrow);
    ids.vtable = vtables::kWCValSortedVector_int;
    bool allMeasured = true;
    VectorBase sorted;
    S3RE_CALL(kSortedConstruct, watcom::VectorConstructor_472920)(reinterpret_cast<watcom::VectorBase*>(&sorted),
                                                                  nullptr, kCapacity, kGrow);
    sorted.vtable = vtables::kWCValSortedVector_ulong;
    if (self->debug_log != 0) {
        GameDebugLog(texts::kNetPingTimeReceived, player, ping);
    }
    // 0x46ed0b..0x46ed82: the ring.
    const std::uint32_t old = view->ring[player][view->next[player]];
    if (old == kEmptySlot) {
        view->sum[player] += ping;
        ++view->count[player];
    } else {
        view->sum[player] += ping - old;
    }
    view->ring[player][view->next[player]] = ping;
    view->next[player] = (view->next[player] + 1) % kRingSize;
    // 0x46ed89..0x46ede0: sorted; `slot` is the ping argument's stack slot.
    std::uint32_t slot = ping;
    for (std::uint32_t k = 0; k < view->count[player]; ++k) {
        slot = 0;
        if (sorted.length != 0) {
            reinterpret_cast<Member3>(Words(sorted.vtable)[kFindSlot])(Word(&sorted), nullptr, Word(&view->ring[player][k]),
                                                                       kModeInsert, Word(&slot));
        }
        S3RE_CALL(kInsertAt, watcom::WordVectorInsertAt)(reinterpret_cast<watcom::VectorBase*>(&sorted), nullptr,
                                                         slot, Word(&view->ring[player][k]));
    }
    // 0x46ede2..0x46ee7d: the average.
    view->average[player] = 0;
    if (sorted.length < kFewPings) {
        for (std::uint32_t k = 0; k < sorted.length; ++k) {
            view->average[player] += At(&sorted, k);
        }
        view->average[player] = view->average[player] / sorted.length;  // no pings: divides by zero as the original
    } else {
        for (std::uint32_t k = sorted.length - kFewPings; k < sorted.length - kTrimHigh; ++k) {
            view->average[player] += At(&sorted, k);
        }
        view->average[player] = view->average[player] >> kTrimShift;
    }
    // 0x46ee76..0x46f043: the worst average.
    self->ping = 0;
    VectorBase fetched;  // filled by the callee
    const std::uint32_t from = Word(S3RE_CALL(kSortedPlayerIds, GameSettings_SortedPlayerIdsOfType1)(
        reinterpret_cast<GameSettings*>(
            static_cast<std::uintptr_t>(static_cast<std::uint32_t>(g_gameSettings.address()))),
        nullptr, reinterpret_cast<watcom::VectorBase*>(&fetched)));
    if (Word(&ids) != from) {
        if (S3RE_CALL(kIntVectorResize, watcom::PtrVector_Resize)(reinterpret_cast<watcom::PtrVector*>(&ids),
                                                                  nullptr, 0) != 0 &&
            ids.length != 0) {
            ids.length = 0;
        }
        S3RE_CALL(kIntVectorAssign, watcom::DwordVector_Assign)(
            reinterpret_cast<watcom::VectorBase*>(&ids), nullptr,
            reinterpret_cast<const watcom::VectorBase*>(static_cast<std::uintptr_t>(from)));
    }
    fetched.vtable = vtables::kWCVectorBase_int;
    S3RE_CALL(kIntVectorDestroy, WCIntVector_Destroy)(&fetched, nullptr);
    std::uint32_t worst = slot;
    for (std::uint32_t i = 0; i < ids.length; ++i) {
        if (view->average[At(&ids, i)] > self->ping) {
            self->ping = view->average[At(&ids, i)];
            worst = Words(ids.data)[i];
        }
        if (view->count[Words(ids.data)[i]] < kMinMeasured) {
            allMeasured = false;
        }
    }
    if (allMeasured) {
        S3RE_CALL(kSetTimesFromPing, CNetThread_SetTimesFromPing)(reinterpret_cast<net::NetThread*>(self),
                                                                  nullptr);
        if (self->debug_log != 0) {
            GameDebugLog(texts::kNetTimingsAdapted, worst, self->ping, static_cast<std::uint32_t>(self->ping_steps22c),
                         static_cast<std::uint32_t>(self->ping_steps228), static_cast<std::uint32_t>(self->transfer_min),
                         static_cast<std::uint32_t>(self->transfer_interval));
        }
    }
    sorted.vtable = vtables::kWCBareVectorBase_ulong;
    FreeBlock(&sorted);
    sorted.vtable = vtables::kWCExcept;
    ids.vtable = vtables::kWCBareVectorBase_int;
    if (ids.data == 0) {
        return 0;
    }
    return msvc6::GameOperatorDelete(reinterpret_cast<void*>(static_cast<std::uintptr_t>(ids.data)));
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests (game/ui/member_test_kit.h): the thread at kThis in a random
// buffer with rings that are empty, partly or fully filled (count 1..30);
// real: the sorted vector (constructor, find, insertAt, growing), the
// index checks; recording stubs: operator new (successive blocks in the
// buffer) and delete, the ids' fetch / resize / destroy, assign (copies
// the source's block and length), SetTimesFromPing, DebugLog (format and
// values).
// ---------------------------------------------------------------------------

namespace {

namespace kit = ui::kit;
using kit::kThis;

constexpr std::uintptr_t kDebugLog = 0x00428720;
constexpr std::size_t kIdBlock = 0x0100;
constexpr std::size_t kBlocks = 0x2000;  // operator new's blocks (0x100 bytes each, 8 of them)

struct Choices {
    std::uint32_t resize;
    VectorBase list;
};
Choices g_choices;
std::uint32_t g_blocks;

std::uint32_t __cdecl DebugLogStub(std::uint32_t format, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                   std::uint32_t d, std::uint32_t e, std::uint32_t f) {
    const bool six = format == texts::kNetTimingsAdapted.address();
    const std::uint32_t args[7] = {format, a, b, six ? c : 0, six ? d : 0, six ? e : 0, six ? f : 0};
    return kit::Record(kDebugLog, 0, args, 7, false);
}

std::uint32_t __fastcall AssignStub(std::uint32_t self, void*, std::uint32_t source) {
    auto* const to = reinterpret_cast<VectorBase*>(static_cast<std::uintptr_t>(self));
    const auto* const from = reinterpret_cast<const VectorBase*>(static_cast<std::uintptr_t>(source));
    to->data = from->data;
    to->length = from->length;
    const std::uint32_t args[2] = {from->data, from->length};
    return kit::Record(kIntVectorAssign, self, args, 2, false);
}

std::uint32_t Effect(const kit::Call& call, const std::uint32_t* raw) {
    switch (call.callee) {
    case msvc6::kOperatorNew:
        return static_cast<std::uint32_t>(kit::Current().base + kBlocks + 0x100 * (g_blocks++ % 8));
    case kIntVectorResize:
        return g_choices.resize;
    case kSortedPlayerIds:
        std::memcpy(reinterpret_cast<void*>(static_cast<std::uintptr_t>(raw[0])), &g_choices.list, sizeof(VectorBase));
        return raw[0];
    default:
        return call.callee ^ call.self;
    }
}

void Setup(test::Rng& r, std::uint8_t* b) {
    auto* const view = reinterpret_cast<PingView*>(b + kThis);
    auto* const self = reinterpret_cast<NetThread*>(b + kThis);
    self->debug_log = r.Chance(1, 2) ? static_cast<std::uint8_t>(1 + r.Below(255)) : 0;
    for (std::uint32_t p = 0; p < static_cast<std::uint32_t>(net::kNetPlayers); ++p) {
        const std::uint32_t filled = r.Chance(1, 4) ? 0 : r.Chance(1, 3) ? kRingSize : r.Below(kRingSize);
        for (std::uint32_t k = 0; k < kRingSize; ++k) {
            view->ring[p][k] = k < filled ? r.Below(400) : kEmptySlot;
        }
        view->count[p] = filled;
        view->next[p] = filled == kRingSize ? r.Below(kRingSize) : filled;
        view->sum[p] = r.Below(10000);
    }
    const std::uint32_t count = r.Chance(1, 6) ? 0 : r.Below(8);
    for (std::uint32_t i = 0; i < count; ++i) {
        kit::Put(b, kIdBlock + 4 * i, r.Below(static_cast<std::uint32_t>(net::kNetPlayers)));
    }
    r.Fill(&g_choices.list, sizeof(VectorBase));
    g_choices.list.data = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(b) + kIdBlock);
    g_choices.list.length = count;
    g_choices.resize = r.Chance(1, 4) ? 0 : 1;
}

void CompareAll(test::Context& ctx, OnPingFn ours, int cases) {
    kit::Stubs stubs;
    stubs.ThisOut<kSortedPlayerIds, 1>()
        .This<kIntVectorResize, 1>()
        .This<kIntVectorDestroy, 0>()
        .This<kSetTimesFromPing, 0>()
        .Cdecl<msvc6::kOperatorNew, 1>()
        .Cdecl<msvc6::kOperatorDelete, 1>();
    test::ScopedJump assign(kIntVectorAssign, reinterpret_cast<const void*>(&AssignStub));
    test::ScopedJump log(kDebugLog, reinterpret_cast<const void*>(&DebugLogStub));
    kit::Compare(
        ctx, "CNetThread::OnPingTimeReceived", cases, Setup,
        [](std::uintptr_t base, test::Rng& r) {
            g_blocks = 0;
            const std::uint32_t player = r.Below(static_cast<std::uint32_t>(net::kNetPlayers));
            const std::uint32_t ping = r.Below(500);
            return Original_CNetThread_OnPingTimeReceived(reinterpret_cast<NetThread*>(base + kThis), nullptr, player,
                                                          ping);
        },
        [&](std::uintptr_t base, test::Rng& r) {
            g_blocks = 0;
            const std::uint32_t player = r.Below(static_cast<std::uint32_t>(net::kNetPlayers));
            const std::uint32_t ping = r.Below(500);
            return ours(reinterpret_cast<NetThread*>(base + kThis), nullptr, player, ping);
        },
        0xffffffffu, Effect);
}

// Wrong: the plain average also for many pings.
std::uint32_t __fastcall WrongPing(NetThread* self, void* edx, std::uint32_t player, std::uint32_t ping) {
    const std::uint32_t result = CNetThread_OnPingTimeReceived(self, edx, player, ping);
    auto* const view = reinterpret_cast<PingView*>(self);
    if (view->count[player] >= kFewPings) {
        view->average[player] += 1;
    }
    return result;
}

}  // namespace

S3RE_TEST(NetThreadPing_MatchOriginal) {
    CompareAll(ctx, &CNetThread_OnPingTimeReceived, 400);
}

S3RE_TEST(NetThreadPing_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    CompareAll(probe, &WrongPing, 200);
    S3RE_EXPECT(probe.failures() > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
