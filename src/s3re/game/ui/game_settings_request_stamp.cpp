// GameSettings::NextRequestStamp (0x00435e90; was GameSetup_sub_435e90)
// (Dirk\GameParams.cpp, wip/neta-r17): () under the settings' lock
// (Win32::CLock on the settings): the largest request stamp (+0x74,
// signed, through the folded getter 0x412300) of the player setups
// 0..length-1 (the length re-read per round), starting from 0; each setup
// through the inlined operator[] (game_settings_vector_access.h; the
// growth paths are unreachable here: the index is always in range), the
// setup looked up again before the stamp is taken over. EAX = that + 1.
// Caller: Dirk::CPlayer::RequestParty 0x49f5a0 (stamps a party request,
// so the host can handle the requests in order).

#include "game/call.h"
#include "game/framework/critical_section.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "watcom/vector_base.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace s3re::game {

S3RE_METHOD(0x00435e90, GameSettings::NextRequestStamp);

// Purpose: A new stamp for a player's party (team) request in the game
// setup: one more than the newest stamp any player holds.
std::uint32_t GameSettings::NextRequestStamp() {
    const GameLock locked(&this->lock);
    std::int32_t newest = 0;
    for (const DirkPlayer& setup : player_setups) {
        newest = std::max(newest, static_cast<std::int32_t>(setup.request74));
    }
    return static_cast<std::uint32_t>(newest + 1);
}

}  // namespace s3re::game
