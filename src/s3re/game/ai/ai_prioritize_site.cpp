// The command with which a computer player gives a construction site priority (Rainer\CompMapWorkerAgent.cpp).

#include "game/ai/ai_prioritize_site.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/logic/message_queue.h"
#include "game/enums/commands.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::replay {
// MessageQueue::Push, recorder and replay)
}  // namespace s3re::replay

namespace s3re::game {

using namespace ai;

namespace {

constexpr std::size_t kMessageBytes = 8;
constexpr std::uint8_t kSiteRequested = 0x01;   // Building::request_flags bit 0
constexpr std::uint16_t kMaxOpenRequests = 10;  // Player::settler_lists[2]
constexpr std::size_t kOpenRequests = 2;

std::uint32_t IsHost() { return g_gameSettings->IsHost(); }

void Push(MessageQueue* queue, const std::uint8_t* message) {
    replay::Hooked_MessageQueue_Push(queue, message, message[2] >> 2, 1);
}

}  // namespace

// The body: `leftovers` holds the eight bytes the original's message buffer
// starts with (see the file header).
void SendPrioritizeSiteBody(const std::uint32_t* building, const std::uint8_t* player, const std::uint8_t* leftovers) {
    const std::uint32_t number = *building;
    CGameData* world = g_aiWorld;
    const layout::Building& site = (&world->buildings[0])[number];  // (not range-checked)
    if (site.buildup == 0 || (&world->players[0])[*player].settler_lists[kOpenRequests] >= kMaxOpenRequests ||
        (site.request_flags & kSiteRequested) == 0) {
        return;
    }
    std::uint8_t message[kMessageBytes];
    std::memcpy(message, leftovers, kMessageBytes);  // bytes 3, 6 and 7 stay as the stack has them
    message[0] = Value(NetMessage::CommandRequest);
    message[1] = Value(CommandId::PrioritizeSite);
    message[2] = static_cast<std::uint8_t>(kMessageBytes);
    message[4] = static_cast<std::uint8_t>(number >> 8);
    message[5] = static_cast<std::uint8_t>(number);
    if (static_cast<std::uint8_t>(IsHost()) != 0) {
        Push(g_aiPlayer.get()->message_queue, message);
    }
}

// 0x58e510: Lets a computer player give one of its construction sites priority (its stonecutter sites during a stone
// emergency), while fewer than 10 of its building requests are open. The command's player byte was never written by the
// original; it is 0 here, as in the games observed (docs/known_differences.md), so the command does nothing for another
// player's site.
void AI_SendPrioritizeSite(const std::uint32_t* building, const std::uint8_t* player) {
    const std::uint8_t leftovers[kMessageBytes] = {};
    SendPrioritizeSiteBody(building, player, leftovers);
}

S3RE_FUNCTION(0x0058e510, AI_SendPrioritizeSite);

}  // namespace s3re::game
