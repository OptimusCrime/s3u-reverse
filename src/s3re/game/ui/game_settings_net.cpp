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

S3RE_METHOD(0x004373b0, GameSettings::ClearSlotInfosRequested);
S3RE_METHOD(0x004373f0, GameSettings::LocalNetId);

}  // namespace s3re::game
