// The player behind a row of the game launch dialog's player list
// (Dirk\netdialogs.cpp; netdialogs-r17).
//
// Menus::priv::CGameLaunchDialog::PlayerIdForRow (0x004916d0): (row)
//   ret 4 -> player id or -1, thiscall (`this` unused). The list shows, per
//   team of g_gameSettings, a team row followed by one row per player. A
//   local WCValSortedVector<int> (WCValVector<int>(10, 5) 0x4376b0, then
//   the sorted vector's vtable) takes each team's player ids in turn:
//   GameSettings::TeamAt 0x435680, CTeam::PlayerIds 0x4a07b0 into a
//   temporary, then (unless it is the local itself) resize(0) 0x437fe0 and
//   assign 0x463ab0; the temporary is destroyed with WCVectorBase<int>'s
//   vtable through ~WCBareVectorBase<int> 0x414590. With `first` the row
//   of the team's first player (0 for the first team): end = first +
//   length; row == end (the next team's row) -> -1; row < end -> the id at
//   index check 0x428ee0 (row - first); otherwise first = end + 1 and the
//   next team (GameSettings::TeamCount 0x435660 asked again each time,
//   signed). Both returning paths destroy the local like the temporary;
//   after the last team it is destroyed inline (WCBareVectorBase<int>'s
//   vtable, an empty call 0x59f200 and operator delete of its block when it
//   has one) and the result is -1. The comparisons of end and row are
//   unsigned.

#include "game/call.h"
#include "watcom/ptr_vector.h"
#include "game/globals.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"
#include "watcom/error_hook.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here.
// ai/ai_constant_slots.cpp
void NoOp();
// framework/framework_small.cpp
// ui/game_settings_access.cpp
// ui/game_settings_counts.cpp
// ui/game_teams.cpp

namespace {

constexpr std::int32_t kNoPlayer = -1;

}  // namespace

// Purpose: Finds the player shown in a given row of the game launch
// dialog's player list (-1 for a team row), for the cell handlers that
// remove a player, close a slot or chat.
std::int32_t CGameLaunchDialog::PlayerIdForRow(std::uint32_t row) {
    GameSettings& settings = g_gameSettings.get();
    std::uint32_t first = 0;  // the team's first row; a separator after each team
    for (std::int32_t team = 0; team < static_cast<std::int32_t>(settings.TeamCount()); ++team) {
        const watcom::WCValSortedVector<int>& ids = settings.TeamAt(team)->player_ids;
        const std::uint32_t end = ids.length + first;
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
