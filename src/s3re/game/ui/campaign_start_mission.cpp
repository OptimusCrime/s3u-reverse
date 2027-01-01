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

constexpr std::uint32_t kCdPromptFlag = 1;
constexpr std::uint32_t kOpenMode = 1;
constexpr std::uint32_t kCommandNoCd = 1;              // PostCommand(1, 0): no CD, back
constexpr std::uint32_t kCommandStartMission = 2;      // PostCommand(2, 0): the mission is set up
constexpr std::uint32_t kUnreadableMapText = 0x9009c;  // raw-ok: a text id, the map selection's
constexpr std::uint32_t kNewGameLast = 60;             // NewGame's 13th argument

void PostToElement(CCampaignDialog* dialog, std::uint32_t command) { dialog->Element()->PostCommand(command, 0); }

std::uint32_t MissionCd(std::int32_t mission) { return g_config->CampaignMissionCD(mission); }

// The mission's CD is there (PromptForCD returned a non-empty string).
bool CdPresent(const CCampaignDialog* dialog) {
    return !dialog->draw_thread->PromptForCD(MissionCd(dialog->mission), kCdPromptFlag).empty();
}

const char* MissionMapName(std::int32_t mission) { return g_missionMapNames.get()[mission]; }

// map->Open(PathString(mission's CD) + g_missionMapNames[mission], 1).
void OpenMissionMap(fileformats::CMapFile* map, std::int32_t mission) {
    const GameConfig& config = g_config.get();
    const std::string path =
        config.PathString(config.PathIndexForFileKind(MissionCd(mission))) + MissionMapName(mission);
    map->Open(&path, kOpenMode);
}

void StartGame(GameSettings* settings, std::unique_ptr<fileformats::CMapFile> map, std::int32_t mission,
               containers::Vector<int>& listA, containers::Vector<int>& listB) {
    const std::string name(MissionMapName(mission));
    const std::uint32_t race = (&g_config.get())->HasAmazons();
    tooling::GameSettings_NewGameWithTooling(settings, 0, 0, 0, listA, listB, std::move(map), &name, 0, 0, 0, race, 0,
                                             kNewGameLast);
}

void StartMission(CCampaignDialog* self, containers::Vector<int>& listA, containers::Vector<int>& listB) {
    CCampaignDialog* const dialog = self;
    GameSettings* settings = &g_gameSettings.get();
    if (settings->FirstSetupHasParty()) {
        return;
    }
    if (!CdPresent(dialog)) {
        PostToElement(dialog, kCommandNoCd);
        return;
    }
    auto map = std::make_unique<fileformats::CMapFile>(0);
    OpenMissionMap(map.get(), dialog->mission);
    if (!fileformats::IsWholeMission(*map)) {
        dialog->draw_thread->ShowText(kUnreadableMapText);
        return;
    }
    std::uint8_t flag = 0;  // (not read)
    map->ReadPartySetup(0, listA, listB, &flag);
    StartGame(settings, std::move(map), dialog->mission, listA, listB);
    PostToElement(dialog, kCommandStartMission);
}

}  // namespace

// Starts the selected campaign mission when the campaign dialog's start button is pressed: checks for the mission's CD,
// opens the mission map and sets up a new game with it.
void CCampaignDialog::OnStartMission(ui::CScreenElement* /*sender*/) {
    containers::Vector<int> listA;
    containers::Vector<int> listB;
    StartMission(this, listA, listB);
}

S3RE_METHOD(0x00479a30, CCampaignDialog::OnStartMission);

}  // namespace s3re::game
