// Players who have not been heard from (Dirk\Net.cpp).

#include "containers/vector.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uint32_t kSilenceMs = 5000;  // a player silent this long is overdue
constexpr std::uint32_t kRepeatMs = 30000;  // the check's own repeat interval

using Member1 = std::uint32_t (*)(std::uint32_t, std::uint32_t a);

}  // namespace

S3RE_METHOD(0x0046bd40, net::NetThread::CheckPlayersOverdue);

// Probably decides whether some player has not been heard from for five seconds (at most once every five seconds), so
// the net thread can react to a stalled game.
std::uint32_t net::NetThread::CheckPlayersOverdue() {
    containers::SortedVector<int> ids;
    bool overdue = false;
    const std::uint32_t now = this->now;
    if (is_host != 0) {
        ids = g_gameSettings->SortedPlayerIdsOfType1();
        for (std::uint32_t i = 0; i < ids.size(); ++i) {
            const auto id = static_cast<std::uint32_t>(ids[i]);
            if (player_active[id] == 0) {
                continue;
            }
            if (static_cast<std::uint32_t>(ids[i]) == local_index) {
                continue;
            }
            if (this->now - player_times[ids[i]] >= kSilenceMs) {
                overdue = true;
            }
        }
        if (static_cast<std::int32_t>(this->now - last_overdue - kRepeatMs) >= 0) {
            overdue = true;
        }
    } else if (ttp_refused != 0) {
        if (static_cast<std::int32_t>(now - new_host_time) >= static_cast<std::int32_t>(kSilenceMs)) {
            overdue = true;
        }
    } else if (now - player_times[host_index] >= kSilenceMs) {
        overdue = true;
    }
    const std::uint32_t at = this->now;
    if (static_cast<std::int32_t>(at - last_overdue) <= static_cast<std::int32_t>(kSilenceMs)) {
        overdue = false;
    } else if (overdue) {
        last_overdue = at;
    }
    return overdue ? 1 : 0;
}

}  // namespace s3re::game
