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
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/ptr_vector.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::watcom {
std::uint32_t __fastcall WordVectorInsertAt(::s3re::watcom::VectorBase* self, void*, std::int32_t index,
                                            const void* value);  // watcom/vector_insert.cpp
}  // namespace s3re::watcom

namespace s3re::game {

namespace {

using net::NetThread;
using watcom::VectorBase;

constexpr std::uintptr_t kSortedPlayerIds = 0x00434cd0;     // GameSettings::SortedPlayerIdsOfType1(result)
constexpr std::uintptr_t kIntVectorResize = 0x00429a00;
constexpr std::uintptr_t kIntVectorAssign = 0x00463ab0;
constexpr std::uintptr_t kSetTimesFromPing = 0x0046f100;    // CNetThread::SetTimesFromPing
constexpr std::uint32_t kCapacity = 10;
constexpr std::uint32_t kGrow = 5;
constexpr std::uint32_t kRingSize = 30;
constexpr std::uint32_t kEmptySlot = 0xFFFFFFFFu;
constexpr std::uint32_t kFewPings = 10;   // below: the plain average
constexpr std::uint32_t kTrimHigh = 2;    // the two largest left out
constexpr std::uint32_t kTrimShift = 3;   // the eight middle ones / 8
constexpr std::uint32_t kMinMeasured = 2;

// The ping members of CNetThread (besides net_thread_layout.h's).

std::uint32_t At(VectorBase* vector, std::uint32_t i) {
    const std::uint32_t at =
        vector->Index(i);
    return vector->Words()[at];
}

}  // namespace

void __fastcall CNetThread_OnPingTimeReceived(NetThread* self, void* edx, std::uint32_t player,
                                                       std::uint32_t ping);
using OnPingFn = decltype(&CNetThread_OnPingTimeReceived);

S3RE_HOOK(0x0046ec90, CNetThread_OnPingTimeReceived, decltype(&CNetThread_OnPingTimeReceived), Original_CNetThread_OnPingTimeReceived,
          CNetThread_OnPingTimeReceived);

// Purpose: Records a player's measured ping, keeps a trimmed average of its
// last pings and, once every player has been measured, adapts the network
// timings to the slowest one.
void __fastcall CNetThread_OnPingTimeReceived(NetThread* self, void*, std::uint32_t player,
                                                       std::uint32_t ping) {
    net::NetThread* const view = self;
    watcom::WCValSortedVector<int> ids(kCapacity, kGrow);
    bool allMeasured = true;
    watcom::WCValSortedVector<watcom::UnsignedLong> sorted(kCapacity, kGrow);
    watcom::WCSortedVectorBase<watcom::UnsignedLong>* const pings = &sorted;
    if (self->debug_log != 0) {
        GameDebugLog(texts::kNetPingTimeReceived, player, ping);
    }
    // 0x46ed0b..0x46ed82: the ring.
    const std::uint32_t old = view->ping_ring[player][view->ping_next[player]];
    if (old == kEmptySlot) {
        view->ping_sum[player] += ping;
        ++view->ping_count[player];
    } else {
        view->ping_sum[player] += ping - old;
    }
    view->ping_ring[player][view->ping_next[player]] = ping;
    view->ping_next[player] = (view->ping_next[player] + 1) % kRingSize;
    // 0x46ed89..0x46ede0: sorted; `slot` is the ping argument's stack slot.
    auto slot = static_cast<std::int32_t>(ping);
    for (std::uint32_t k = 0; k < view->ping_count[player]; ++k) {
        slot = 0;
        if (sorted.length != 0) {
            const watcom::UnsignedLong measured = view->ping_ring[player][k];
            pings->Find(&measured, watcom::FindMode::AfterLast, &slot);
        }
        watcom::IntVectorOf(sorted.Plain())->InsertAt(static_cast<std::uint32_t>(slot), &view->ping_ring[player][k]);
    }
    // 0x46ede2..0x46ee7d: the average.
    view->average_ping[player] = 0;
    if (sorted.length < kFewPings) {
        for (std::uint32_t k = 0; k < sorted.length; ++k) {
            view->average_ping[player] += At(sorted.Plain(), k);
        }
        view->average_ping[player] = view->average_ping[player] / sorted.length;  // no pings: divides by zero as the original
    } else {
        for (std::uint32_t k = sorted.length - kFewPings; k < sorted.length - kTrimHigh; ++k) {
            view->average_ping[player] += At(sorted.Plain(), k);
        }
        view->average_ping[player] = view->average_ping[player] >> kTrimShift;
    }
    // 0x46ee76..0x46f043: the worst average.
    self->ping = 0;
    watcom::AssignDwords(&ids, SortedPlayerIds(&g_gameSettings.get()).get());
    auto worst = static_cast<std::uint32_t>(slot);
    for (std::uint32_t i = 0; i < ids.length; ++i) {
        if (view->average_ping[At(ids.Plain(), i)] > self->ping) {
            self->ping = view->average_ping[At(ids.Plain(), i)];
            worst = static_cast<std::uint32_t>(ids[i]);
        }
        if (view->ping_count[ids[i]] < kMinMeasured) {
            allMeasured = false;
        }
    }
    if (allMeasured) {
        self->SetTimesFromPing();
        if (self->debug_log != 0) {
            GameDebugLog(texts::kNetTimingsAdapted, worst, self->ping, static_cast<std::uint32_t>(self->ping_steps22c),
                         static_cast<std::uint32_t>(self->ping_steps228), static_cast<std::uint32_t>(self->transfer_min),
                         static_cast<std::uint32_t>(self->transfer_interval));
        }
    }
}

}  // namespace s3re::game
