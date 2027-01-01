#include "containers/vector.h"
#include "game/fileformats/file_check.h"
#include "game/fileformats/map_file.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/game_settings_new_game.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "game/ui/screen_element_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <memory>
#include <utility>

namespace s3re::game {

// framework/win32_errors.cpp

namespace {

constexpr std::uint32_t kCdPromptMode = 2;
constexpr std::uint32_t kCdPromptFlag = 1;
constexpr std::uint32_t kOpenMode = 1;
constexpr std::uint32_t kCommandStartGame = 0x17;      // the command PostCommand sends (probably "start the game")
constexpr std::uint32_t kUnreadableMapText = 0x9009c;  // raw-ok: a text id, the map selection's
constexpr std::uint32_t kNewGameLast = 60;             // NewGame's 13th argument

// The CD is there (PromptForCD returned a non-empty string).
bool CdPresent(const CMainMenu* menu) { return !menu->draw_thread->PromptForCD(kCdPromptMode, kCdPromptFlag).empty(); }

// map->Open(g_gameFolder + "\Map\" + "Tutorial\t1.map", 1).
void OpenTutorialMap(fileformats::CMapFile* map) {
    const std::string path = g_gameFolder.get() + texts::kMapSubfolder.c_str() + g_tutorialMapName;
    map->Open(&path, kOpenMode);
}

void StartTutorial(CMainMenu* self, containers::Vector<int>& listA, containers::Vector<int>& listB) {
    GameSettings* settings = &g_gameSettings.get();
    if (settings->FirstSetupHasParty()) {
        return;
    }
    if (!CdPresent(self)) {
        return;
    }
    if (!self->CheckSerialNumber()) {
        return;
    }
    auto map = std::make_unique<fileformats::CMapFile>(0);
    OpenTutorialMap(map.get());
    if (!fileformats::IsWholeMission(*map)) {
        self->draw_thread->ShowText(kUnreadableMapText);
        return;
    }
    std::uint8_t flag = 0;  // never read back
    map->ReadPartySetup(0, listA, listB, &flag);
    const std::uint32_t race = (&g_config.get())->HasAmazons();
    tooling::GameSettings_NewGameWithTooling(settings, 0, 0, 0, listA, listB, std::move(map), &g_tutorialMapName, 0, 0,
                                             0, race, 0, kNewGameLast);
    self->Element()->PostCommand(kCommandStartGame, 0);
}

}  // namespace

// Starts the tutorial map when the main menu's "Tutorial" button is pressed (after the CD and serial number checks).
void CMainMenu::OnTutorialButton(ui::CScreenElement* /*sender*/) {
    containers::Vector<int> listA;
    containers::Vector<int> listB;
    StartTutorial(this, listA, listB);
}

S3RE_METHOD(0x004753c0, CMainMenu::OnTutorialButton);

}  // namespace s3re::game
