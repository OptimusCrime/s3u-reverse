// The players' ping times (Dirk\Net.cpp).

#include "containers/vector.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uint32_t kRingSize = 30;
constexpr std::uint32_t kEmptySlot = 0xFFFFFFFFu;
constexpr std::uint32_t kFewPings = 10;  // below: the plain average
constexpr std::uint32_t kTrimHigh = 2;   // the two largest left out
constexpr std::uint32_t kTrimShift = 3;  // the eight middle ones / 8
constexpr std::uint32_t kMinMeasured = 2;

}  // namespace

S3RE_METHOD(0x0046ec90, net::NetThread::OnPingTimeReceived);

// Records a player's measured ping, keeps a trimmed average of its last pings and, once every player has been measured,
// adapts the network timings to the slowest one.
void net::NetThread::OnPingTimeReceived(std::uint32_t player, std::uint32_t ping) {
    net::NetThread* const view = this;
    containers::SortedVector<int> ids;
    bool allMeasured = true;
    containers::SortedVector<std::uint32_t> sorted;
    if (debug_log != 0) {
        DebugLog(texts::kNetPingTimeReceived, player, ping);
    }
    // the ring
    const std::uint32_t old = view->ping_ring[player][view->ping_next[player]];
    if (old == kEmptySlot) {
        view->ping_sum[player] += ping;
        ++view->ping_count[player];
    } else {
        view->ping_sum[player] += ping - old;
    }
    view->ping_ring[player][view->ping_next[player]] = ping;
    view->ping_next[player] = (view->ping_next[player] + 1) % kRingSize;
    // sorted
    auto slot = static_cast<std::int32_t>(ping);
    for (std::uint32_t k = 0; k < view->ping_count[player]; ++k) {
        slot = sorted.Insert(view->ping_ring[player][k]);
    }
    // the average
    view->average_ping[player] = 0;
    if (sorted.size() < kFewPings) {
        for (std::uint32_t k = 0; k < sorted.size(); ++k) {
            view->average_ping[player] += sorted[k];
        }
        // (the count is never 0 here: one ping has just come)
        view->average_ping[player] = view->average_ping[player] / sorted.size();
    } else {
        for (std::uint32_t k = sorted.size() - kFewPings; k < sorted.size() - kTrimHigh; ++k) {
            view->average_ping[player] += sorted[k];
        }
        view->average_ping[player] = view->average_ping[player] >> kTrimShift;
    }
    // the worst average
    this->ping = 0;
    ids = g_gameSettings->SortedPlayerIdsOfType1();
    auto worst = static_cast<std::uint32_t>(slot);
    for (std::uint32_t i = 0; i < ids.size(); ++i) {
        if (view->average_ping[ids[i]] > this->ping) {
            this->ping = view->average_ping[ids[i]];
            worst = static_cast<std::uint32_t>(ids[i]);
        }
        if (view->ping_count[ids[i]] < kMinMeasured) {
            allMeasured = false;
        }
    }
    if (allMeasured) {
        SetTimesFromPing();
        if (debug_log != 0) {
            DebugLog(texts::kNetTimingsAdapted, worst, this->ping, static_cast<std::uint32_t>(ping_steps22c),
                     static_cast<std::uint32_t>(ping_steps228), static_cast<std::uint32_t>(transfer_min),
                     static_cast<std::uint32_t>(transfer_interval));
        }
    }
}

}  // namespace s3re::game
