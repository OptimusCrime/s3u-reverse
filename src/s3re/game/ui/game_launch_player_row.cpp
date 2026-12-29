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
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/game_heap.h"
#include "watcom/vector_base.h"
#include "watcom/value_vectors.h"
#include "watcom/error_hook.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::watcom {
// Our replacements called here (S3RE_CALL, game/call.h).
// watcom/ptr_vector.cpp
// watcom/vector_copies.cpp
std::uint32_t __fastcall DwordVector_Assign(VectorBase* self, void*, const VectorBase* from);
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
// ai/ai_constant_slots.cpp
void NoOp();
// framework/framework_small.cpp
watcom::IntVector* __fastcall WCIntVector_Construct(watcom::IntVector* self, void*, std::uint32_t capacity, std::uint32_t b);
std::uint32_t __fastcall WCIntVector_Destroy(watcom::VectorBase* self, void*);
// ui/game_settings_access.cpp
// ui/game_settings_counts.cpp
CTeam* __fastcall GameSettings_TeamAt(GameSettings* self, void*, std::int32_t index);
// ui/game_teams.cpp
watcom::WCValSortedVector<int>* __fastcall CTeam_PlayerIds(const CTeam* self, void*,
                                                          watcom::WCValSortedVector<int>* result);

namespace {

constexpr std::uintptr_t kTeamCount = 0x00435660;           // GameSettings::TeamCount (ours)
constexpr std::uintptr_t kTeamAt = 0x00435680;              // GameSettings::TeamAt (ours)
constexpr std::uintptr_t kPlayerIds = 0x004a07b0;           // Dirk::CTeam::PlayerIds (ours)
constexpr std::int32_t kNoPlayer = -1;

}  // namespace

// Purpose: Finds the player shown in a given row of the game launch
// dialog's player list (-1 for a team row), for the cell handlers that
// remove a player, close a slot or chat.
std::int32_t __fastcall CGameLaunchDialog_PlayerIdForRow(CGameLaunchDialog*, void*, std::uint32_t row) {
    GameSettings* settings = &g_gameSettings;
    watcom::WCValSortedVector<int> ids;
    std::uint32_t first = 0;
    for (std::int32_t team = 0;
         team < static_cast<std::int32_t>(settings->TeamCount()); ++team) {
        {
            const CTeam* const teamObject =
                S3RE_CALL(kTeamAt, GameSettings_TeamAt)(settings, nullptr, team);
            const watcom::ReturnedVector<watcom::WCValSortedVector<int>> teamIds(
                [&](watcom::WCValSortedVector<int>* result) {
                    return S3RE_CALL(kPlayerIds, CTeam_PlayerIds)(teamObject, nullptr, result);
                });
            watcom::AssignDwordsClamped(&ids, teamIds.get());
        }
        const std::uint32_t end = ids.length + first;
        if (end == row) {
            return kNoPlayer;
        }
        if (end > row) {
            return ids[ids.Plain()->Index(static_cast<std::int32_t>(row - first))];
        }
        first = end + 1;
    }
    return kNoPlayer;
}

using PlayerIdForRowFn = std::int32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t row);
S3RE_HOOK(0x004916d0, CGameLaunchDialog_PlayerIdForRow, decltype(&CGameLaunchDialog_PlayerIdForRow), Original_CGameLaunchDialog_PlayerIdForRow,
          CGameLaunchDialog_PlayerIdForRow);

}  // namespace s3re::game
