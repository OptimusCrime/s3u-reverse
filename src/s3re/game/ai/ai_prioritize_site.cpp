// AI::SendPrioritizeSite (0x0058e510; computer players, round 13;
// Rainer\CompMapWorkerAgent.cpp): the economy sender that the stone
// emergency (COMP_EmergencyPowersActStone 0x573560) uses for its
// stonecutters' construction sites. fastcall (const u32* building, const
// u8* player), no stack arguments.
//
//   Only for a construction site (Building::buildup != 0) whose
//   request_flags bit 0 is set, and while the player's open building
//   requests (Player::settler_lists[2], +0x24) are below 10: an 8-byte
//   PrioritizeSite (0xf5) command, building word high byte first in bytes
//   4 and 5, pushed on the current computer player's queue if
//   GameSettings::IsHost. The building is read as a dword (the record
//   index uses all 32 bits), the player only for the request counter.
//   EAX: the building dword when nothing is sent, otherwise IsHost's (not
//   the host) or Push's; the caller ignores it.
//
// The original builds the message in its own frame (entry ESP - 0xfc) and
// writes only bytes 0, 1, 2, 4 and 5. Bytes 3, 6 and 7 keep whatever an
// earlier, deeper call left on the stack there, and byte 6 is the payload
// byte the PrioritizeSite handler (ExecuteCommands 0x53a608) reads as the
// player: the command does nothing unless it equals the site's owner. So
// the command's effect depends on the stack leftovers (session 52;
// re/computer_players.md). Ours reproduces exactly that: a naked thunk
// reads the eight bytes at entry ESP - 0xfc before anything is pushed
// (nothing between the caller and the thunk touches them: Detours enters
// with a plain jmp, which is why the hook is S3RE_HOOK_NAKED, without the
// counting thunk's frame) and the body starts the message from them. The
// leftovers themselves come from the callers' frames, which differ
// wherever a caller up the chain is ours (docs/known_differences.md).

#include "common/word_size.h"
#include "game/ai/ai_layout.h"
#include "game/call.h"
#include "game/logic/message_queue.h"
#include "game/enums/commands.h"
#include "game/globals.h"
#include "game/layout.h"
#include "game/ui/game_settings_layout.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::replay {
// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Hooked_MessageQueue_Push(game::MessageQueue* self, void* edx, const void* dwords, std::int32_t count,
                                         std::int32_t signal);  // tooling/replay/command_log.cpp (the hook on
                                                                // MessageQueue::Push, recorder and replay)
}  // namespace s3re::replay

namespace s3re::game {

using namespace ai;

// Our replacements called here (S3RE_CALL, game/call.h).

namespace {

constexpr std::uintptr_t kIsHost = 0x004318a0;  // GameSettings::IsHost
constexpr std::uintptr_t kPush = 0x004309c0;    // MessageQueue::Push

constexpr std::size_t kMessageBytes = 8;
constexpr std::uint8_t kSiteRequested = 0x01;    // Building::request_flags bit 0
constexpr std::uint16_t kMaxOpenRequests = 10;  // Player::settler_lists[2]
constexpr std::size_t kOpenRequests = 2;

std::uint32_t IsHost() {
    return g_gameSettings->IsHost();
}

void Push(MessageQueue* queue, const std::uint8_t* message) {
    S3RE_CALL(kPush, replay::Hooked_MessageQueue_Push)(queue, nullptr, message, message[2] >> 2, 1);
}

}  // namespace

// The body: `leftovers` holds the eight bytes the original's message buffer
// starts with (see the file header).
void __fastcall SendPrioritizeSiteBody(const std::uint32_t* building, const std::uint8_t* player,
                                                const std::uint8_t* leftovers) {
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

// Purpose: Lets a computer player give one of its construction sites
// priority (its stonecutter sites during a stone emergency).
// In 64 bits the original's stack leftovers don't exist: the unwritten
// bytes are 0, what the original's messages held in the games observed
// (docs/known_differences.md). So the command names player 0 and does
// nothing for another player's site.
void __fastcall AI_SendPrioritizeSite(const std::uint32_t* building, const std::uint8_t* player) {
    const std::uint8_t leftovers[kMessageBytes] = {};
    SendPrioritizeSiteBody(building, player, leftovers);
}

using PrioritizeFn = void(__fastcall*)(const std::uint32_t* building, const std::uint8_t* player);

S3RE_HOOK_NAKED(0x0058e510, AI_SendPrioritizeSite, PrioritizeFn, Original_AI_SendPrioritizeSite,
                AI_SendPrioritizeSite);

}  // namespace s3re::game
