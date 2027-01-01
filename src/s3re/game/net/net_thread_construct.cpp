// The in-game network thread's constructor (Dirk\Net.cpp).

#include "game/framework/thread_layout.h"
#include "game/net/event_file_layout.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/net/net_help_layout.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/virtual_class.h"
#include "system/clock.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>

namespace s3re::game {

namespace {

constexpr std::uint32_t kSlot308Initial = 30000;
constexpr std::uint32_t kSlot37cInitial = 500;
constexpr std::uint32_t kNone = 0xffffffffu;

std::uint32_t Now() { return Milliseconds(); }

}  // namespace

S3RE_METHOD(0x0046a0d0, net::NetThread::NetThread);

// Builds the network thread object (the lockstep command queues, the per-player timing tables and, with -record /
// -play, the event file).
net::NetThread::NetThread() {
    debug_log = 0;
    recording = 0;
    playing = 0;
    play_last_step = 0;
    play_next_step = 0;
    event_file = nullptr;
    local_player = nullptr;
    local_index = kNone;
    host_player = nullptr;
    is_host = 0;
    host_index = kNone;
    sequence = 0;
    last_step = 1;
    last_transfer = 0;
    step_changed = 0;
    silence_timeout = kSlot308Initial;
    ttp_refused = 0;
    new_host_time = 0;
    last_overdue = Now();
    last_status = 0;
    std::memset(player_steps, 0, sizeof(player_steps));
    // The event file of -record / -play.
    recording = g_optionRecord.get();
    playing = g_optionPlay.get();
    if (recording != 0 || playing != 0) {
        event_file = std::make_unique<net::CEventFile>();
    }
    ping = kSlot37cInitial;
    for (std::uint32_t player = 0; player < net::kNetPlayers; ++player) {
        average_ping[player] = 0;
        ping_sum[player] = 0;
        ping_next[player] = 0;
        ping_count[player] = 0;
        for (std::uint32_t& entry : ping_ring[player]) {
            entry = kNone;
        }
    }
    SetTimesFromPing();
    last_transfer = Now() - transfer_interval;
}

}  // namespace s3re::game
