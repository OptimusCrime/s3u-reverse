#include "game/call.h"
#include "game/framework/critical_section.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace s3re::game {

S3RE_METHOD(0x00435e90, GameSettings::NextRequestStamp);

// A new stamp for a player's party (team) request in the game setup: one more than the newest stamp any player holds.
std::uint32_t GameSettings::NextRequestStamp() {
    const GameLock locked(&this->lock);
    std::int32_t newest = 0;
    for (const DirkPlayer& setup : player_setups) {
        newest = std::max(newest, static_cast<std::int32_t>(setup.request_stamp));
    }
    return static_cast<std::uint32_t>(newest + 1);
}

}  // namespace s3re::game
