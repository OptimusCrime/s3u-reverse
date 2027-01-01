// The slowest player's step (Dirk\Net.cpp).

#include "containers/vector.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/net/net_thread_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr std::uint32_t kNoStep = 0xFFFFFFFFu;

}  // namespace

S3RE_METHOD(0x0046dc60, net::NetThread::MinActivePlayerStep);

// The lowest step any active network player has reached (the lockstep's limit for how far the game may run).
std::uint32_t net::NetThread::MinActivePlayerStep() {
    containers::SortedVector<int> ids;
    ids = g_gameSettings->SortedPlayerIdsOfType1();
    std::uint32_t lowest = kNoStep;
    for (std::uint32_t i = 0; i < ids.size(); ++i) {
        if (player_active[ids[i]] == 0) {
            continue;
        }
        if (lowest >= player_steps[ids[i]]) {
            lowest = player_steps[ids[i]];
        }
    }
    return lowest;
}

}  // namespace s3re::game
