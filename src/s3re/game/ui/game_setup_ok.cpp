// Menus::priv::CGameSetupDialog::OnOk (0x00488300; Dirk\netdialogs.cpp;
// b3-part4). thiscall (sender) ret 4: the functor of the game setup
// dialog's OK button (+0x3058).
//
// - Validate 0x48abd0 (AL 0: return its EAX); ReadControls 0x488ac0;
// - holding the menu lock (Win32::CLock 0x60da00 on CMenuSharedData::GetLock
//   0x4672d0 of the shared data +0xc4):
// - the CD prompt: Menus::CDrawThread::PromptForCD 0x497040 on the draw
//   thread +0xc0 (result string, kind, 1) with kind 10 for a single-player game
//   (+0x31b7), else 11 + (+0x31e0 checked); the answer compared with ""
//   (compare 0x40a0e0) and freed (erase 0x407b10, _Tidy(true) 0x402170).
//   An empty answer (the prompt was cancelled): nothing more.
// - the team value: +0x31bc when +0x31b8 is 0 and +0x32c8 is set, else -1;
// - the map folder +0x3220 compared (0x40a140 (0, its length, text,
//   length)) with g_mapDirSavedMulti ("Save\Multi"; a null text as the
//   empty buffer 0x6553a0):
//   - equal (a saved multiplayer game): GameSettings::LoadSaveGame 0x432b00
//     (g_gameFolder + "Save\Multi\" + the map name +0x3230, 1); the strings
//     through string(text) 0x407a50, a substring copy 0x4078a0, assign
//     0x401d60 and two concatenations 0x4077f0. A nonzero result: nothing
//     more;
//   - otherwise GameSettings::NewGame 0x431ab0 with (not single player, +0x31c4,
//     +0x31c5, &+0x31e8, &+0x3204, +0x31b0, folder + "\" + map name (0x401c70,
//     0x4077f0), the team value, +0x31d8, +0x31dc, +0x31e0, +0x31e2, +0x31e4).
//     The byte arguments are pushed as whole registers whose upper bytes
//     are what the register held (the address beside it, a field's upper
//     bytes, the concatenation's stack address); ours builds the same
//     (the stack one from our own local).
// - then: not GameSettings::IsSavegame 0x4373c0: +0x31b0 = 0. Unless
//   single player: online (shared +0x15c): RequestCreateSessionTCP 0x467c80 (game
//   name +0x3240, "" through string(text) and a copy), else
//   RequestCreateSession 0x467900 (game name, string("", -1) 0x401a10);
//   then (also for single player) PostCommand 0x416140 (2, 0) on the dialog's
//   element (vbptr +4, entry 1).
// - ~CLock 0x60da20; EAX: its.
// Unwinding (funcinfo 0x6790b0, 23 states: the lock and the five frame
// strings, reused per branch): mirrored in a __finally (kUnwindMap, OkFrame).
// Known difference (uninitialized stack, docs/reimplementation_notes.md):
// the allocator bytes of the frame strings (the folder, the password) are
// never-written frame bytes of the original (esp+0xe / esp+0xf, the padding
// beside them too); ours are 0. The strings are freed before the function
// returns and the allocator is an empty object, so nothing can observe it.

#include "game/call.h"
#include "game/framework/critical_section.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_new_game.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "msvc6/string.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::msvc6 {
// Our replacements called here.
// msvc6/string.cpp
String* String_ConcatChars(String* self, const String* left, const char* right);
String* String_ConcatString(String* self, const String* left, const String* right);
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here.
// framework/win32_locks.cpp
// net/menu_shared_create_tcp.cpp
// net/menu_shared_data.cpp
// net/menu_shared_requests.cpp
// ui/game_settings_access.cpp
// ui/game_settings_load.cpp
// ui/game_setup_read_controls.cpp
// ui/game_setup_validate.cpp
// ui/prompt_for_cd.cpp
// ui/ui_group_children.cpp

namespace {

using msvc6::String;

constexpr std::uint32_t kPromptSinglePlayer = 10;
constexpr std::uint32_t kPromptFreeGame = 11;
constexpr std::int32_t kNoTeamValue = -1;
constexpr std::uint32_t kCommandClose = 2;

// "Save\Multi": continues a saved multiplayer game; true when it can't be loaded.
bool LoadSavedGame(const CGameSetupDialog& dialog) {
    const String path = g_gameFolder.get() + texts::kSaveMultiPath.c_str() + dialog.map_name;
    return g_gameSettings.get().LoadSaveGame(&path, 1u) != 0;
}

void StartNewGame(CGameSetupDialog& dialog) {
    const std::int32_t setup = (dialog.team_setup == 0 && dialog.team_setups.count != 0)
                                   ? static_cast<std::int32_t>(dialog.team_variant)
                                   : kNoTeamValue;
    const String path = dialog.map_folder + texts::kBackslash.c_str() + dialog.map_name;
    tooling::GameSettings_NewGameWithTooling(
        &g_gameSettings.get(), dialog.single_player == 0 ? 1 : 0, dialog.ladder, dialog.by_clan,
        dialog.humans_per_team.Plain(), dialog.computers_per_team.Plain(), dialog.map_file, &path, setup,
        dialog.goods_choice, dialog.timeout_choice, dialog.random_amazons, dialog.goods_objective, dialog.ngo_minutes);
}

// The network session of a multiplayer game (without a password).
void CreateSession(const CGameSetupDialog& dialog) {
    const String noPassword;
    if (dialog.shared->online != 0) {
        dialog.shared->RequestCreateSessionTCP(&dialog.game_name, &noPassword);
    } else {
        dialog.shared->RequestCreateSession(&dialog.game_name, &noPassword);
    }
}

}  // namespace

S3RE_METHOD(0x00488300, CGameSetupDialog::OnOk);

// Purpose: the OK button of the game setup dialog: checks the settings and
// the CD, then starts the new (or saved) multiplayer game and asks the net
// thread to host it, and closes the dialog.
void CGameSetupDialog::OnOk(ui::CScreenElement*) {
    if (static_cast<std::uint8_t>(Validate()) == 0) {
        return;
    }
    ReadControls();
    const GameLock locked(shared->GetLock());
    const std::uint32_t cd = single_player != 0 ? kPromptSinglePlayer : kPromptFreeGame + (random_amazons != 0 ? 1 : 0);
    if (draw_thread->PromptForCD(cd, 1u).len == 0) {
        return;
    }
    if (map_folder == g_mapDirSavedMulti.get()) {
        if (LoadSavedGame(*this)) {
            return;
        }
    } else {
        StartNewGame(*this);
    }
    if (static_cast<std::uint8_t>(g_gameSettings.get().IsSavegame()) == 0) {
        map_file = nullptr;  // (the settings own it now)
    }
    if (single_player == 0) {
        CreateSession(*this);
    }
    Element()->PostCommand(kCommandClose, 0u);
}

}  // namespace s3re::game
