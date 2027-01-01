// The -play option of a network game (Dirk\Net.cpp).

#include "game/net/event_file_layout.h"
#include "game/net/net_help_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/game_new.h"
#include "game/net/net_thread_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kLookAheadSteps = 300;
constexpr std::uint32_t kExecuteStepAt = 6;  // the packet's ExecuteStep (unaligned)

std::uint32_t ExecuteStepOf(const std::uint8_t* packet) {
    std::uint32_t step;
    std::memcpy(&step, packet + kExecuteStepAt, 4);
    return step;
}

}  // namespace

S3RE_METHOD(0x0046b080, net::NetThread::PlayEventsFromFile);

// Replays the packets recorded by -record, each handed to the network code as if it had just arrived, up to 300 steps
// ahead of the slowest player.
void net::NetThread::PlayEventsFromFile() {
    if (playing == 0) {
        return;
    }
    if (play_next_step != 0) {
        const std::uint32_t step = MinActivePlayerStep();
        if (play_next_step - step <= kLookAheadSteps) {
            return;
        }
    }
    for (;;) {
        std::uint8_t* const packet = event_file->ReadEvent();
        if (packet == nullptr) {
            return;
        }
        play_next_step = ExecuteStepOf(packet);
        if (debug_log != 0) {
            DebugLog(texts::kNetEventQueued, ExecuteStepOf(packet));
        }
        pending.Insert(new net::CAnnounceType(packet, now, player_active));
        Hooked_CNetThread_OnNetAnnounce(this, packet);
        step_changed = 1;
        const std::uint32_t limit = MinActivePlayerStep() + kLookAheadSteps;
        if (ExecuteStepOf(packet) > limit) {
            return;
        }
    }
}

}  // namespace s3re::game
