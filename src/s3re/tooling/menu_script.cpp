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
// +0x104) and a screen (the current screen's vtable), with no message box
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
//   game-end   for a game started with `-map` and --give-up-at: when the
//              game is over the menus open with the statistics
//              (CGameStatsDialog, state 14 or 15): screen, its button +0x6c4
//              (result 2 -> OnGameEnded), then the main menu: screen, quit.
// Before the first step the mouse cursor is put in the bottom right corner
// of the screen (SetCursorPos), away from the window, so no button is
// highlighted under it.

#include "tooling/menu_script.h"

#include "game/ui/menus_layout.h"
#include "game/vtables.h"
#include "log.h"
#include "msvc6/string.h"
#include "tooling/screen_hash.h"
#include "watcom/vector_base.h"

#include <windows.h>
#include <shellapi.h>
#include <detours.h>

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::tooling {

namespace {

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);

constexpr std::uintptr_t kButtonClick = 0x0041a9b0;     // CButton::Click
constexpr std::uintptr_t kVideoFinished = 0x00497c40;   // Menus::CDrawThread::OnVideoFinished
constexpr std::uintptr_t kOnEntryChosen = 0x0047a860;   // CLoadGameDialog::OnEntryChosen(sender, index)

constexpr std::uint32_t kStateMainMenu = 0;
constexpr std::uint32_t kStateVideo = 10;
constexpr std::uint32_t kStateGameEnded = 14;
constexpr std::uint32_t kStateGameEndedCampaign = 15;
constexpr std::uint32_t kStateCampaign = 16;
constexpr std::uint32_t kStateNationSelect = 17;
constexpr std::uint32_t kStateLoadGame = 18;
constexpr std::uint32_t kStateCredits = 19;
constexpr int kAnyState = -1;
constexpr int kGameEndedStates = -2;  // 14 or 15

// The main menu's buttons (CMainMenu 0x474010).
constexpr std::uint32_t kMainTutorial = 0xc8;
constexpr std::uint32_t kMainCampaign = 0x15c;
constexpr std::uint32_t kMainOption = 0x318;
constexpr std::uint32_t kMainHelp = 0x568;
constexpr std::uint32_t kMainCredits = 0x690;
constexpr std::uint32_t kMainQuit = 0x724;
constexpr std::uint32_t kMainLoadGame = 0x7b8;
// CLoadGameDialog 0x47a320.
constexpr std::uint32_t kLoadNames = 0xc8;          // WCValOrderedVector<String>: the savegame names
constexpr std::uint32_t kLoadBack = 0x6dc;          // result 1
constexpr std::uint32_t kLoadSavesTab = 0x7b4;
constexpr std::uint32_t kLoadCampaignsTab = 0x848;
// CNationSelectDialog 0x476f10, mode 0: +0xc4 result 14 (the Romans).
constexpr std::uint32_t kNationRomans = 0xc4;
// CCampaignDialog 0x478b90.
constexpr std::uint32_t kCampaignStart = 0x9a4;     // OnStartMission
constexpr std::uint32_t kCampaignBack = 0xa38;      // result 1
// CCreditsDialog 0x4923d0: one button over the whole screen, result 1.
constexpr std::uint32_t kCreditsButton = 0x134;
// CGameStatsDialog 0x491820: one button over the whole screen, result 2.
constexpr std::uint32_t kStatsButton = 0x6c4;
// CMessageBox 0x4927e0: the OK button (a pointer; its functor OnOk 0x492d40),
// the text (a CStaticText*, whose std::string is at +0x28).
constexpr std::uint32_t kBoxOkButton = 0xc8;
constexpr std::uint32_t kBoxText = 0xc4;
constexpr std::uint32_t kStaticTextString = 0x28;

// The main menu's single player button (result 6: CGameSetupDialog).
constexpr std::uint32_t kMainSinglePlayer = 0x3ac;
// The map selection CGameSetupDialog opens by itself (OnChooseMap 0x4878b0 ->
// RunModalDialog 0x496cd0, which pushes the dialog's element on the current
// screen's group (+0x38) as its captured child (+0x30)); CMapSelectDialog
// 0x47fea0: its element at +0x269c, the "Single" maps tab +0x15c, OK +0x440,
// the list's names (WCValOrderedVector<String>) +0x257c.
constexpr std::uint32_t kScreenModalGroup = 0x38;
constexpr std::uint32_t kGroupCaptured = 0x30;
constexpr std::uint32_t kMapSelectElement = 0x269c;
constexpr std::uint32_t kMapSelectSingleTab = 0x15c;
constexpr std::uint32_t kMapSelectOk = 0x440;
constexpr std::uint32_t kMapSelectNames = 0x257c;
constexpr std::uintptr_t kOnMapSelected = 0x004833a0;  // CMapSelectDialog::OnMapSelected(a, index)
// The map list (CListBox +0x4d8): a click sets its selection, then calls the
// functor; OnOk 0x482c30 needs the selection.
constexpr std::uint32_t kMapSelectList = 0x4d8;
constexpr std::uintptr_t kListBoxSetSelection = 0x0041f3b0;  // CListBox::SetSelection(index, ensureVisible)
// CGameSetupDialog 0x484410: OK +0x3058 (result 2: CGameLaunchDialog).
constexpr std::uint32_t kSetupOk = 0x3058;
// CGameLaunchDialog 0x48b8d0: the race buttons (+0x70c the Romans; their
// functor OnRaceButton 0x48ddf0), the start button +0xa34 (OnStartGame).
constexpr std::uint32_t kLaunchRaceRomans = 0x70c;
constexpr std::uint32_t kLaunchStart = 0xa34;
// CBriefingDialog 0x479de0: the start button +0x974 (result 2).
constexpr std::uint32_t kBriefingStart = 0x974;
constexpr std::uint32_t kStateGameSetup = 9;
constexpr std::uint32_t kStateGameLaunch = 3;
constexpr std::uint32_t kStateBriefing = 21;

// A step acts once its screen has been there for kSettleFrames frames and
// kSettleMs milliseconds (the menus update about twice a second when idle,
// much faster while something moves).
constexpr int kSettleFrames = 3;
constexpr DWORD kSettleMs = 1500;
constexpr DWORD kHeartbeatMs = 10000;

enum class Op {
    Screen,      // log the screen hash (the step's label)
    Click,       // CButton::Click on the current screen + arg (the modal dialog + arg for Wait::Modal)
    BoxOk,       // Click on the message box's OK button
    ChooseSave,  // OnEntryChosen for the savegame S3RE_MENU_SAVE
    ChooseMap,   // the map selection's OnMapSelected for the map S3RE_MENU_MAP
};

enum class Wait {
    Idle,   // no message box, no modal dialog
    Box,    // a message box is shown
    Modal,  // the map selection runs as a modal dialog (CGameSetupDialog opens it)
};

struct Step {
    const char* label;
    int state;              // the menu state to wait for (kAnyState, kGameEndedStates)
    std::uint32_t vtable;   // the current screen's vtable (0: any)
    Wait wait;
    Op op;
    std::uint32_t arg;
};

constexpr Wait kIdle = Wait::Idle;
constexpr Wait kBox = Wait::Box;
constexpr Wait kModal = Wait::Modal;

using game::vtables::kCBriefingDialog;
using game::vtables::kCCampaignDialog;
using game::vtables::kCGameLaunchDialog;
using game::vtables::kCGameSetupDialog;
using game::vtables::kCMapSelectDialog_element;
using game::vtables::kCCreditsDialog;
using game::vtables::kCGameStatsDialog;
using game::vtables::kCLoadGameDialog;
using game::vtables::kCMainMenu;
using game::vtables::kCNationSelectDialog;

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
    DWORD readySince = 0;
    std::uint32_t lastState = 0xffffffffu;
    std::uint32_t lastScreen = 0xffffffffu;
    bool lastBox = false;
    DWORD lastHeartbeat = 0;
};

