#include "containers/vector.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::int32_t kNoPlayer = -1;

}  // namespace

// Finds the player shown in a given row of the game launch dialog's player list (-1 for a team row), for the cell
// handlers that remove a player, close a slot or chat.
std::int32_t CGameLaunchDialog::PlayerIdForRow(std::uint32_t row) {
    GameSettings& settings = g_gameSettings.get();
    std::uint32_t first = 0;  // the team's first row; a separator after each team
    for (std::int32_t team = 0; team < static_cast<std::int32_t>(settings.TeamCount()); ++team) {
        const containers::SortedVector<int>& ids = settings.TeamAt(team)->player_ids;
        const std::uint32_t end = ids.size() + first;
        if (end == row) {
            return kNoPlayer;
        }
        if (end > row) {
            return ids[row - first];
        }
        first = end + 1;
    }
    return kNoPlayer;
}

S3RE_METHOD(0x004916d0, CGameLaunchDialog::PlayerIdForRow);

}  // namespace s3re::game
