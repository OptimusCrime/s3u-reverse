// Menus::priv::CGameSetupDialog::OnChooseMap (0x004878b0;
// Dirk\netdialogs.cpp, b3-part9). thiscall (sender) ret 4: the functor of
// the map image button. EAX: UpdateControls'.
//
//   ReadControls 0x488ac0; a CMapSelectDialog (operator new 0x26bc;
//     constructor 0x47fea0 (+0xc8, the drawing thread +0xc0, +0x31b7 == 0,
//     1); operator delete when it throws, EH state 0); no dialog:
//     ThrowOutOfMemory("lpDialog", netdialogs.cpp, 3006);
//   SetCurrentMap 0x481ae0 (folder +0x3220, name +0x3230, the map file
//     +0x31b0); RunModalDialog 0x496cd0 on the drawing thread;
//   result 2 (OK): GetSelectedMap 0x481e90 (+0x3220, +0x3230, +0x31b4,
//     &+0x31b0);
//     - the folder equals "Save\Multi" (g_mapDirSavedMulti, the inlined
//       compare): OnOk 0x488300 (this's element);
//     - else: the player count +0x31c0 = chunk 1's +0xc (GetChunk 0x4a60f0
//       / ReleaseChunk 0x4a6310 on the map file); +0x31e1 = some of the
//       chunk 2 players (0x2d apart from +8) is an Amazon (3); the team
//       setup dictionary +0x3254 cleared (WCSkipNonTempBase::clear
//       0x60bd80); each chunk 3 (index 0, 1, ... until none) gives a pair
//       {index, its name (the text at +8)} inserted (base_insert 0x60bbe0;
//       the strings through the inlined string(const char*) and
//       substr_default 0x408cc0, their allocator bytes the chunk pointer's
//       low byte as in the original); +0x31b5 = +0x31b6 = +0x31b4 != 0;
//       +0x31b8 = 0 with team setups (+0x32c8), else 1; +0x31bc = 1 when
//       +0x31b8 is 1 and (+0x31b7 or not byte +0x15c of +0xc4's object),
//       else 0; ApplyTeamSetup 0x48a150;
//   otherwise: GetSelectedMap the same; when the sender is this's
//     element: PostCommand 0x416140 (1, 0) on it;
//   the map name text +0x2ec: SetText 0x41c810 of a copy of +0x3230 (by
//     value; its allocator byte is the low byte of its stack address in
//     the original, ours 0); the dialog deleted (its element's slot 0
//     with 1); UpdateControls 0x488dc0.
// The constructor's bool argument (+0x31b7 == 0) is pushed as the whole ECX
// in the original, its upper bytes whatever ReadControls left there; ours
// pushes 0 or 1. The constructor reads only the low byte (0x47fea0, ours
// map_select_dialog_construct.cpp), so the tests compare that byte only.
// Unwinding (funcinfo 0x679050, 8 states): the dialog's memory freed when
// its constructor throws (state 0); the strings of the chunk 3 loop (states
// 1..7) as the original's unwind map does (UnwindTeamSetup). The inlined
// erase of the name (state 7) is msvc6::detail::Erase (same effect).

#include "game/net/menu_shared_layout.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/dialog_construct_kit.h"
#include "registration.h"
#include "msvc6/string.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "watcom/skip_list.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game::ui {
// Our replacements called here.
// ui/map_select_dialog_construct.cpp
}  // namespace s3re::game::ui

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/crt_heap.cpp
std::uint32_t Crt_OperatorDelete(void* block);
void* Crt_OperatorNew(std::uint32_t size);
// msvc6/string.cpp
}  // namespace s3re::msvc6

namespace s3re::watcom {
// Our replacements called here.
// watcom/skiplist_ops.cpp
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here.
// fileformats/map_file.cpp
// framework/string_members.cpp
void DestroyStringMember04_499470(s3re::watcom::StringKeyVal* self);
// framework/win32_errors.cpp
void Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);
// ui/game_setup_apply_teams.cpp
// ui/game_setup_ok.cpp
// ui/game_setup_read_controls.cpp
// ui/game_setup_update_controls.cpp
// ui/map_select_result.cpp
// ui/map_select_set_current.cpp
// ui/menu_thread_members.cpp
// ui/ui_group_children.cpp
// ui/ui_static_text.cpp
void CStaticText_SetText(ui::CStaticText* self, msvc6::String text);

