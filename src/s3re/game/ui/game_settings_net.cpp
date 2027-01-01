// Small members of the game settings that the network code uses.

#include "game/call.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Clears the "slot infos requested" flag after they were sent.
void GameSettings::ClearSlotInfosRequested() { slot_infos_requested = 0; }

// The local player's network id.
std::uint32_t GameSettings::LocalNetId() { return local_net_id; }

// A loaded savegame's tick and random word, for the network session's start.
void GameSettings::SavedTickAndSeed(std::uint32_t* tick, std::uint16_t* seed) {
    const GameSettings* const settings = this;
    const std::uint32_t savedTick = settings->saved_tick;
    *tick = savedTick;
    const std::uint16_t savedSeed = settings->saved_seed;
    *seed = savedSeed;
}

S3RE_METHOD(0x004373b0, GameSettings::ClearSlotInfosRequested);
S3RE_METHOD(0x004373f0, GameSettings::LocalNetId);
S3RE_METHOD(0x00437430, GameSettings::SavedTickAndSeed);

}  // namespace s3re::game
