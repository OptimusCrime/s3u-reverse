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
const std::uint32_t* GameSettings::GameGuid() const { return game_guid; }

}  // namespace s3re::game