ScriptState g_script;  // only touched by the menu thread

std::string EnvironmentText(const char* name) {
    char value[512] = {};
    const DWORD length = GetEnvironmentVariableA(name, value, sizeof(value));
    return (length > 0 && length < sizeof(value)) ? std::string(value, length) : std::string();
}

std::uint32_t At(std::uintptr_t address) {
    return *reinterpret_cast<const std::uint32_t*>(address);
}

void Click(std::uintptr_t button) {
    reinterpret_cast<Thiscall0>(kButtonClick)(button, nullptr);
}

std::string StringText(const msvc6::String* s) {
    return (s != nullptr && s->ptr != nullptr) ? std::string(s->ptr, s->len) : std::string();
}

// --- ShellExecuteExA (the online help) ---------------------------------------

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
    const LONG error = DetourTransactionCommit();
    S3RE_LOG("menu-script: ShellExecuteExA intercepted (detours: %ld)", error);
}

// --- the steps --------------------------------------------------------------

const std::vector<Step>* ScriptNamed(const std::string& name) {
    if (name == "menus") return &kMenusScript;
    if (name == "campaign") return &kCampaignScript;
    if (name == "tutorial") return &kTutorialScript;
    if (name == "load-save") return &kLoadSaveScript;
    if (name == "game-end") return &kGameEndScript;
    if (name == "single-player") return &kSinglePlayerScript;
    if (name == "campaign-end") return &kCampaignEndScript;
    if (name == "tutorial-end") return &kTutorialEndScript;
    if (name == "single-player-end") return &kSinglePlayerEndScript;
    return nullptr;
}

