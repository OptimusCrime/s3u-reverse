// The menu thread's screens: who gets a dialog's result, switching to another screen, and the results of the main menu
// and the game launch dialog.

#include "game/framework/win32_errors.h"
#include "game/ui/ui_dialog_globals.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/new_screen.h"
#include "game/call.h"
#include "game/fileformats/map_file.h"
#include "game/ui/game_settings_layout.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/menus_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/ui/screen_dialogs_layout.h"
#include "msvc6/format.h"

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <memory>

namespace s3re::game {

namespace {

using menus::CDrawThread;

constexpr std::uint32_t kNoDefaultLine = 5473;  // 0x1561
constexpr std::uint32_t kNoScreenLine = 5478;   // 0x1566

// Menu states (+0x104), as in menu_thread_members.cpp.
enum MenuState : std::uint32_t {
    kStateMainMenu = 0,
    kStateQuit = 1,
    kStateConnection = 2,
    kStateGameLaunch = 3,
    kStateStartGame = 4,
    kStateLobby = 7,
    kStateCampaign = 16,
    kStateLoadGame = 18,
    kStateCredits = 19,
    kStateBriefing = 21,
    kStateCampaignEnd = 22,
};

// OnResultMessage's table (0x4944f4): the handler that gets the result in each
// menu state 0..22.
bool ResultOfState(CDrawThread* self, std::uint32_t state, std::uint32_t code, std::uint32_t argument) {
    switch (state) {
    case kStateMainMenu: return self->OnMainMenuResult(code, argument);
    case kStateConnection: return self->OnConnectionResult(code, argument);
    case kStateGameLaunch: return self->OnGameLaunchResult(code, argument);
    case 6: return self->OnLogonResult(code, argument);
    case kStateLobby: return self->OnLobbyResult(code, argument);
    case 8: return self->OnScreen8Result(code, argument);
    case 9: return self->OnGameSetupResult(code, argument);
    case 14:
    case 15: return self->OnGameEnded(code, argument);
    case kStateCampaign: return self->OnCampaignResult(code, argument);
    case 17: return self->OnCampaignSelectResult(code, argument);
    case kStateLoadGame: return self->OnLoadGameResult(code, argument);
    case kStateCredits: return self->OnCreditsResult(code, argument);
    case kStateBriefing: return self->OnBriefingResult(code, argument);
    case kStateCampaignEnd: return self->OnCampaignEndResult(code, argument);
    default: return false;  // (no handler)
    }
}

// Result codes (message +0xc).
constexpr std::uint32_t kResultBack = 1;
constexpr std::uint32_t kResultStart = 10;
constexpr std::uint32_t kResultMainMenu = 13;

constexpr std::uint32_t kOriginMainMenu = 0;
constexpr std::uint32_t kOriginConnection = 2;

// Map file chunks of a briefing.
constexpr std::uint32_t kChunkBriefing = 11;
constexpr std::uint32_t kChunkBriefingExtra = 12;

// Dialog sizes.

std::unique_ptr<ui::CDialog> NewMainMenu(CDrawThread* self) { return NewScreen<CMainMenu>(self->graphics.get(), self); }

// The campaign screen (state 16): the campaign dialog when the mission's CD
// prompt gives a text (0x4945e1), else the main menu in state 0.
std::unique_ptr<ui::CDialog> NewCampaignScreen(CDrawThread* self) {
    const auto mission = static_cast<std::uint32_t>(self->campaign_mission);
    if (!self->PromptForCD(g_config.get().CampaignMissionCD(mission), 1).empty()) {
        return NewScreen<CCampaignDialog>(self->graphics.get(), self, mission);
    }
    self->menuState = kStateMainMenu;
    return NewMainMenu(self);
}

// SetActualScreen's default screens (jump table 0x494954, index table
// 0x49496c).
std::unique_ptr<ui::CDialog> DefaultScreen(CDrawThread* self) {
    switch (self->menuState) {
    case kStateMainMenu: return NewMainMenu(self);
    case kStateCampaign: return NewCampaignScreen(self);
    case kStateLoadGame: return NewScreen<CLoadGameDialog>(self->graphics.get(), self);
    case kStateCredits: return NewScreen<CCreditsDialog>(self->graphics.get());
    case kStateCampaignEnd:
        return NewScreen<CCampaignEndDialog>(self->graphics.get(), self,
                                             static_cast<std::uint32_t>(self->campaign_mission));
    default:
        Win32_ThrowAssertmentFailed(texts::kNoDefaultForState.c_str(), texts::kNetdialogsFile.c_str(), kNoDefaultLine);
        return nullptr;
    }
}

// Result 10 in single player with a briefing chunk: the briefing dialog
// (0x49567f).
void ShowBriefing(CDrawThread* self, fileformats::CMapFile* map, const fileformats::MapTextChunk* briefingChunk) {
    const auto* const extraChunk = static_cast<const fileformats::MapTextChunk*>(map->GetChunk(kChunkBriefingExtra, 0));
    const std::string briefing = briefingChunk->text;
    const std::string extra = extraChunk != nullptr ? extraChunk->text : texts::kEmpty.c_str();
    self->SetActualScreen(kStateBriefing,
                          std::make_unique<CBriefingDialog>(self->graphics.get(), self, briefing, extra));
    if (extraChunk != nullptr) {
        map->ReleaseChunk(kChunkBriefingExtra, 0);
    }
    map->ReleaseChunk(kChunkBriefing, 0);
}

}  // namespace

// A dialog of the menus ended: passes its result to the handler of the screen being shown (or of the message box /
// modal dialog on top).
bool menus::CDrawThread::OnCommand(ui::Message message) {
    const std::uint32_t code = message.command;
    const std::uint32_t argument = message.argument;
    if (message_box_shown != 0) {
        return OnMessageBoxResult(code, argument);
    }
    if (modal_depth != 0) {
        return OnModalDialogResult(code, argument);
    }
    const std::uint32_t state = menuState;
    if (state == kStateQuit) {
        return true;
    }
    return ResultOfState(this, state, code, argument);
}

// Switches the menus to another screen: closes the current one and shows the given one (or the default screen of the
// new menu state).
void menus::CDrawThread::SetActualScreen(std::uint32_t state, std::unique_ptr<ui::CDialog> screen) {
    menuState = state;
    RemoveChild(ui::ElementOrNull(current_screen.get()));
    current_screen.reset();
    if (screen == nullptr) {
        screen = DefaultScreen(this);
    }
    current_screen = std::move(screen);
    if (current_screen == nullptr) {
        Win32_ThrowOutOfMemory(texts::kActualScreenPtr.c_str(), texts::kNetdialogsFile.c_str(), kNoScreenLine);
    }
    AddChild(ui::ElementOrNull(current_screen.get()));
}

// The game launch dialog closed: back to where it came from, to the main menu, or start the game (through the map's
// briefing if it has one).
bool menus::CDrawThread::OnGameLaunchResult(std::uint32_t code, std::uint32_t) {
    switch (code) {
    case kResultBack:
        if (lobby_origin == kOriginMainMenu) {
            SetActualScreen(kStateMainMenu, NewMainMenu(this));
        } else if (lobby_origin == kOriginConnection) {
            SetActualScreen(kStateConnection, NewScreen<CConnectionDialog>(graphics.get(), this, shared));
        } else {
            SetActualScreen(kStateLobby, NewScreen<CLobbyDialog>(graphics.get(), this, shared));
        }
        return true;
    case kResultMainMenu:
        SetActualScreen(kStateConnection,
                        NewMainMenu(this));  // state 2, as the original
        return true;
    case kResultStart: {
        if (!g_gameSettings.get().IsMultiplayer()) {
            fileformats::CMapFile* const map = g_gameSettings.get().GetMapFile();
            const auto* const briefingChunk =
                static_cast<const fileformats::MapTextChunk*>(map->GetChunk(kChunkBriefing, 0));
            if (briefingChunk != nullptr) {
                ShowBriefing(this, map, briefingChunk);
                return true;
            }
        }
        if (IsCDPresent(static_cast<std::uint32_t>(g_installedCdCopy0))) {
            menuState = kStateStartGame;
            ExitMenus(1);
        }
        return true;
    }
    default: return false;
    }
}

namespace {

constexpr std::uint32_t kStateLogon = 6;
constexpr std::uint32_t kStateGameSetup = 9;
constexpr std::uint32_t kStateVideo = 10;
constexpr std::uint32_t kStateNationSelect = 17;
constexpr std::uint32_t kAmazonsVideos = 3;         // GetCDVideoDirectory's argument
constexpr std::uint32_t kVideoErrorText = 0x900da;  // raw-ok: a text id
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::int32_t kNoMission = -1;
constexpr std::int32_t kAmazonsCampaignMission = 98;

// Main menu result codes (message +0xc).
enum MainMenuResult : std::uint32_t {
    kMainQuit = 1,
    kMainNewCampaign = 3,
    kMainNewCampaignAlt = 4,
    kMainAmazonsIntro = 5,
    kMainGameSetup = 6,
    kMainConnection = 7,
    kMainLogon = 8,
    kMainSavegameLoaded = 10,
    kMainLoadGame = 22,
    kMainAmazonsCampaign = 23,
    kMainCredits = 24,
};

// Code 5 (0x494a76): the Amazons' intro video.
void PlayAmazonsIntro(CDrawThread* self) {
    self->after_video_state = kStateNationSelect;
    self->menuState = kStateVideo;
    Dialog_Shutdown();
    const std::string file = g_config.get().GetCDVideoDirectory(kAmazonsVideos) + g_amazonsCampaignVideos.get()[0];
    const std::uint32_t code = dynamic_cast<menus::CDrawer*>(self->drawer.get())->PlayVideo(file);
    if (static_cast<std::uint16_t>(code) == 0) {
        return;
    }
    self->OnVideoFinished();
    char text[0x800];
    msvc6::Sprintf(text, texts::kVideoErrorFormat.c_str(), self->graphics->TextAddress(kVideoErrorText, kAnyVariant),
                   code);
    const std::string message(text);
    self->ShowMessageBox(message, 1);
}

// Code 8 (0x494e5d): the lobby logon.
void ShowLogon(CDrawThread* self) {
    self->campaign_mission = kNoMission;
    const std::uint32_t flag = g_config.get().Byte6C() & 0xff;
    const std::string none;
    self->SetActualScreen(
        kStateLogon, std::make_unique<CLogonDialog>(self->graphics.get(), self, self->shared, flag, 0, none, none, 0));
}

// Codes 10 / 23: start the game when its CD is present.
void StartIfCD(CDrawThread* self, std::uint32_t cd, std::int32_t mission) {
    if (!self->IsCDPresent(cd)) {
        return;
    }
    self->campaign_mission = mission;
    self->menuState = kStateStartGame;
    self->ExitMenus(1);
}

}  // namespace

// A main menu button was chosen: quit, the campaigns, the intro video, a new game, network play, loading a game or the
// credits.
bool menus::CDrawThread::OnMainMenuResult(std::uint32_t code, std::uint32_t) {
    switch (code) {
    case kMainQuit:
        menuState = kStateQuit;
        ExitMenus(2);
        return true;
    case kMainNewCampaign:
    case kMainNewCampaignAlt: {
        const std::uint32_t variant = code == kMainNewCampaignAlt ? 1 : 0;
        SetActualScreen(kStateNationSelect, NewScreen<CNationSelectDialog>(graphics.get(), this, variant));
        return true;
    }
    case kMainAmazonsIntro: PlayAmazonsIntro(this); return true;
    case kMainGameSetup: {
        campaign_mission = kNoMission;
        lobby_origin = kOriginMainMenu;
        SetActualScreen(kStateGameSetup, NewScreen<CGameSetupDialog>(graphics.get(), this, shared, 1));
        return true;
    }
    case kMainConnection: {
        campaign_mission = kNoMission;
        SetActualScreen(kStateConnection, NewScreen<CConnectionDialog>(graphics.get(), this, shared));
        return true;
    }
    case kMainLogon: ShowLogon(this); return true;
    case kMainSavegameLoaded:
        StartIfCD(this, static_cast<std::uint32_t>((g_installedCdCopy1 & g_installedCdCopy3) | g_installedCdCopy4),
                  kNoMission);
        return true;
    case kMainLoadGame:
        campaign_mission = kNoMission;
        SetActualScreen(kStateLoadGame, nullptr);
        return true;
    case kMainAmazonsCampaign:
        StartIfCD(this, static_cast<std::uint32_t>(g_installedCd & g_installedCdCopy4), kAmazonsCampaignMission);
        return true;
    case kMainCredits: SetActualScreen(kStateCredits, nullptr); return true;
    default: return false;
    }
}

S3RE_METHOD(0x00494990, menus::CDrawThread::OnMainMenuResult);

S3RE_METHOD(0x00494260, menus::CDrawThread::OnCommand);
S3RE_METHOD(0x00494550, menus::CDrawThread::SetActualScreen);
S3RE_METHOD(0x004955b0, menus::CDrawThread::OnGameLaunchResult);

}  // namespace s3re::game
