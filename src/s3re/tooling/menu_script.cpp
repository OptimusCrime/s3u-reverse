// Scripted menu runs: --menu-script NAME (S3RE_MENU_SCRIPT), for the menu
// check tools/check_menus.py (docs/tools/runtime_checks.md, "Menu runs").
//
// Tooling, not a reimplementation: runs in original mode too and only calls
// the game's own code through its addresses (CButton::Click 0x41a9b0 on a
// dialog's button, which runs the button's functor and posts its result as
// a click does; CLoadGameDialog::OnEntryChosen 0x47a860 as a click on the
// list does), from the menu thread's per-frame Update (hook in
// savegame_start.cpp), as lobby_start.cpp and lan_start.cpp do.
//
// A script is a list of steps. Each step waits for a menu state (CDrawThread
// +0x104) and a screen (the current screen's class), with no message box
// and no modal dialog (or, for a message-box step, with a message box), for
// kSettleFrames frames in a row; then it acts and the next step starts.
// A video (menu state 10, e.g. the intro) is skipped after kSettleFrames
// frames with OnVideoFinished 0x497c40, as any key does. Every step, menu
// state change and message box is logged ("menu-script: ..."), and every 10
// seconds a heartbeat says where the script waits. A "screen" step logs the
// hash of the menus' back surface (screen_hash.cpp): the comparison of what
// the menus show. The script state lives in this DLL, so a script goes on
// in the menus that open after a game ended.
//
// The scripts (the main menu's buttons, CMainMenu 0x474010: +0xc8 tutorial,
// +0x15c campaign, +0x318 option, +0x568 online help, +0x690 credits,
// +0x724 quit, +0x7b8 load game):
//   menus      the menu tour, no game: load-game dialog (both tabs: Fill-
//              SaveGameList, FillCampaignList), back; campaign -> nation
//              selection (CNationSelectDialog, mode 0) -> the Romans
//              (button +0xc4, result 14) -> campaign dialog (mission 0;
//              PlayBriefingAudio), back; credits (CCreditsDialog), closed
//              by its full-screen button +0x134; the option button twice
//              (each a message box, answered with its OK button
//              CMessageBox +0xc8 -> OnOk); the online help (ShellExecuteExA
//              is intercepted: logged, fails with ERROR_FILE_NOT_FOUND, so
//              no browser or viewer opens); quit (+0x724).
//   campaign   campaign -> the Romans -> campaign dialog -> start mission
//              (+0x9a4, OnStartMission) -> the first Roman mission runs
//              (use --exit-after-ticks).
//   mission    campaign -> the Romans -> campaign dialog, then the campaign
//              dialog of mission S3RE_MENU_MISSION (--menu-mission N, N =
//              g_campaignMission 1..72: +0x144 = N - 1 and SetActualScreen
//              0x494550 with state 16, what the menus do when a campaign
//              goes on with its next mission, 0x495426) -> start mission.
//   tutorial   the tutorial button -> the first tutorial map runs.
//   load-save  load-game dialog -> OnEntryChosen for S3RE_MENU_SAVE (default
//              "slot 1.sav"; LoadSaveGame reads Save\ itself, read-only) ->
//              the savegame runs.
//   single-player  single player (+0x3ac) -> the game setup, whose map
//              selection opens by itself (modal): the "Single" tab
//              (OnTabButton), OnMapSelected for S3RE_MENU_MAP (default
//              "Beginner I"), OK; the setup's OK (+0x3058) -> the game
//              launch dialog: the Romans' race button (+0x70c,
//              OnRaceButton), start (+0xa34) -> the briefing
//              (CBriefingDialog, state 21; OnGameLaunchResult) -> its start
//              button (+0x974) -> the map runs.
//   campaign-end, tutorial-end, single-player-end  the same with the game
//              finished (--give-up-at, --finish-at): the statistics, then
//              the campaign dialog again (a mission not won) or the main
//              menu, quit.
//   leftovers  what the other scripts leave out, no game: the map list's
//              scroll bar with the mouse (its buttons, the track below and
//              above the thumb: CVScrollBar::OnLButtonDown 0x41e470 /
//              OnButtonClicked / ScrollBy), the game setup's type buttons
//              (the goods objective asks for its minutes in a message box
//              with an edit field: ShowMessageBox3 0x496f20), the screen
//              after a campaign's last mission (CCampaignEndDialog
//              0x476d60, shown with SetActualScreen as OnGameEnded does
//              after every eighth mission of the Mission CD), the credits
//              with the end of their music (MM_MCINOTIFY to the game
//              window: CCreditsDialog::OnMessage20 0x492750), quit.
//   game-end   for a game started with `-map` and --give-up-at: when the
//              game is over the menus open with the statistics
//              (CGameStatsDialog, state 14 or 15): screen, its button +0x6c4
//              (result 2 -> OnGameEnded), then the main menu: screen, quit.
//   input-single-player  single-player with real input (input_inject.cpp:
//              window messages to the game window, so CSiedlerMainWindow's
//              handlers and the controls' mouse and key handlers run): the
//              buttons clicked with the mouse (CButton::OnLButtonDown/Up),
//              in the map selection Tab and Shift+Tab (CDialog::OnKeyDown),
//              its map list (CListBox) and player list (CListView, left and
//              right click), the setup's game name edit (keys and typing:
//              CEditControl::OnKeyDown / OnChar), the team setup dropdown
//              ("Teams", so the team count up-down works: up, down; then
//              "Map Defaults" again) and the team list,
//              the launch dialog and the briefing; then the map runs (an
//              --input-script can go on in the game).
// Before the first step the mouse cursor is put in the bottom right corner
// of the screen (SetCursorPos), away from the window, so no button is
// highlighted under it.

#include "game/call.h"
#include "msvc6/system_c.h"
#ifdef S3RE_PORTABLE
#include "system/start.h"
#endif
#include "system/environment_variables.h"
#include "tooling/menu_script.h"

#include "game/ui/list_box_methods.h"
#include "game/ui/load_game_dialog_methods.h"
#include "game/ui/map_select_dialog_methods.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menu_draw_thread_methods.h"
#include "game/ui/menus_layout.h"
#include "game/ui/screen_dialogs_layout.h"
#include "log.h"
#include "tooling/tool_time.h"
#include "msvc6/string.h"
#include "game/vtables.h"
#include "msvc6/virtual_class.h"
#include "test/difftest.h"
#include "tooling/dialog_class.h"
#include "tooling/input_codes.h"
#include "tooling/input_inject.h"
#include "tooling/menu_controls.h"
#include "tooling/screen_hash.h"
#include "watcom/vector_base.h"

