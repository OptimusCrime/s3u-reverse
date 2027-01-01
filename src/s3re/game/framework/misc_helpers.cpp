#include "game/framework/framework_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "game/call.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

S3RE_METHOD(0x00437400, GameSettings::GameGuid);

// The game's GUID: NewGame stores it, a savegame keeps it as text.
void* GameSettings::GameGuid(std::uint32_t* out) {
    const GameSettings* const settings = this;
    for (std::size_t k = 0; k < 4; ++k) {
        out[k] = settings->game_guid[k];
    }
    return out;
}

}  // namespace s3re::game