bool StateMatches(int wanted, std::uint32_t state) {
    if (wanted == kAnyState) return true;
    if (wanted == kGameEndedStates) return state == kStateGameEnded || state == kStateGameEndedCampaign;
    return state == static_cast<std::uint32_t>(wanted);
}

void ChooseSave(std::uintptr_t dialog) {
    std::string wanted = EnvironmentText("S3RE_MENU_SAVE");
    if (wanted.empty()) {
        wanted = "slot 1.sav";
    }
    const auto* names = reinterpret_cast<const watcom::VectorBase*>(dialog + kLoadNames);
    const auto* entries = reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(names->data));
    int index = -1;
    for (std::uint32_t i = 0; i < names->length; ++i) {
        const std::string name = StringText(&entries[i]);
        S3RE_LOG("menu-script: savegame list entry %u: '%s'", i, name.c_str());
        if (index < 0 && _stricmp(name.c_str(), wanted.c_str()) == 0) {
            index = static_cast<int>(i);
        }
    }
    if (index < 0) {
        S3RE_LOG("menu-script: savegame '%s' is not in the list; stopped", wanted.c_str());
        return;
    }
    S3RE_LOG("menu-script: choosing entry %d ('%s')", index, wanted.c_str());
    reinterpret_cast<Thiscall2>(kOnEntryChosen)(dialog, nullptr, 0, static_cast<std::uint32_t>(index));
    S3RE_LOG("menu-script: the choice returned");
}

// The map selection running as a modal dialog over the current screen, or 0.
std::uintptr_t ModalMapSelect(const game::menus::CDrawThread* thread) {
    if (thread->current_screen == 0 || thread->modal_depth == 0) {
        return 0;
    }
    const std::uint32_t captured = At(thread->current_screen + kScreenModalGroup + kGroupCaptured);
    if (captured == 0 || At(captured) != kCMapSelectDialog_element) {
        return 0;
    }
    return captured - kMapSelectElement;
}

// The map S3RE_MENU_MAP (default "Beginner I"; compared without case, and
// without the extension) in the map selection's list.
void ChooseMap(std::uintptr_t dialog) {
    std::string wanted = EnvironmentText("S3RE_MENU_MAP");
    if (wanted.empty()) {
        wanted = "Beginner I";
    }
    const auto* names = reinterpret_cast<const watcom::VectorBase*>(dialog + kMapSelectNames);
    const auto* entries = reinterpret_cast<const msvc6::String*>(static_cast<std::uintptr_t>(names->data));
    int index = -1;
    for (std::uint32_t i = 0; i < names->length; ++i) {
        std::string name = StringText(&entries[i]);
        S3RE_LOG("menu-script: map list entry %u: '%s'", i, name.c_str());
        const std::size_t dot = name.rfind('.');
        const std::string stem = dot == std::string::npos ? name : name.substr(0, dot);
        if (index < 0 && (_stricmp(name.c_str(), wanted.c_str()) == 0 || _stricmp(stem.c_str(), wanted.c_str()) == 0)) {
            index = static_cast<int>(i);
        }
    }
    if (index < 0) {
        S3RE_LOG("menu-script: map '%s' is not in the list; stopped", wanted.c_str());
        return;
    }
    S3RE_LOG("menu-script: choosing map %d ('%s')", index, wanted.c_str());
    reinterpret_cast<Thiscall2>(kListBoxSetSelection)(dialog + kMapSelectList, nullptr,
                                                      static_cast<std::uint32_t>(index), 1u);
    reinterpret_cast<Thiscall2>(kOnMapSelected)(dialog, nullptr, 0, static_cast<std::uint32_t>(index));
    S3RE_LOG("menu-script: the map choice returned");
}

