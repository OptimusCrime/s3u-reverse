#include "containers/vector.h"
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

constexpr int kNoPlayer = -1;

}  // namespace

// Finds the player shown in a given row of the game launch dialog's player list (-1 for a team row), for the cell
// handlers that remove a player, close a slot or chat.
int CGameLaunchDialog::PlayerIdForRow(int row) {
    if (row < 0) {
        return kNoPlayer;
    }
    GameSettings& settings = g_gameSettings;
    int first = 0;  // the team's first row; a separator after each team
    for (int team = 0; team < settings.TeamCount(); ++team) {
        const containers::SortedVector<int>& ids = settings.TeamAt(team)->player_ids;
        const int end = ids.size() + first;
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
