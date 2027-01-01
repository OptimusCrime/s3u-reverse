// Silent players (Dirk\Net.cpp).

#include "containers/vector.h"
#include "game/net/net_help_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/call.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/logic/logic_thread_layout.h"
#include "game/logic/message_queue.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint8_t kMessageSilentPlayer = 3;  // net -> logic: a player has been silent (byte 1, ms at +4)
constexpr std::uint8_t kMessageBytes = 8;
constexpr std::uint32_t kMessageDwords = 2;
constexpr std::uint32_t kPendingGraceMs = 10000;  // an unacknowledged packet may be this much older

}  // namespace

S3RE_METHOD(0x0046de70, net::NetThread::ReportSilentPlayers);

// In a network game, tells the game (net -> logic message 3) about players that have been silent too long: nothing
// received from them, or our packets unacknowledged by them, for longer than the timeout. Probably what shows the
// "waiting for player" state; repeated at most once per timeout per player.
void net::NetThread::ReportSilentPlayers() {
    std::uint8_t message[kMessageBytes] = {kMessageSilentPlayer, 0, kMessageBytes, 0, 0, 0, 0, 0};
    containers::SortedVector<int> players;
    if (is_host == 0 || ttp_refused != 0) {
        return;
    }
    const std::uint32_t now = this->now;
    players = g_gameSettings->SortedPlayerIdsOfType1();
    for (std::uint32_t i = 0; i < players.size(); ++i) {
        if (player_active[players[i]] == 0 || static_cast<std::uint32_t>(players[i]) == local_index) {
            continue;
        }
        const bool late = now - player_times[players[i]] > silence_timeout;
        std::uint32_t oldest = now;
        // the oldest packet this player hasn't acknowledged
        for (std::uint32_t k = 0; k < pending.size(); ++k) {
            const int player = players[i];
            net::CAnnounceType* const packet = pending[k];
            if ((packet->IsAcknowledged(static_cast<std::uint32_t>(player)) & 0xff) != 0) {
                continue;
            }
            if (static_cast<std::int32_t>(pending[k]->GetSentTime()) < static_cast<std::int32_t>(oldest)) {
                oldest = pending[k]->GetSentTime();
            }
        }
        if (now - oldest <= silence_timeout + kPendingGraceMs && !late) {
            continue;
        }
        // report it, at most once per timeout
        if (player_misses[players[i]] != 0 && now - player_misses[players[i]] <= silence_timeout) {
            continue;
        }
        const int silent = players[i];
        message[1] = static_cast<std::uint8_t>(silent);
        const std::uint32_t elapsed = now - player_times[silent];
        std::memcpy(message + 4, &elapsed, 4);
        replay::Hooked_MessageQueue_Push(from_net_queue, message, kMessageDwords, 0);
        player_misses[silent] = now;
    }
}

}  // namespace s3re::game