void Act(game::menus::CDrawThread* thread, const Step& step) {
    const std::uintptr_t screen = step.wait == Wait::Modal ? ModalMapSelect(thread) : thread->current_screen;
    switch (step.op) {
    case Op::Screen:
        LogMenuScreen(thread, step.label);
        break;
    case Op::Click:
        Click(screen + step.arg);
        S3RE_LOG("menu-script: the click returned (menu state %u)", thread->menuState);
        break;
    case Op::BoxOk: {
        const std::uint32_t ok = At(thread->message_box + kBoxOkButton);
        if (ok != 0) {
            Click(ok);
        } else {
            S3RE_LOG("menu-script: the message box has no OK button");
        }
        break;
    }
    case Op::ChooseSave:
        ChooseSave(screen);
        break;
    case Op::ChooseMap:
        ChooseMap(screen);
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
    const int right = GetSystemMetrics(SM_XVIRTUALSCREEN) + GetSystemMetrics(SM_CXVIRTUALSCREEN) - 1;
    const int bottom = GetSystemMetrics(SM_YVIRTUALSCREEN) + GetSystemMetrics(SM_CYVIRTUALSCREEN) - 1;
    SetCursorPos(right, bottom);
    S3RE_LOG("menu-script: mouse cursor put at %d,%d", right, bottom);
    s.lastHeartbeat = GetTickCount();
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
    const std::uint32_t screenVtable = thread->current_screen != 0 ? At(thread->current_screen) : 0;
    if (thread->menuState != s.lastState || screenVtable != s.lastScreen || box != s.lastBox) {
        S3RE_LOG("menu-script: menu state %u, screen vtable 0x%x%s", thread->menuState, screenVtable,
                 box ? ", a message box" : "");
        if (box && !s.lastBox) {
            const std::uint32_t text = At(thread->message_box + kBoxText);
            S3RE_LOG("menu-script: message box text '%s'",
                     text != 0 ? StringText(reinterpret_cast<const msvc6::String*>(
                                     static_cast<std::uintptr_t>(text + kStaticTextString)))
                                     .c_str()
                               : "");
        }
        s.lastState = thread->menuState;
        s.lastScreen = screenVtable;
        s.lastBox = box;
        s.frames = 0;
    }
    const Step& step = (*s.steps)[s.next];
    const DWORD now = GetTickCount();
    if (now - s.lastHeartbeat >= kHeartbeatMs) {
        s.lastHeartbeat = now;
        S3RE_LOG("menu-script: heartbeat: step %u '%s' waits (menu state %u, screen 0x%x%s, modal %d)",
                 static_cast<unsigned>(s.next), step.label, thread->menuState, screenVtable,
                 box ? ", a message box" : "", thread->modal_depth);
    }
    if (thread->menuState == kStateVideo && !StateMatches(step.state, kStateVideo)) {
        if (++s.frames == 2 * kSettleFrames) {
            S3RE_LOG("menu-script: skipping the video (as a key press does)");
            reinterpret_cast<Thiscall0>(kVideoFinished)(reinterpret_cast<std::uintptr_t>(thread), nullptr);
        }
        return;
    }
    const bool idle = !box && thread->modal_depth == 0 && thread->current_screen != 0;
    const bool ready = StateMatches(step.state, thread->menuState) && (step.vtable == 0 || step.vtable == screenVtable) &&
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

}  // namespace s3re::tooling