#ifndef S3RE_PORTABLE
#include <windows.h>
#include <shellapi.h>
#include <detours.h>
#endif

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::tooling {

namespace {


constexpr unsigned long kLastCampaignMission = 72;      // 3 x 8 + 3 x 8 (Mission CD) + 2 x 12 (Amazons)

constexpr std::uint32_t kStateMainMenu = 0;
constexpr std::uint32_t kStateVideo = 10;
constexpr std::uint32_t kStateGameEnded = 14;
constexpr std::uint32_t kStateGameEndedCampaign = 15;
constexpr std::uint32_t kStateCampaign = 16;
constexpr std::uint32_t kStateNationSelect = 17;
constexpr std::uint32_t kStateLoadGame = 18;
constexpr std::uint32_t kStateCampaignEnd = 22;
constexpr std::uint32_t kStateCredits = 19;
constexpr int kAnyState = -1;
constexpr int kGameEndedStates = -2;  // 14 or 15

// The main menu's buttons (CMainMenu 0x474010).
constexpr std::uint32_t kMainTutorial = offsetof(game::CMainMenu, tutorial_button);
constexpr std::uint32_t kMainCampaign = offsetof(game::CMainMenu, campaign_button);
constexpr std::uint32_t kMainOption = offsetof(game::CMainMenu, option_button);
constexpr std::uint32_t kMainHelp = offsetof(game::CMainMenu, help_button);
constexpr std::uint32_t kMainCredits = offsetof(game::CMainMenu, credits_button);
constexpr std::uint32_t kMainQuit = offsetof(game::CMainMenu, quit_button);
constexpr std::uint32_t kMainLoadGame = offsetof(game::CMainMenu, load_game_button);
// CLoadGameDialog 0x47a320.
constexpr std::uint32_t kLoadBack = offsetof(game::CLoadGameDialog, load_button);          // result 1
constexpr std::uint32_t kLoadSavesTab = offsetof(game::CLoadGameDialog, saved_games_button);
constexpr std::uint32_t kLoadCampaignsTab = offsetof(game::CLoadGameDialog, campaigns_button);
// CNationSelectDialog 0x476f10, mode 0: +0xc4 result 14 (the Romans).
constexpr std::uint32_t kNationRomans = offsetof(game::CNationSelectDialog, race_picture0);
// CCampaignDialog 0x478b90.
constexpr std::uint32_t kCampaignStart = offsetof(game::CCampaignDialog, start_button);     // OnStartMission
constexpr std::uint32_t kCampaignBack = offsetof(game::CCampaignDialog, back_button);      // result 1
// CCreditsDialog 0x4923d0: one button over the whole screen, result 1.
constexpr std::uint32_t kCreditsButton = offsetof(game::CCreditsDialog, close_button);
// CGameStatsDialog 0x491820: one button over the whole screen, result 2.
constexpr std::uint32_t kStatsButton = offsetof(game::CGameStatsDialog, close_button);

// The main menu's single player button (result 6: CGameSetupDialog).
constexpr std::uint32_t kMainSinglePlayer = offsetof(game::CMainMenu, single_player_button);
// The map selection CGameSetupDialog opens by itself (OnChooseMap 0x4878b0 ->
// RunModalDialog 0x496cd0, which pushes the dialog's element on the current
// screen's group (+0x38) as its captured child (+0x30)); CMapSelectDialog
// 0x47fea0: its element at +0x269c, the "Single" maps tab +0x15c, OK +0x440,
// the list's names (WCValOrderedVector<String>) +0x257c.
constexpr std::uint32_t kMapSelectSingleTab = offsetof(game::CMapSelectDialog, tab_single);
constexpr std::uint32_t kMapSelectOk = offsetof(game::CMapSelectDialog, ok_button);
// The map list (CListBox +0x4d8): a click sets its selection, then calls the
// functor; OnOk 0x482c30 needs the selection.
constexpr std::uint32_t kMapSelectList = offsetof(game::CMapSelectDialog, map_list);
// CGameSetupDialog 0x484410: OK +0x3058 (result 2: CGameLaunchDialog).
constexpr std::uint32_t kSetupOk = offsetof(game::CGameSetupDialog, ok_button);
// CGameLaunchDialog 0x48b8d0: the race buttons (+0x70c the Romans; their
// functor OnRaceButton 0x48ddf0), the start button +0xa34 (OnStartGame).
constexpr std::uint32_t kLaunchRaceRomans = offsetof(game::CGameLaunchDialog, race_button1);
constexpr std::uint32_t kLaunchStart = offsetof(game::CGameLaunchDialog, start_button);
// CBriefingDialog 0x479de0: the start button +0x974 (result 2).
constexpr std::uint32_t kBriefingStart = offsetof(game::CBriefingDialog, ok_button);
constexpr std::uint32_t kStateGameSetup = 9;
constexpr std::uint32_t kStateGameLaunch = 3;
constexpr std::uint32_t kStateBriefing = 21;

// A step acts once its screen has been there for kSettleFrames frames and
// kSettleMs milliseconds (the menus update about twice a second when idle,
// much faster while something moves).
constexpr int kSettleFrames = 3;
constexpr std::uint32_t kSettleMs = 1500;
constexpr std::uint32_t kHeartbeatMs = 10000;

enum class Op {
    Screen,      // log the screen hash (the step's label)
    Click,       // CButton::Click on the current screen + arg (the modal dialog + arg for Wait::Modal)
    BoxOk,       // Click on the message box's OK button
    ChooseSave,  // OnEntryChosen for the savegame S3RE_MENU_SAVE
    ChooseMap,   // the map selection's OnMapSelected for the map S3RE_MENU_MAP
    ChooseMission,  // the campaign dialog of mission S3RE_MENU_MISSION
    CampaignEnd,    // the screen after the last mission of campaign arg (0..8)
    MusicEnds,      // MM_MCINOTIFY to the game window
    // Real input (window messages to the game window, input_inject.cpp); the
    // control is the screen (or modal dialog) + arg:
    MouseClick,     // a left click in the middle of the control (+ arg2: a member control's offset in it)
    MouseLow,       // a left click in the lower part of the control (a scroll bar's track below the thumb)
    MouseHigh,      // a left click in its upper part
    MouseRight,     // a right click in the middle of the control
    ListBoxLine,    // a left click on visible line arg2 of the CListBox
    ListViewLine,   // a left click on line arg2 of the CListView (first column), then a right click there
    Keys,           // the keys of `text` (input_script.cpp's names, separated by spaces)
    Type,           // WM_CHAR for each character of `text`
};

enum class Wait {
    Idle,   // no message box, no modal dialog
    Box,    // a message box is shown
    Modal,  // the map selection runs as a modal dialog (CGameSetupDialog opens it)
};

struct Step {
    const char* label;
    int state;              // the menu state to wait for (kAnyState, kGameEndedStates)
    const char* screen;     // the current screen's class (null: any)
    Wait wait;
    Op op;
    std::uint32_t arg;
    std::uint32_t arg2 = 0;
    const char* text = nullptr;
};

constexpr Wait kIdle = Wait::Idle;
constexpr Wait kBox = Wait::Box;
constexpr Wait kModal = Wait::Modal;

constexpr const char* kCBriefingDialog = "CBriefingDialog";
constexpr const char* kCCampaignDialog = "CCampaignDialog";
constexpr const char* kCCampaignEndDialog = "CCampaignEndDialog";
constexpr const char* kCGameLaunchDialog = "CGameLaunchDialog";
constexpr const char* kCGameSetupDialog = "CGameSetupDialog";
constexpr const char* kCCreditsDialog = "CCreditsDialog";
constexpr const char* kCGameStatsDialog = "CGameStatsDialog";
constexpr const char* kCLoadGameDialog = "CLoadGameDialog";
constexpr const char* kCMainMenu = "CMainMenu";
constexpr const char* kCNationSelectDialog = "CNationSelectDialog";

constexpr int kMain = static_cast<int>(kStateMainMenu);
constexpr int kLoad = static_cast<int>(kStateLoadGame);
constexpr int kNation = static_cast<int>(kStateNationSelect);
constexpr int kCampaign = static_cast<int>(kStateCampaign);
constexpr int kCredits = static_cast<int>(kStateCredits);

const std::vector<Step> kMenusScript = {
    {"main-menu", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"open load game", kMain, kCMainMenu, kIdle, Op::Click, kMainLoadGame},
    {"load-game-saves", kLoad, kCLoadGameDialog, kIdle, Op::Screen, 0},
    {"campaigns tab", kLoad, kCLoadGameDialog, kIdle, Op::Click, kLoadCampaignsTab},
    {"load-game-campaigns", kLoad, kCLoadGameDialog, kIdle, Op::Screen, 0},
    {"saved games tab", kLoad, kCLoadGameDialog, kIdle, Op::Click, kLoadSavesTab},
    {"load-game-saves-again", kLoad, kCLoadGameDialog, kIdle, Op::Screen, 0},
    {"load game: back", kLoad, kCLoadGameDialog, kIdle, Op::Click, kLoadBack},
    {"open campaign", kMain, kCMainMenu, kIdle, Op::Click, kMainCampaign},
    {"nation-select", kNation, kCNationSelectDialog, kIdle, Op::Screen, 0},
    {"the Romans", kNation, kCNationSelectDialog, kIdle, Op::Click, kNationRomans},
    {"campaign-roman", kCampaign, kCCampaignDialog, kIdle, Op::Screen, 0},
    {"campaign: back", kCampaign, kCCampaignDialog, kIdle, Op::Click, kCampaignBack},
    {"main-menu-again", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"open credits", kMain, kCMainMenu, kIdle, Op::Click, kMainCredits},
    {"credits: close", kCredits, kCCreditsDialog, kIdle, Op::Click, kCreditsButton},
    {"option button", kMain, kCMainMenu, kIdle, Op::Click, kMainOption},
    {"option-box", kMain, 0, kBox, Op::Screen, 0},
    {"option box: OK", kMain, 0, kBox, Op::BoxOk, 0},
    {"option button again", kMain, kCMainMenu, kIdle, Op::Click, kMainOption},
    {"option-box-again", kMain, 0, kBox, Op::Screen, 0},
    {"option box again: OK", kMain, 0, kBox, Op::BoxOk, 0},
    {"online help", kMain, kCMainMenu, kIdle, Op::Click, kMainHelp},
    {"main-menu-last", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"quit", kMain, kCMainMenu, kIdle, Op::Click, kMainQuit},
};

const std::vector<Step> kCampaignScript = {
    {"main-menu", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"open campaign", kMain, kCMainMenu, kIdle, Op::Click, kMainCampaign},
    {"nation-select", kNation, kCNationSelectDialog, kIdle, Op::Screen, 0},
    {"the Romans", kNation, kCNationSelectDialog, kIdle, Op::Click, kNationRomans},
    {"campaign-roman", kCampaign, kCCampaignDialog, kIdle, Op::Screen, 0},
    {"start mission", kCampaign, kCCampaignDialog, kIdle, Op::Click, kCampaignStart},
};

const std::vector<Step> kMissionScript = {
    {"main-menu", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"open campaign", kMain, kCMainMenu, kIdle, Op::Click, kMainCampaign},
    {"nation-select", kNation, kCNationSelectDialog, kIdle, Op::Screen, 0},
    {"the Romans", kNation, kCNationSelectDialog, kIdle, Op::Click, kNationRomans},
    {"campaign-roman", kCampaign, kCCampaignDialog, kIdle, Op::Screen, 0},
    {"choose the mission", kCampaign, kCCampaignDialog, kIdle, Op::ChooseMission, 0},
    {"campaign-mission", kCampaign, kCCampaignDialog, kIdle, Op::Screen, 0},
    {"start mission", kCampaign, kCCampaignDialog, kIdle, Op::Click, kCampaignStart},
};

const std::vector<Step> kTutorialScript = {
    {"main-menu", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"tutorial", kMain, kCMainMenu, kIdle, Op::Click, kMainTutorial},
};

const std::vector<Step> kLoadSaveScript = {
    {"main-menu", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"open load game", kMain, kCMainMenu, kIdle, Op::Click, kMainLoadGame},
    {"load-game-saves", kLoad, kCLoadGameDialog, kIdle, Op::Screen, 0},
    {"choose the savegame", kLoad, kCLoadGameDialog, kIdle, Op::ChooseSave, 0},
};

constexpr int kSetup = static_cast<int>(kStateGameSetup);
constexpr int kLaunch = static_cast<int>(kStateGameLaunch);
constexpr int kBriefing = static_cast<int>(kStateBriefing);

const std::vector<Step> kSinglePlayerScript = {
    {"main-menu", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"single player", kMain, kCMainMenu, kIdle, Op::Click, kMainSinglePlayer},
    {"map-select", kSetup, kCGameSetupDialog, kModal, Op::Screen, 0},
    {"single maps tab", kSetup, kCGameSetupDialog, kModal, Op::Click, kMapSelectSingleTab},
    {"map-select-single", kSetup, kCGameSetupDialog, kModal, Op::Screen, 0},
    {"choose the map", kSetup, kCGameSetupDialog, kModal, Op::ChooseMap, 0},
    {"map-select-chosen", kSetup, kCGameSetupDialog, kModal, Op::Screen, 0},
    {"map selection: OK", kSetup, kCGameSetupDialog, kModal, Op::Click, kMapSelectOk},
    {"game-setup", kSetup, kCGameSetupDialog, kIdle, Op::Screen, 0},
    {"game setup: OK", kSetup, kCGameSetupDialog, kIdle, Op::Click, kSetupOk},
    {"game-launch", kLaunch, kCGameLaunchDialog, kIdle, Op::Screen, 0},
    {"the Romans", kLaunch, kCGameLaunchDialog, kIdle, Op::Click, kLaunchRaceRomans},
    {"game-launch-romans", kLaunch, kCGameLaunchDialog, kIdle, Op::Screen, 0},
    {"start", kLaunch, kCGameLaunchDialog, kIdle, Op::Click, kLaunchStart},
    {"briefing", kBriefing, kCBriefingDialog, kIdle, Op::Screen, 0},
    {"briefing: start", kBriefing, kCBriefingDialog, kIdle, Op::Click, kBriefingStart},
};

// The single-player dialogs' Cancel buttons (coverage round 2026-12-14):
// CMapSelectDialog +0x3ac (OnCancel 0x482c10: the dialog hands back the map
// it started with; the setup dialog it was opened by closes too, back to
// the main menu), CGameSetupDialog +0x2fc4 (OnCancel 0x4882e0: back to the
// main menu), CGameLaunchDialog +0x90c (OnCancel 0x48c550). The script ends
// after the last one (--exit-after-seconds ends the run).
constexpr std::uint32_t kMapSelectCancel = offsetof(game::CMapSelectDialog, cancel_button);
constexpr std::uint32_t kSetupCancel = offsetof(game::CGameSetupDialog, cancel_button);
constexpr std::uint32_t kLaunchCancel = offsetof(game::CGameLaunchDialog, cancel_button);

const std::vector<Step> kCancelsScript = {
    {"main-menu", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"single player", kMain, kCMainMenu, kIdle, Op::Click, kMainSinglePlayer},
    {"map-select", kSetup, kCGameSetupDialog, kModal, Op::Screen, 0},
    {"map selection: Cancel", kSetup, kCGameSetupDialog, kModal, Op::Click, kMapSelectCancel},
    {"main-menu-after-map-cancel", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"single player again", kMain, kCMainMenu, kIdle, Op::Click, kMainSinglePlayer},
    {"single maps tab", kSetup, kCGameSetupDialog, kModal, Op::Click, kMapSelectSingleTab},
    {"choose the map", kSetup, kCGameSetupDialog, kModal, Op::ChooseMap, 0},
    {"map-select-chosen", kSetup, kCGameSetupDialog, kModal, Op::Screen, 0},
    {"map selection: OK", kSetup, kCGameSetupDialog, kModal, Op::Click, kMapSelectOk},
    {"game-setup", kSetup, kCGameSetupDialog, kIdle, Op::Screen, 0},
    {"game setup: Cancel", kSetup, kCGameSetupDialog, kIdle, Op::Click, kSetupCancel},
    {"main-menu-after-setup-cancel", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"single player a third time", kMain, kCMainMenu, kIdle, Op::Click, kMainSinglePlayer},
    {"single maps tab again", kSetup, kCGameSetupDialog, kModal, Op::Click, kMapSelectSingleTab},
    {"choose the map again", kSetup, kCGameSetupDialog, kModal, Op::ChooseMap, 0},
    {"map selection: OK again", kSetup, kCGameSetupDialog, kModal, Op::Click, kMapSelectOk},
    {"game setup: OK", kSetup, kCGameSetupDialog, kIdle, Op::Click, kSetupOk},
    {"game-launch", kLaunch, kCGameLaunchDialog, kIdle, Op::Screen, 0},
    {"game launch: Cancel", kLaunch, kCGameLaunchDialog, kIdle, Op::Click, kLaunchCancel},
    {"after-launch-cancel", kAnyState, 0, kIdle, Op::Screen, 0},
};

// CGameSetupDialog members (game_setup_dialog_construct.cpp): the game name
// edit, the team setup dropdown, the team count up-down, the team list.
constexpr std::uint32_t kSetupNameEdit = offsetof(game::CGameSetupDialog, name_edit);
constexpr std::uint32_t kSetupTeamSetup = offsetof(game::CGameSetupDialog, team_setup_dropdown);
constexpr std::uint32_t kSetupTeamCount = offsetof(game::CGameSetupDialog, team_count_updown);
constexpr std::uint32_t kSetupTeamList = offsetof(game::CGameSetupDialog, team_list);
// CMapSelectDialog's player list (a CListView).
constexpr std::uint32_t kMapSelectPlayerList = offsetof(game::CMapSelectDialog, player_list);
// CUpDown's buttons, CDropdown's arrow button and drop list.
constexpr std::uint32_t kUpDownUp = offsetof(game::CUpDown, up);
constexpr std::uint32_t kUpDownDown = offsetof(game::CUpDown, down);
constexpr std::uint32_t kDropdownArrow = offsetof(game::CDropdown, arrow);
constexpr std::uint32_t kDropdownList = offsetof(game::CDropdown, list);

// single-player with real mouse clicks and keys instead of the button
// functions (CButton::OnLButtonDown / OnLButtonUp, the edit, list box,
// list view, up-down and dropdown handlers), in the menus; the game then
// runs (an --input-script can go on in it).
const std::vector<Step> kInputSinglePlayerScript = {
    {"main-menu", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"single player (mouse)", kMain, kCMainMenu, kIdle, Op::MouseClick, kMainSinglePlayer},
    {"map-select", kSetup, kCGameSetupDialog, kModal, Op::Screen, 0},
    {"tab key", kSetup, kCGameSetupDialog, kModal, Op::Keys, 0, 0, "tab shift+tab tab"},
    {"single maps tab (mouse)", kSetup, kCGameSetupDialog, kModal, Op::MouseClick, kMapSelectSingleTab},
    {"map-select-single", kSetup, kCGameSetupDialog, kModal, Op::Screen, 0},
    {"map list line 1 (mouse)", kSetup, kCGameSetupDialog, kModal, Op::ListBoxLine, kMapSelectList, 1},
    {"player list (mouse)", kSetup, kCGameSetupDialog, kModal, Op::ListViewLine, kMapSelectPlayerList, 0},
    {"choose the map", kSetup, kCGameSetupDialog, kModal, Op::ChooseMap, 0},
    {"map-select-chosen", kSetup, kCGameSetupDialog, kModal, Op::Screen, 0},
    {"map selection: OK (mouse)", kSetup, kCGameSetupDialog, kModal, Op::MouseClick, kMapSelectOk},
    {"game-setup", kSetup, kCGameSetupDialog, kIdle, Op::Screen, 0},
    {"name edit (mouse)", kSetup, kCGameSetupDialog, kIdle, Op::MouseClick, kSetupNameEdit},
    {"name edit keys", kSetup, kCGameSetupDialog, kIdle, Op::Keys, 0, 0, "end back home delete right left"},
    {"name edit typing", kSetup, kCGameSetupDialog, kIdle, Op::Type, 0, 0, "s3re \b!"},
    {"name edit tab", kSetup, kCGameSetupDialog, kIdle, Op::Keys, 0, 0, "tab"},
    {"team setup arrow (mouse)", kSetup, kCGameSetupDialog, kIdle, Op::MouseClick, kSetupTeamSetup, kDropdownArrow},
    {"game-setup-dropdown", kSetup, kCGameSetupDialog, kIdle, Op::Screen, 0},
    {"team setup line 2 (mouse)", kSetup, kCGameSetupDialog, kIdle, Op::ListBoxLine, kSetupTeamSetup + kDropdownList, 2},
    {"game-setup-teams", kSetup, kCGameSetupDialog, kIdle, Op::Screen, 0},
    {"team count up (mouse)", kSetup, kCGameSetupDialog, kIdle, Op::MouseClick, kSetupTeamCount, kUpDownUp},
    {"game-setup-teams-up", kSetup, kCGameSetupDialog, kIdle, Op::Screen, 0},
    {"team count down (mouse)", kSetup, kCGameSetupDialog, kIdle, Op::MouseClick, kSetupTeamCount, kUpDownDown},
    {"team setup arrow again (mouse)", kSetup, kCGameSetupDialog, kIdle, Op::MouseClick, kSetupTeamSetup, kDropdownArrow},
    {"team setup line 0 (mouse)", kSetup, kCGameSetupDialog, kIdle, Op::ListBoxLine, kSetupTeamSetup + kDropdownList, 0},
    {"team list (mouse)", kSetup, kCGameSetupDialog, kIdle, Op::ListViewLine, kSetupTeamList, 0},
    {"game-setup-after", kSetup, kCGameSetupDialog, kIdle, Op::Screen, 0},
    {"game setup: OK (mouse)", kSetup, kCGameSetupDialog, kIdle, Op::MouseClick, kSetupOk},
    {"game-launch", kLaunch, kCGameLaunchDialog, kIdle, Op::Screen, 0},
    {"the Romans (mouse)", kLaunch, kCGameLaunchDialog, kIdle, Op::MouseClick, kLaunchRaceRomans},
    {"game-launch-romans", kLaunch, kCGameLaunchDialog, kIdle, Op::Screen, 0},
    {"start (mouse)", kLaunch, kCGameLaunchDialog, kIdle, Op::MouseClick, kLaunchStart},
    {"briefing", kBriefing, kCBriefingDialog, kIdle, Op::Screen, 0},
    {"briefing: start (mouse)", kBriefing, kCBriefingDialog, kIdle, Op::MouseClick, kBriefingStart},
};

constexpr std::uint32_t kMapListBar = kMapSelectList + offsetof(game::ui::CListBox, scroll_bar);
constexpr std::uint32_t kMapListUp = kMapListBar + offsetof(game::CVScrollBar, buttons[0]);
constexpr std::uint32_t kMapListDown = kMapListBar + offsetof(game::CVScrollBar, buttons[1]);
constexpr std::uint32_t kSetupFixed = offsetof(game::CGameSetupDialog, fixed_setup_button);
constexpr std::uint32_t kSetupDuel = offsetof(game::CGameSetupDialog, duel_button);
constexpr std::uint32_t kSetupGoodsObjective = offsetof(game::CGameSetupDialog, goods_objective_button);
constexpr std::uint32_t kCampaignEndButton = offsetof(game::CCampaignEndDialog, close_button);
constexpr int kCampaignEnd = static_cast<int>(kStateCampaignEnd);
constexpr std::uint32_t kMissionCDCampaign = 3;  // the first campaign whose end shows the screen

const std::vector<Step> kLeftoversScript = {
    {"main-menu", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"single player", kMain, kCMainMenu, kIdle, Op::Click, kMainSinglePlayer},
    {"map-list", kSetup, kCGameSetupDialog, kModal, Op::Screen, 0},
    {"map list: down", kSetup, kCGameSetupDialog, kModal, Op::MouseClick, kMapListDown},
    {"map list: down again", kSetup, kCGameSetupDialog, kModal, Op::MouseClick, kMapListDown},
    {"map-list-down", kSetup, kCGameSetupDialog, kModal, Op::Screen, 0},
    {"map list: up", kSetup, kCGameSetupDialog, kModal, Op::MouseClick, kMapListUp},
    {"map-list-up", kSetup, kCGameSetupDialog, kModal, Op::Screen, 0},
    {"map list: page down", kSetup, kCGameSetupDialog, kModal, Op::MouseLow, kMapListBar},
    {"map-list-page-down", kSetup, kCGameSetupDialog, kModal, Op::Screen, 0},
    {"map list: line 2", kSetup, kCGameSetupDialog, kModal, Op::ListBoxLine, kMapSelectList, 2},
    {"map-list-line", kSetup, kCGameSetupDialog, kModal, Op::Screen, 0},
    {"map list: page up", kSetup, kCGameSetupDialog, kModal, Op::MouseHigh, kMapListBar},
    {"map-list-page-up", kSetup, kCGameSetupDialog, kModal, Op::Screen, 0},
    {"single maps tab", kSetup, kCGameSetupDialog, kModal, Op::Click, kMapSelectSingleTab},
    {"choose the map", kSetup, kCGameSetupDialog, kModal, Op::ChooseMap, 0},
    {"map selection: OK", kSetup, kCGameSetupDialog, kModal, Op::Click, kMapSelectOk},
    {"game-setup", kSetup, kCGameSetupDialog, kIdle, Op::Screen, 0},
    {"goods objective", kSetup, kCGameSetupDialog, kIdle, Op::Click, kSetupGoodsObjective},
    {"goods-objective-box", kSetup, 0, kBox, Op::Screen, 0},
    {"goods objective: OK", kSetup, 0, kBox, Op::BoxOk, 0},
    {"game-setup-goods", kSetup, kCGameSetupDialog, kIdle, Op::Screen, 0},
    {"duel", kSetup, kCGameSetupDialog, kIdle, Op::Click, kSetupDuel},
    {"game-setup-duel", kSetup, kCGameSetupDialog, kIdle, Op::Screen, 0},
    {"fixed setup", kSetup, kCGameSetupDialog, kIdle, Op::Click, kSetupFixed},
    {"game-setup-fixed", kSetup, kCGameSetupDialog, kIdle, Op::Screen, 0},
    {"game setup: Cancel", kSetup, kCGameSetupDialog, kIdle, Op::Click, kSetupCancel},
    {"campaign's end", kMain, kCMainMenu, kIdle, Op::CampaignEnd, kMissionCDCampaign},
    {"campaign-end", kCampaignEnd, kCCampaignEndDialog, kIdle, Op::Screen, 0},
    {"campaign's end: close", kCampaignEnd, kCCampaignEndDialog, kIdle, Op::MouseClick, kCampaignEndButton},
    {"main-menu-after-campaign", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"another campaign's end", kMain, kCMainMenu, kIdle, Op::CampaignEnd, kMissionCDCampaign + 2},
    {"campaign-end-asian", kCampaignEnd, kCCampaignEndDialog, kIdle, Op::Screen, 0},
    {"another campaign's end: close", kCampaignEnd, kCCampaignEndDialog, kIdle, Op::Click, kCampaignEndButton},
    {"open credits", kMain, kCMainMenu, kIdle, Op::Click, kMainCredits},
    {"credits: the music ends", kCredits, kCCreditsDialog, kIdle, Op::MusicEnds, 0},
    {"credits: close", kCredits, kCCreditsDialog, kIdle, Op::Click, kCreditsButton},
    {"main-menu-last", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"quit", kMain, kCMainMenu, kIdle, Op::Click, kMainQuit},
};

const std::vector<Step> kGameEndScript = {
    {"game-stats", kGameEndedStates, kCGameStatsDialog, kIdle, Op::Screen, 0},
    {"statistics: close", kGameEndedStates, kCGameStatsDialog, kIdle, Op::Click, kStatsButton},
    {"main-menu-after-game", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"quit", kMain, kCMainMenu, kIdle, Op::Click, kMainQuit},
};

std::vector<Step> Concat(const std::vector<Step>& a, const std::vector<Step>& b) {
    std::vector<Step> all(a);
    all.insert(all.end(), b.begin(), b.end());
    return all;
}

// After a campaign game: the statistics, then OnGameEnded's campaign path
// (a mission not won: the campaign dialog again).
const std::vector<Step> kCampaignEndSteps = {
    {"game-stats", kGameEndedStates, kCGameStatsDialog, kIdle, Op::Screen, 0},
    {"statistics: close", kGameEndedStates, kCGameStatsDialog, kIdle, Op::Click, kStatsButton},
    {"campaign-after-game", kCampaign, kCCampaignDialog, kIdle, Op::Screen, 0},
    {"campaign: back", kCampaign, kCCampaignDialog, kIdle, Op::Click, kCampaignBack},
    {"main-menu-after-game", kMain, kCMainMenu, kIdle, Op::Screen, 0},
    {"quit", kMain, kCMainMenu, kIdle, Op::Click, kMainQuit},
};

const std::vector<Step> kCampaignEndScript = Concat(kCampaignScript, kCampaignEndSteps);
const std::vector<Step> kTutorialEndScript = Concat(kTutorialScript, kGameEndScript);
const std::vector<Step> kSinglePlayerEndScript = Concat(kSinglePlayerScript, kGameEndScript);

struct ScriptState {
    bool initialized = false;
    const std::vector<Step>* steps = nullptr;
    std::string name;
    std::size_t next = 0;
    int frames = 0;
    std::uint32_t readySince = 0;
    std::uint32_t lastState = 0xffffffffu;
    std::string lastScreen;
    bool lastBox = false;
    std::uint32_t lastHeartbeat = 0;
};

ScriptState g_script;  // only touched by the menu thread

std::string EnvironmentText(const char* name) {
    char value[512] = {};
    const std::uint32_t length = LauncherOption(name, value, sizeof(value));
    return (length > 0 && length < sizeof(value)) ? std::string(value, length) : std::string();
}

// --- ShellExecuteExA (the online help) ---------------------------------------

#if defined(S3RE_PORTABLE)
void InterceptShellExecute() { portable::KeepDocumentsClosed(); }
#else
using ShellExecuteExFn = BOOL(WINAPI*)(SHELLEXECUTEINFOA* info);
ShellExecuteExFn g_trueShellExecuteEx = nullptr;

BOOL WINAPI ScriptShellExecuteEx(SHELLEXECUTEINFOA* info) {
    S3RE_LOG("menu-script: ShellExecuteExA(%s, %s, in %s) intercepted: fails with ERROR_FILE_NOT_FOUND",
             info != nullptr && info->lpVerb != nullptr ? info->lpVerb : "",
             info != nullptr && info->lpFile != nullptr ? info->lpFile : "",
             info != nullptr && info->lpDirectory != nullptr ? info->lpDirectory : "");
    SetLastError(ERROR_FILE_NOT_FOUND);
    return FALSE;
}

void InterceptShellExecute() {
    HMODULE shell = LoadLibraryA("shell32.dll");
    g_trueShellExecuteEx =
        shell != nullptr ? reinterpret_cast<ShellExecuteExFn>(GetProcAddress(shell, "ShellExecuteExA")) : nullptr;
    if (g_trueShellExecuteEx == nullptr) {
        S3RE_LOG("menu-script: ShellExecuteExA not found; not intercepted");
        return;
    }
    DetourTransactionBegin();
    DetourUpdateThread(GetCurrentThread());
    DetourAttach(reinterpret_cast<void**>(&g_trueShellExecuteEx), reinterpret_cast<void*>(&ScriptShellExecuteEx));
    const std::int32_t error = DetourTransactionCommit();
    S3RE_LOG("menu-script: ShellExecuteExA intercepted (detours: %ld)", error);
}
#endif

// --- the steps --------------------------------------------------------------

const std::vector<Step>* ScriptNamed(const std::string& name) {
    if (name == "menus") return &kMenusScript;
    if (name == "campaign") return &kCampaignScript;
    if (name == "tutorial") return &kTutorialScript;
    if (name == "mission") return &kMissionScript;
    if (name == "load-save") return &kLoadSaveScript;
    if (name == "game-end") return &kGameEndScript;
    if (name == "single-player") return &kSinglePlayerScript;
    if (name == "campaign-end") return &kCampaignEndScript;
    if (name == "tutorial-end") return &kTutorialEndScript;
    if (name == "single-player-end") return &kSinglePlayerEndScript;
    if (name == "input-single-player") return &kInputSinglePlayerScript;
    if (name == "cancels") return &kCancelsScript;
    if (name == "leftovers") return &kLeftoversScript;
    return nullptr;
}

bool StateMatches(int wanted, std::uint32_t state) {
    if (wanted == kAnyState) return true;
    if (wanted == kGameEndedStates) return state == kStateGameEnded || state == kStateGameEndedCampaign;
    return state == static_cast<std::uint32_t>(wanted);
}

void ChooseSave(game::CLoadGameDialog* dialog) {
    std::string wanted = EnvironmentText("S3RE_MENU_SAVE");
    if (wanted.empty()) {
        wanted = "slot 1.sav";
    }
    const auto* names = dialog->names.Plain();
    const auto* entries = static_cast<const msvc6::String*>(names->data);
    int index = -1;
    for (std::uint32_t i = 0; i < names->length; ++i) {
        const std::string name = TextOf(entries[i]);
        S3RE_LOG("menu-script: savegame list entry %u: '%s'", i, name.c_str());
        if (index < 0 && system_c::CompareIgnoringCase(name.c_str(), wanted.c_str()) == 0) {
            index = static_cast<int>(i);
        }
    }
    if (index < 0) {
        S3RE_LOG("menu-script: savegame '%s' is not in the list; stopped", wanted.c_str());
        return;
    }
    S3RE_LOG("menu-script: choosing entry %d ('%s')", index, wanted.c_str());
    dialog->OnEntryChosen(0, index);
    S3RE_LOG("menu-script: the choice returned");
}

// The map selection running as a modal dialog over the current screen, or null.
game::CMapSelectDialog* ModalMapSelect(const game::menus::CDrawThread* thread) {
    if (thread->modal_depth == 0) {
        return nullptr;
    }
    return ModalDialog<game::CMapSelectDialog>(thread->current_screen, "CMapSelectDialog");
}

// The map S3RE_MENU_MAP (default "Beginner I"; compared without case, and
// without the extension) in the map selection's list.
void ChooseMap(game::CMapSelectDialog* dialog) {
    std::string wanted = EnvironmentText("S3RE_MENU_MAP");
    if (wanted.empty()) {
        wanted = "Beginner I";
    }
    const auto* names = dialog->file_names.Plain();
    const auto* entries = static_cast<const msvc6::String*>(names->data);
    int index = -1;
    for (std::uint32_t i = 0; i < names->length; ++i) {
        std::string name = TextOf(entries[i]);
        S3RE_LOG("menu-script: map list entry %u: '%s'", i, name.c_str());
        const std::size_t dot = name.rfind('.');
        const std::string stem = dot == std::string::npos ? name : name.substr(0, dot);
        if (index < 0 && (system_c::CompareIgnoringCase(name.c_str(), wanted.c_str()) == 0 || system_c::CompareIgnoringCase(stem.c_str(), wanted.c_str()) == 0)) {
            index = static_cast<int>(i);
        }
    }
    if (index < 0) {
        S3RE_LOG("menu-script: map '%s' is not in the list; stopped", wanted.c_str());
        return;
    }
    S3RE_LOG("menu-script: choosing map %d ('%s')", index, wanted.c_str());
    dialog->map_list.SetSelection(static_cast<std::uint32_t>(index), 1);
    dialog->OnMapSelected(0, static_cast<std::uint32_t>(index));
    S3RE_LOG("menu-script: the map choice returned");
}

// --- real input ------------------------------------------------------------

void MouseClickControl(std::uintptr_t control, bool right) {
    const PixelRect r = ControlRect(control);
    const int x = (r.left + r.right) / 2;
    const int y = (r.top + r.bottom) / 2;
    S3RE_LOG("menu-script: %s click at %d,%d (rect %d,%d,%d,%d)", right ? "right" : "left", x, y, r.left, r.top,
             r.right, r.bottom);
    InjectClick(x, y, right);
}

// A left click a quarter of the control's height from its top or bottom.
void MouseClickPart(std::uintptr_t control, bool low) {
    const PixelRect r = ControlRect(control);
    const int x = (r.left + r.right) / 2;
    const int quarter = (r.bottom - r.top) / 4;
    const int y = low ? r.bottom - quarter : r.top + quarter;
    S3RE_LOG("menu-script: left click at %d,%d (rect %d,%d,%d,%d)", x, y, r.left, r.top, r.right, r.bottom);
    InjectClick(x, y, false);
}

void ClickListBoxLine(std::uintptr_t listBox, std::uint32_t line) {
    int x = 0;
    int y = 0;
    ListBoxLineCenter(listBox, line, &x, &y);
    S3RE_LOG("menu-script: list box line %u at %d,%d", line, x, y);
    InjectClick(x, y, false);
}

// A left, then a right click on the first column of a CListView's line (the
// middle of the list when it has no such line).
void ClickListViewLine(std::uintptr_t view, std::uint32_t line) {
    int x = 0;
    int y = 0;
    if (!ListViewCellCenter(view, line, 0, &x, &y)) {
        const PixelRect r = ControlRect(view);
        x = (r.left + r.right) / 2;
        y = (r.top + r.bottom) / 2;
        S3RE_LOG("menu-script: list view has no line %u; its middle %d,%d", line, x, y);
    } else {
        S3RE_LOG("menu-script: list view line %u at %d,%d", line, x, y);
    }
    InjectClick(x, y, false);
    InjectClick(x, y, true);
}

// Keys by name, separated by spaces (as in an --input-script).
void PressKeys(const char* text) {
    std::string all(text);
    all += ' ';
    std::string word;
    for (char c : all) {
        if (c != ' ') {
            word += c;
            continue;
        }
        if (word.empty()) continue;
        unsigned modifier = 0;
        std::string name = word;
        if (name.rfind("shift+", 0) == 0) {
            modifier = kShiftKey;
            name = name.substr(6);
        } else if (name.rfind("ctrl+", 0) == 0) {
            modifier = kControlKey;
            name = name.substr(5);
        }
        struct Named {
            const char* name;
            unsigned vk;
        };
        static const Named kNames[] = {{"end", kEndKey},     {"home", kHomeKey},   {"left", kLeftKey},
                                       {"right", kRightKey}, {"back", kBackspaceKey},   {"delete", kDeleteKey},
                                       {"tab", kTabKey},     {"up", kUpKey},       {"down", kDownKey}};
        unsigned vk = 0;
        for (const Named& n : kNames) {
            if (name == n.name) vk = n.vk;
        }
        if (vk == 0 && name.size() == 1) vk = static_cast<unsigned char>(name[0]);
        if (vk == 0) {
            S3RE_LOG("menu-script: unknown key '%s'", word.c_str());
        } else {
            if (modifier != 0) InjectKey(modifier, true);
            InjectKey(vk, true);
            InjectKey(vk, false);
            if (modifier != 0) InjectKey(modifier, false);
        }
        word.clear();
    }
}

// WM_CHAR for each character of `text` (a '\b' in it is a backspace).
void TypeText(const char* text) {
    for (const char* p = text; *p != 0; ++p) {
        InjectChar(static_cast<unsigned char>(*p));
    }
}

// The campaign dialog of mission S3RE_MENU_MISSION (g_campaignMission
// numbering, 1..72): the menu thread's mission index +0x144 = N - 1 and
// SetActualScreen(16, 0), as the menus do when a campaign goes on with its
// next mission (0x495426); the new CCampaignDialog takes the index.
void ChooseMission(game::menus::CDrawThread* thread) {
    const std::string text = EnvironmentText("S3RE_MENU_MISSION");
    const unsigned long mission = std::strtoul(text.c_str(), nullptr, 10);
    if (mission < 1 || mission > kLastCampaignMission) {
        S3RE_LOG("menu-script: no mission (S3RE_MENU_MISSION '%s'); the dialog stays", text.c_str());
        return;
    }
    thread->unk144 = static_cast<std::int32_t>(mission - 1);
    thread->SetActualScreen(kStateCampaign, nullptr);
    S3RE_LOG("menu-script: mission %lu: campaign dialog of index %lu (menu state %u)", mission, mission - 1,
             thread->menuState);
}

// The screen after the last mission of a campaign (0..8, eight missions
// each), as OnGameEnded shows it: the mission index already at the next one.
void ShowCampaignEnd(game::menus::CDrawThread* thread, std::uint32_t campaign) {
    constexpr std::int32_t kMissionsPerCampaign = 8;
    thread->unk144 = static_cast<std::int32_t>(campaign + 1) * kMissionsPerCampaign;
    thread->SetActualScreen(kStateCampaignEnd, nullptr);
    S3RE_LOG("menu-script: the end of campaign %u (menu state %u)", campaign, thread->menuState);
}

// The CD player's MM_MCINOTIFY (a track ended) to the game window.
void EndMusic() {
    constexpr unsigned kMciNotifyMessage = 0x3b9;
    constexpr std::uintptr_t kNotifySuccessful = 1;
    constexpr std::intptr_t kDevice = 1;
    S3RE_LOG("menu-script: MM_MCINOTIFY %s",
             InjectMessage(kMciNotifyMessage, kNotifySuccessful, kDevice) ? "delivered" : "not delivered");
}

void Act(game::menus::CDrawThread* thread, const Step& step) {
    // The dialog the step is for: the map selection run over the current screen, or that.
    void* const screen = step.wait == Wait::Modal ? static_cast<void*>(ModalMapSelect(thread))
                                                  : static_cast<void*>(thread->current_screen);
    const auto control = reinterpret_cast<std::uintptr_t>(screen) + step.arg;
    switch (step.op) {
    case Op::Screen:
        LogMenuScreen(thread, step.label);
        break;
    case Op::Click:
        Click(ControlAt<game::CButton>(screen, step.arg));
        S3RE_LOG("menu-script: the click returned (menu state %u)", thread->menuState);
        break;
    case Op::BoxOk: {
        if (game::ui::CTextButton* const ok = thread->message_box->ok_button; ok != nullptr) {
            Click(ok);
        } else {
            S3RE_LOG("menu-script: the message box has no OK button");
        }
        break;
    }
    case Op::ChooseSave:
        ChooseSave(static_cast<game::CLoadGameDialog*>(screen));
        break;
    case Op::ChooseMap:
        ChooseMap(static_cast<game::CMapSelectDialog*>(screen));
        break;
    case Op::ChooseMission:
        ChooseMission(thread);
        break;
    case Op::CampaignEnd:
        ShowCampaignEnd(thread, step.arg);
        break;
    case Op::MusicEnds:
        EndMusic();
        break;
    case Op::MouseLow:
    case Op::MouseHigh:
        MouseClickPart(control, step.op == Op::MouseLow);
        break;
    case Op::MouseClick:
    case Op::MouseRight:
        if (step.arg2 != 0) {
            // A member of a member (an up-down's button, a dropdown's arrow).
            MouseClickControl(control + step.arg2, step.op == Op::MouseRight);
        } else {
            MouseClickControl(control, step.op == Op::MouseRight);
        }
        break;
    case Op::ListBoxLine:
        ClickListBoxLine(control, step.arg2);
        break;
    case Op::ListViewLine:
        ClickListViewLine(control, step.arg2);
        break;
    case Op::Keys:
        PressKeys(step.text);
        break;
    case Op::Type:
        TypeText(step.text);
        break;
    }
}

void Initialize(ScriptState& s) {
    s.initialized = true;
    s.name = EnvironmentText("S3RE_MENU_SCRIPT");
    if (s.name.empty()) {
        return;
    }
    s.steps = ScriptNamed(s.name);
    if (s.steps == nullptr) {
        S3RE_LOG("menu-script: unknown script '%s'", s.name.c_str());
        return;
    }
    S3RE_LOG("menu-script: script '%s', %u steps", s.name.c_str(), static_cast<unsigned>(s.steps->size()));
    InterceptShellExecute();
#if !defined(S3RE_PORTABLE)
    const int right = GetSystemMetrics(SM_XVIRTUALSCREEN) + GetSystemMetrics(SM_CXVIRTUALSCREEN) - 1;
    const int bottom = GetSystemMetrics(SM_YVIRTUALSCREEN) + GetSystemMetrics(SM_CYVIRTUALSCREEN) - 1;
    SetCursorPos(right, bottom);
    S3RE_LOG("menu-script: mouse cursor put at %d,%d", right, bottom);
#endif
    s.lastHeartbeat = TickClock();
}

}  // namespace

void DriveMenuScript(game::menus::CDrawThread* thread) {
    ScriptState& s = g_script;
    if (!s.initialized) {
        Initialize(s);
    }
    if (s.steps == nullptr || s.next >= s.steps->size()) {
        return;
    }
    const bool box = thread->unk134 != 0 && thread->message_box != 0;
    const std::string screen = ClassNameOf(thread->current_screen);
    if (thread->menuState != s.lastState || screen != s.lastScreen || box != s.lastBox) {
        S3RE_LOG("menu-script: menu state %u, screen %s%s", thread->menuState, screen.c_str(),
                 box ? ", a message box" : "");
        if (box && !s.lastBox) {
            S3RE_LOG("menu-script: message box text '%s'", MessageBoxText(thread->message_box).c_str());
        }
        s.lastState = thread->menuState;
        s.lastScreen = screen;
        s.lastBox = box;
        s.frames = 0;
    }
    const Step& step = (*s.steps)[s.next];
    const std::uint32_t now = TickClock();
    if (now - s.lastHeartbeat >= kHeartbeatMs) {
        s.lastHeartbeat = now;
        S3RE_LOG("menu-script: heartbeat: step %u '%s' waits (menu state %u, screen %s%s, modal %d)",
                 static_cast<unsigned>(s.next), step.label, thread->menuState, screen.c_str(),
                 box ? ", a message box" : "", thread->modal_depth);
    }
    if (thread->menuState == kStateVideo && !StateMatches(step.state, kStateVideo)) {
        if (++s.frames == 2 * kSettleFrames) {
            S3RE_LOG("menu-script: skipping the video (as a key press does)");
            thread->OnVideoFinished();
        }
        return;
    }
    const bool idle = !box && thread->modal_depth == 0 && thread->current_screen != 0;
    const bool ready = StateMatches(step.state, thread->menuState) && (step.screen == nullptr || step.screen == screen) &&
                       (step.wait == Wait::Box    ? box
                        : step.wait == Wait::Modal ? !box && ModalMapSelect(thread) != 0
                                                   : idle);
    if (!ready) {
        s.frames = 0;
        return;
    }
    if (s.frames++ == 0) {
        s.readySince = now;
    }
    if (s.frames < kSettleFrames || now - s.readySince < kSettleMs) {
        return;
    }
    s.frames = 0;
    ++s.next;  // before acting: a click can run a nested message loop (a message box)
    S3RE_LOG("menu-script: step %u '%s' (menu state %u)", static_cast<unsigned>(s.next - 1), step.label,
             thread->menuState);
    Act(thread, step);
    if (s.next == s.steps->size()) {
        S3RE_LOG("menu-script: script '%s' done", s.name.c_str());
    }
}

#if S3RE_WITH_TESTS
// The class names in the RTTI of S3.EXE's own vtables (an object's word at
// its element); a modal dialog found from its captured element.
S3RE_TEST(DialogClass_NamesFromRtti) {
    static msvc6::ObjectBytes<game::CGameSetupDialog> screen;
    static msvc6::ObjectBytes<game::CMapSelectDialog> modal;
    game::ui::CScreenElement* const element = &game::ui::CompleteElement(*modal);
    S3RE_EXPECT(ClassNameOf(static_cast<const game::ui::CScreenElement*>(nullptr)).empty());
    const std::pair<std::uint32_t, const char*> classes[] = {
        {game::vtables::kCMainMenu_element, kCMainMenu},
        {game::vtables::kCGameSetupDialog_element, kCGameSetupDialog},
        {game::vtables::kCLobbyDialog_element, "CLobbyDialog"},
        {game::vtables::kCDialog_element, "CDialog"},
        {game::vtables::kCMapSelectDialog_element, "CMapSelectDialog"},
    };
    for (const auto& [vtable, name] : classes) {
        msvc6::StoreVtableWord(element, vtable);
        S3RE_EXPECT(ClassNameOf(element) == name);
    }
    screen->captured = nullptr;
    S3RE_EXPECT(ModalDialog<game::CMapSelectDialog>(screen.get(), "CMapSelectDialog") == nullptr);
    screen->captured = element;
    S3RE_EXPECT(ModalDialog<game::CMapSelectDialog>(screen.get(), "CMapSelectDialog") == modal.get());
    S3RE_EXPECT(ModalDialog<game::CMapSelectDialog>(screen.get(), "CMainMenu") == nullptr);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::tooling
