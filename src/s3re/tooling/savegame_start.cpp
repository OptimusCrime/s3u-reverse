// Starting the game directly from a savegame (`s3re_launcher --load-save
// <file>`, S3RE_LOAD_SAVE), for whole-game checks on late-game states.
//
// Tooling, not a reimplementation. The game has no command-line option for
// loading a savegame, so this drives the game's own code the way the menus
// do:
//
// - `-map <file>` stores a startup map in the config object (0x7a7af0,
//   string at +0x15c). Menus::CDrawThread::OnStart (0x4932e0) then sets the
//   menu state (this+0x104) to 0x14, and the first call of
//   Menus::CDrawThread::Update (0x493880, the menu thread's per-frame update;
//   thiscall, one stack argument, `ret 4`; EAX is passed through) sets up a
//   new game from that map (GameSettings 0x431ab0) and starts it.
// - The load dialog (Menus::priv::CLoadGameDialog, handler 0x47a860) calls
//   GameSettings::LoadSaveGame (0x432b00) on the global GameSettings object
//   (0x7a7a18) with the path ("Save\" + name) and 0 (single player). It
//   returns 0 on success, 1 or 2 on errors (the dialog shows a message). On
//   success the dialog sends result 10, and Menus::CDrawThread::vf14
//   (0x494990, case 10 at 0x494e03) starts the game: this+0x144 = -1,
//   this+0x104 = 4, then 0x496c90(this, 1) (posts message 0x801 once).
// - LoadSaveGame sets GameSettings+0x28 (is a savegame) and keeps the open
//   file at +0x84; CLogicThread::OnStart (0x53c9e0) then calls the savegame
//   loader 0x508fa0 instead of CGameData::GenerateRandomMap/SeedRandom, so the RNG
//   state comes from the file and --seed has no effect.
//
// The launcher passes the save as `-map`, so the menu reaches state 0x14.
// The hook on Update then, on that first call, loads the savegame instead
// and does what the dialog result 10 does (without its 0x497020 check of
// the installed races), clears the startup map (0x413d50, as Update does
// after starting a map), and lets Update run on in state 4. If the load
// fails, the game is ended (exit code 4).
//
// Update is reimplemented and verified (game/ui/menu_thread_update.cpp;
// round c4, verified in the testing round t2), so this hook is an
// S3RE_HOOK_ALWAYS (it was an S3RE_PASSTHROUGH, then in round c4 an
// S3RE_HOOK_UNVERIFIED_ALWAYS): installed in every mode, it runs the
// tooling and then our Update, or the original in original mode (as
// before: original mode's behaviour is unchanged). The same hook drives the
// lobby logon for --lobby-logon (tooling/lobby_start.cpp) and the LAN game
// for --lan-host / --lan-join (tooling/lan_start.cpp), and the scripted
// menu runs of --menu-script (tooling/menu_script.cpp).

#include "game/call.h"
#include "game/globals.h"
#include "game/ui/menu_thread_update.h"
#include "game/ui/menus_layout.h"
#include "hooks.h"
#include "log.h"
#include "msvc6/string.h"
#include "system/c_library.h"
#include "system/environment.h"
#include "tooling/lan_start.h"
#include "tooling/lobby_start.h"
#include "tooling/menu_script.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using LoadSaveGameFn = int(__fastcall*)(void* settings, void* edx, const msvc6::String* path,
                                        int multiplayer);
using DrawThreadPostFn = void(__fastcall*)(menus::CDrawThread* self, void* edx, int arg);
using ClearStartupMapFn = void(__fastcall*)(void* config, void* edx);

}  // namespace

std::uint32_t __fastcall MenuDrawThread_UpdateWithTooling(menus::CDrawThread* self, void* edx,
                                                         std::uint32_t redraw);

namespace {

S3RE_HOOK_ALWAYS(0x00493880, MenuDrawThread_Update, MenuDrawThreadUpdateFn, Original_MenuDrawThread_Update,
                 MenuDrawThread_UpdateWithTooling);

const auto GameSettings_LoadSaveGame = reinterpret_cast<LoadSaveGameFn>(S3RE_CODE(0x00432b00, GameSettings_LoadSaveGame));
const auto MenuDrawThread_Post = reinterpret_cast<DrawThreadPostFn>(S3RE_CODE(0x00496c90, MenuDrawThread_ExitMenus));
const auto Config_ClearStartupMap = reinterpret_cast<ClearStartupMapFn>(S3RE_CODE(0x00413d50, GameConfig_ClearStartMap));

constexpr std::uint32_t kMenuStartupMap = 0x14;
constexpr std::uint32_t kMenuStartGame = 4;

std::string SaveToLoad() {
    char value[MAX_PATH * 2] = {};
    const DWORD length = LauncherOption("S3RE_LOAD_SAVE", value, sizeof(value));
    return (length > 0 && length < sizeof(value)) ? std::string(value, length) : std::string();
}

bool g_handled = false;  // only touched by the menu thread

void LoadSave(menus::CDrawThread* self, const std::string& path) {
    msvc6::String name{};
    msvc6::Original_String_Tidy(&name, nullptr, 0);
    msvc6::Original_String_AssignChars(&name, nullptr, path.c_str(),
                                       static_cast<std::uint32_t>(path.size()));
    const int result = GameSettings_LoadSaveGame(&g_gameSettings, nullptr, &name, 0);
    msvc6::Original_String_Tidy(&name, nullptr, 1);
    if (result != 0) {
        S3RE_LOG("load-save: GameSettings::LoadSaveGame(%s) failed with %d; ending the game",
                 path.c_str(), result);
        KillProgram(4);
        return;
    }
    S3RE_LOG("load-save: loaded %s; starting the game", path.c_str());
    self->unk144 = -1;
    self->menuState = kMenuStartGame;
    MenuDrawThread_Post(self, nullptr, 1);
    Config_ClearStartupMap(&g_config, nullptr);
}

}  // namespace

std::uint32_t __fastcall MenuDrawThread_UpdateWithTooling(menus::CDrawThread* self, void* edx,
                                                         std::uint32_t redraw) {
    if (!g_handled && self->menuState == kMenuStartupMap && self->unk134 == 0) {
        g_handled = true;
        const std::string path = SaveToLoad();
        if (!path.empty()) {
            LoadSave(self, path);
        }
    }
    tooling::DriveLobbyLogon(self);  // --lobby-logon (lobby_start.cpp)
    tooling::DriveLanGame(self);     // --lan-host / --lan-join (lan_start.cpp)
    tooling::KeepMenusStepping(self);  // --stay-active (lan_start.cpp)
    tooling::DriveMenuScript(self);    // --menu-script (menu_script.cpp)
    if (hooks::OriginalMode()) {
        return Original_MenuDrawThread_Update(self, edx, redraw);
    }
    return MenuDrawThread_Update(self, edx, redraw);
}

}  // namespace s3re::game