namespace {

using msvc6::String;
using namespace ui::dialog;

constexpr std::uint32_t kResultOk = 2;
constexpr std::uint32_t kChunkMapInfo = 1;
constexpr std::uint32_t kChunkPlayers = 2;
constexpr std::uint32_t kChunkTeamSetup = 3;
constexpr std::uint32_t kRaceAmazons = 3;
constexpr std::uint32_t kCommandCancel = 1;

// The team setup dictionary's pair: the index and the name.

// The inlined compare of the folder with "Save\Multi".
bool IsSavedMultiFolder(const CGameSetupDialog* self) {
    return self->map_folder == g_mapDirSavedMulti.get();
}

void ReadPlayers(CGameSetupDialog* self) {
    self->max_players =
        static_cast<const fileformats::MapInfoChunk*>(self->map_file->GetChunk(kChunkMapInfo, 0u))->slot_count;
    self->map_file->ReleaseChunk(kChunkMapInfo, 0u);
    self->map_needs_s3 = 0;
    const auto* const players =
        static_cast<const fileformats::MapSlotsChunk*>(self->map_file->GetChunk(kChunkPlayers, 0u));
    if (players == nullptr) {
        return;
    }
    for (std::int32_t i = 0; i < static_cast<std::int32_t>(self->max_players); ++i) {
        if (players->slots[i].race == kRaceAmazons) {
            self->map_needs_s3 = 1;
        }
    }
    self->map_file->ReleaseChunk(kChunkPlayers, 0u);
}

// The map's own team setups: their names.
void ReadTeamSetups(CGameSetupDialog* self) {
    self->team_setups.Clear();
    for (std::uint32_t index = 0;; ++index) {
        const auto* const chunk =
            static_cast<const fileformats::MapTeamSetupChunk*>(self->map_file->GetChunk(kChunkTeamSetup, index));
        if (chunk == nullptr) {
            break;
        }
        *self->team_setups.ValueOf(static_cast<int>(index)) = chunk->name;
        self->map_file->ReleaseChunk(kChunkTeamSetup, index);
    }
}

void ApplyChosenMap(CGameSetupDialog* self) {
    ReadPlayers(self);
    ReadTeamSetups(self);
    const std::uint8_t selected = self->teams_locked != 0 ? 1 : 0;
    self->computers_locked = selected;
    self->humans_locked = selected;
    self->team_setup = self->team_setups.count != 0 ? 0 : 1;
    self->team_variant = 0;
    const bool eligible = self->single_player != 0 || self->shared->online == 0;
    if (eligible && self->team_setup == 1) {
        self->team_variant = 1;
    }
    self->ApplyTeamSetup();
}

CMapSelectDialog* NewMapSelectDialog(CGameSetupDialog* self) {
    const std::uint32_t singlePlayer = self->single_player == 0 ? 1u : 0u;
    return new CMapSelectDialog(self->graphics, self->draw_thread, singlePlayer);
}

}  // namespace

S3RE_METHOD(0x004878b0, CGameSetupDialog::OnChooseMap);

// Purpose: Opens the map selection dialog from the game setup screen and,
// when the player picks a map, takes over its players and team setups.
std::uint32_t CGameSetupDialog::OnChooseMap(const ui::CScreenElement* sender) {
    ReadControls();
    CMapSelectDialog* const dialog = NewMapSelectDialog(this);
    dialog->SetCurrentMap(
        &map_folder, &map_name,
        map_file);
    const std::uint32_t result =
        draw_thread->RunModalDialog(dialog);
    dialog->GetSelectedMap(&map_folder, &map_name, &teams_locked, &map_file);
    if (result == kResultOk) {
        if (IsSavedMultiFolder(this)) {
            OnOk(Element());
        } else {
            ApplyChosenMap(this);
        }
    } else if (sender == Element()) {
        Element()->PostCommand(kCommandCancel, 0u);
    }
    CStaticText_SetText(&map_folder_text, map_name);
    delete dialog;
    return UpdateControls();
}

}  // namespace s3re::game
