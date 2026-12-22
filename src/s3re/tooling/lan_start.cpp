// LAN game tooling (step 5 of docs/lobby_server_plan.md): drives the menus of
// two game instances on one machine into a DirectPlay TCP/IP LAN game, for
// the multiplayer determinism check (tools/check_multiplayer.py).
//
// Tooling, not a reimplementation: runs in original mode too and only calls
// the game's own handlers through their addresses (as lobby_start.cpp).
//
// --lan-host NAME / --lan-join NAME [--lan-address A] (S3RE_LAN_ROLE = host
// | join, S3RE_LAN_NAME, S3RE_LAN_ADDRESS, default 127.0.0.1), from the menu
// thread's per-frame Update (hook in savegame_start.cpp), each step after
// kSettleFrames idle frames:
//   0. a video (menu state 10) is skipped (OnVideoFinished 0x497c40);
//   1. main menu (state 0): Click on the LAN button (CMainMenu +0x440, its
//      functor CMainMenu::OnLanButton 0x475e70: DirectPlay check, serial
//      check, PostCommand(7) -> a new CConnectionDialog);
//   2. connection dialog (vtable 0x657f2c): once the provider list (shared
//      data +0x18, CConnectionShortcut 0x40 bytes each, filled by the menu
//      net thread) has entries, the one whose service provider
//      (GetServiceProvider 0x5bac80) is DPSPGUID_TCPIP (0x65b4f8) is chosen
//      as a click on the list does: CListBox::SetSelection 0x41f3b0 (index,
//      1) on +0x144 and CConnectionDialog::OnProviderSelected 0x47db90
//      (list, index); then the player name edit (+0x150) = NAME and the
//      address edit (+0x154) = the address (join) or "" (host);
//   3. host: Click on "New Game" (+0x138, OnNewGame 0x47efd0: opens the
//      connection, PostCommand(12) -> the game setup dialog), then in the
//      game setup dialog (vtable 0x6580b0), which opens the map selection
//      (CMapSelectDialog, modal) by itself: there the random map's seed
//      edit = kRandomMapSeed and Click on its OK (the default random map,
//      size 384); then Click on the setup's OK (+0x3058, OnOk
//      0x488300) -> session creation and the
//      waiting room (CGameLaunchDialog, vtable 0x6581b0);
//      join: Click on "Search for games" (+0x134, OnSearchGames 0x47df70:
//      RequestOpenConnection with the address); when the session list
//      (shared data +0x34) has entries: SetSelection(0) on the game list
//      (+0x148), OnGameSelected 0x47ecc0 (list, 0); once the shared data
//      is no longer busy (the selection asks the net thread for the
//      session's details; OnJoinGame shows "busy" 0x900b3 meanwhile) Click
//      on "Join Game" (+0x13c, OnJoinGame 0x47f480).
//   4. the waiting room (CGameLaunchDialog, vtable 0x6581b0), both roles:
//      the settings are logged once (map name GameSettings +0x2c, seed
//      +0x88, host flag, local player id, player count); then the local
//      player's row is clicked in the Ready column as a click does:
//      OnReadyCell 0x48d930 (column, row, 0) for the row whose player
//      (PlayerIdForRow 0x4916d0, GameSettings::PlayerSetup 0x4351e0, owner
//      +0x10 GetMemberDword10 0x49f4d0) is GameSettings::LocalPlayerId
//      0x434cb0, until the own ready flag (Dirk::CPlayer::Flag54 0x49f600)
//      is set (OnReadyCell only toggles in shared net state 4 or 5);
//   5. host: once every player passes CanStartGame's checks (0x4912d0, in
//      its order: Value58 0x49f4e0 == 0 synchronized, Flag54 ready (1 for
//      every player but the local one), GetMemberDword5C 0x49f350 != 0 slot
//      filled) and there are at least two players, Click on the start
//      button (+0xa34, its functor OnStartGame 0x48c590). CanStartGame
//      itself is not called: it shows a message box when a check fails.
//      The tooling never closes open slots (that asks with a message box);
//      the per-player states are logged while the start waits.
//   A message box with one button shown while the host's --lan-cells
//      clicks run (a lobby game is a ladder game: closing or filling a slot
//      is refused with text 0x90138) is confirmed ("lan: host: cells:
//      message box ...").
//   --lan-warp (host, S3RE_LAN_WARP=1; in a lobby game): in the waiting
//      room, once and first, Click on the "warp" button (+0x9a0, text
//      0x90052; its functor CGameLaunchDialog::OnWarp 0x48c820: as the
//      host, CLobbyManager::StartGame 0x455340 with the game's
//      GameSettings::TeamLayoutKind mask: the game goes into the option
//      group 30 + k on the lobby server, CLobbySession::CreateGroup
//      0x5cab50, and is updated, UpdateGroup 0x5caa90).
// Every menu state change, every screen (its vtable) and every step is
// logged as "lan: ...". A message box is logged with the dialog's state and
// left alone (the tooling never answers a serial prompt).
//
// --stay-active (S3RE_STAY_ACTIVE=1; KeepMenusStepping): two fullscreen
// instances on one machine, only the one in front is active. Deactivation
// (WM_ACTIVATEAPP 0 -> CSiedlerMainWindow::OnActivateApp 0x45c780 ->
// CDirectXMainWindow::OnActivateApp 0x5b9000 -> CGameApp::SetActive 0x5b5620
// -> CGameThread::SetActive 0x5b64b0 on every game thread) pauses only the
// threads whose byte +0x29 is set: CGameThread::Main 0x5b63d0 then waits
// on the thread's event instead of calling Step. Only the two draw threads
// set it (CDrawThread::CDrawThread 0x42c2ff and Menus::CDrawThread 0x49309c);
// the logic thread (vtable 0x65a14c) and the net threads (0x65752c,
// 0x6576d0, 0x657568, the menus' 0x6572fc) keep +0x29 = 0 and the base
// OnActivate 0x5b6520 (which only stores the flag), so the simulation and
// the network keep running in the background. But the menus run in the
// menus' draw thread (this Update), so a background instance's menus
// stop, and with them this tooling and the dialogs' reactions to the other
// instance. With --stay-active the menus' draw thread's +0x29 is cleared:
// it keeps calling Update while inactive. Its drawing then meets lost
// surfaces (the other instance owns the exclusive mode): CSurface::
// CheckResult 0x5bf2e0 -> CDirectDraw::RestoreLostSurfaces 0x5bee30 throws
// CAppNotActiveException for an inactive app, which CGameDrawThread::Step
// 0x5b66a0 catches (the game's own path for a focus loss during a frame);
// the drawing is the last thing Update does, so the events have been
// handled by then. The in-game draw thread is left alone (it pauses as in
// the original; its init in the background ends in the caught
// CAppNotActiveException / DDERR_NOEXCLUSIVEMODE of CDrawThread::OnStart
// 0x42c390 and is retried when the instance becomes active). Nothing of
// this touches the logic thread or the world, so it cannot change the
// simulation's results; activation changes are logged ("stay-active:").

#include "game/call.h"
#include "tooling/lan_start.h"

#include "game/globals.h"
#include "game/tables.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/menus_layout.h"
#include "game/vtables.h"
#include "crash_log.h"
#include "log.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "tooling/input_inject.h"
#include "tooling/screen_hash.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::tooling {

namespace {

using msvc6::String;

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Thiscall2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);
using Thiscall3 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b,
                                             std::uint32_t c);

S3RE_CODE_CONSTANT std::uintptr_t kButtonClick = S3RE_CODE(0x0041a9b0, CButton_Click);         // CButton::Click
S3RE_CODE_CONSTANT std::uintptr_t kEditSetText = S3RE_CODE(0x00418b40, CEditControl_SetText);         // CEditControl::SetText(const string&)
S3RE_CODE_CONSTANT std::uintptr_t kVideoFinished = S3RE_CODE(0x00497c40, MenuDrawThread_OnVideoFinished);       // Menus::CDrawThread::OnVideoFinished
S3RE_CODE_CONSTANT std::uintptr_t kListSetSelection = S3RE_CODE(0x0041f3b0, CListBox_SetSelection);    // CListBox::SetSelection(index, ensureVisible)
S3RE_CODE_CONSTANT std::uintptr_t kGetServiceProvider = S3RE_CODE(0x005bac80, DirectX_CConnectionShortcut_GetServiceProvider);  // CConnectionShortcut::GetServiceProvider
S3RE_CODE_CONSTANT std::uintptr_t kOnProviderSelected = S3RE_CODE(0x0047db90, CConnectionDialog_OnProviderSelected);  // CConnectionDialog::OnProviderSelected
S3RE_CODE_CONSTANT std::uintptr_t kOnGameSelected = S3RE_CODE(0x0047ecc0, CConnectionDialog_OnGameSelected);      // CConnectionDialog::OnGameSelected
S3RE_CODE_CONSTANT std::uintptr_t kOnReadyCell = S3RE_CODE(0x0048d930, CGameLaunchDialog_OnReadyCell);         // CGameLaunchDialog::OnReadyCell(column, row, c)
// The setup dialog's team list (CListView +0x2a08; ReadControls 0x488ac0
// reads it): per team row (TeamRow(i)) the players up-down in column 1, the
// computers among them in column 2; the team count +0x31cc. NewGame makes
// a team's last `computers` players computer players.
S3RE_CODE_CONSTANT std::uintptr_t kTeamRow = S3RE_CODE(0x00488ab0, CGameSetupDialog_TeamRow);        // CGameSetupDialog::TeamRow(i)
S3RE_CODE_CONSTANT std::uintptr_t kGetCellUpDown = S3RE_CODE(0x00425030, CListView_GetCellUpDown);  // CListView::GetCellUpDown(line, column)
S3RE_CODE_CONSTANT std::uintptr_t kUpDownGetValue = S3RE_CODE(0x00422b80, CUpDown_GetValue);  // CUpDown::GetValue
S3RE_CODE_CONSTANT std::uintptr_t kUpDownSetValue = S3RE_CODE(0x00422b90, CUpDown_SetValue);  // CUpDown::SetValue(v) (clamped)
constexpr std::uint32_t kSetupTeamList = 0x2a08;
constexpr std::uint32_t kSetupTeamCount = 0x31cc;
constexpr std::uint32_t kColumnPlayers = 1;
constexpr std::uint32_t kColumnComputers = 2;
S3RE_CODE_CONSTANT std::uintptr_t kPlayerIdForRow = S3RE_CODE(0x004916d0, CGameLaunchDialog_PlayerIdForRow);      // CGameLaunchDialog::PlayerIdForRow(row)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerSetup = S3RE_CODE(0x004351e0, GameSettings_PlayerSetup);         // GameSettings::PlayerSetup(index) -> Dirk::CPlayer*
S3RE_CODE_CONSTANT std::uintptr_t kLocalPlayerId = S3RE_CODE(0x00434cb0, GameSettings_LocalPlayerId);       // GameSettings::LocalPlayerId
S3RE_CODE_CONSTANT std::uintptr_t kPlayerCount = S3RE_CODE(0x0049f540, DirkPlayer_RequestedRace);         // folded getter +0x6c: the player count on GameSettings
S3RE_CODE_CONSTANT std::uintptr_t kPlayerOwner = S3RE_CODE(0x0049f4d0, GetMemberDword10);         // GetMemberDword10: Dirk::CPlayer +0x10
S3RE_CODE_CONSTANT std::uintptr_t kPlayerValue58 = S3RE_CODE(0x0049f4e0, DirkPlayer_Value58);       // Dirk::CPlayer::Value58 (0: synchronized)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerReady = S3RE_CODE(0x0049f600, DirkPlayer_Flag54);         // Dirk::CPlayer::Flag54 (AL; 1 unless local)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerFilled = S3RE_CODE(0x0049f350, GetMemberDword5C);        // GetMemberDword5C (0: an open slot)
S3RE_CODE_CONSTANT std::uintptr_t kPlayerParty = S3RE_CODE(0x0049f590, GetMemberDword14);         // GetMemberDword14: Dirk::CPlayer +0x14 (its team)
S3RE_CODE_CONSTANT std::uintptr_t kAppIsActive = S3RE_CODE(0x005b8c40, DirectX_CApplication_IsActive);         // DirectX::CApplication::IsActive (AL)

constexpr std::uint32_t kStateMainMenu = 0;
constexpr std::uint32_t kStateVideo = 10;

constexpr std::uint32_t kMainMenuLanButton = 0x440;  // embedded CTextButton (CMainMenu 0x474010)

// CConnectionDialog (constructor 0x47bf20): child pointers.
constexpr std::uint32_t kConnShared = 0xc0;          // CMenuSharedData*
constexpr std::uint32_t kConnSearchButton = 0x134;   // CTextButton* "Search for games"
constexpr std::uint32_t kConnNewGameButton = 0x138;  // CTextButton* "New Game"
constexpr std::uint32_t kConnJoinButton = 0x13c;     // CTextButton* "Join Game"
constexpr std::uint32_t kConnProviderList = 0x144;   // CListBox* "Type of Network"
constexpr std::uint32_t kConnGameList = 0x148;       // CListBox* the open games
constexpr std::uint32_t kConnNameEdit = 0x150;       // CEditControl* the player name
constexpr std::uint32_t kConnAddressEdit = 0x154;    // CEditControl* the host address (TCP/IP)

// CMenuSharedData (re/ui_classes.md).
constexpr std::uint32_t kSharedNetState = 0x8;
constexpr std::uint32_t kSharedBusy = 0x14;  // byte: inside a blocking DirectPlay call
constexpr std::uint32_t kSharedRequest = 0xc;      // the dialogs' requested net state
constexpr std::uint32_t kSharedProcessing = 0x10;  // the request the net thread works on (-1: none)
constexpr std::uint32_t kSharedErrorFlag = 0x70;   // byte: the net thread stops stepping toward the request
constexpr std::uint32_t kSharedProviders = 0x18;  // WCValOrderedVector<CConnectionShortcut>
constexpr std::uint32_t kSharedSessions = 0x34;   // WCValSortedVector<CRunningSession>
constexpr std::uint32_t kShortcutBytes = 0x40;

constexpr std::uint32_t kSetupOkButton = 0x3058;  // embedded CTextButton (CGameSetupDialog 0x484410)
// The map selection CGameSetupDialog opens by itself (OnChooseMap 0x4878b0 ->
// RunModalDialog 0x496cd0, which PushModal 0x417920s the dialog's element
// on the current screen's group (+0x38) as its captured child (+0x30)).
// CMapSelectDialog (constructor 0x47fea0): its CScreenElement virtual base
// at +0x269c with the vtable kCMapSelectDialog_element, the random map's seed edit (an
// embedded CEditControl) +0x1e90, the OK button (CTextButton) +0x440.
constexpr std::uint32_t kScreenModalGroup = 0x38;
constexpr std::uint32_t kGroupCaptured = 0x30;
constexpr std::uint32_t kMapSelectElement = 0x269c;
constexpr std::uint32_t kMapSelectSeedEdit = 0x1e90;
constexpr std::uint32_t kMapSelectOkButton = 0x440;
// The random map's seed the host types in (the dialog's default is rand(),
// different in every run; a fixed one gives ours and the original the same map).
constexpr const char* kRandomMapSeed = "4321";
constexpr std::uint32_t kLaunchStartButton = 0xa34;  // embedded CTextButton (CGameLaunchDialog 0x48b8d0)
constexpr std::uint32_t kLaunchWarpButton = 0x9a0;   // its "warp" button (OnWarp 0x48c820)
constexpr std::uint32_t kLaunchRows = 20;            // rows searched for the local player (at most 20 players)
constexpr std::uint32_t kNoPlayer = 0xffffffffu;

constexpr int kSettleFrames = 20;

enum class Role { Off, Host, Join };
enum class Step { MainMenu, Provider, HostNewGame, HostSetupOk, JoinSearch, JoinSelect, JoinClick, Waiting, Launch, Done };

struct LanState {
    bool initialized = false;
    std::uintptr_t shared = 0;  // the CMenuSharedData, once the connection dialog was seen (for the heartbeat)
    Role role = Role::Off;
    Step step = Step::MainMenu;
    std::string name;
    std::string address;
    int computersWanted = 0;  // --lan-computers (host)
    int humansWanted = 2;     // --lan-humans (host): human players in all, the host included
    bool cells = false;       // --lan-cells (host): the waiting room's cells and race button once
                              // (guest: its team and chat cells with real input, guestCellsStage)
    int guestCellsStage = 0;
    bool openSlot = false;    // --lan-open-slot (host): team 0 gets an open slot, closed once all are ready
    bool teamSwitch = false;  // --lan-team-switch (guest): another team and back, teamSwitchStage
    int teamSwitchStage = 0;
    int teamSwitchWait = 0;
    std::uint32_t teamSwitchHome = 0;
    bool setupTeams = false;  // --lan-setup-teams (host): the setup's team controls with real input before OK
    int setupTeamsStage = 0;
    bool cellsDone = false;
    bool warp = false;        // --lan-warp (host): the waiting room's warp button once
    bool warpDone = false;
    bool inCells = false;     // ClickCells is running (its reports are confirmed)
    int cellBoxFrames = 0;
    int frames = 0;
    std::uint32_t lastState = 0xffffffffu;
    std::uint32_t lastScreen = 0;
    bool loggedBox = false;
    bool loggedSettings = false;
    bool ready = false;
    int launchRounds = 0;
    int modalFrames = 0;
    DWORD lastHeartbeat = 0;
};

LanState g_lan;  // only touched by the menu thread

std::string EnvironmentText(const char* name) {
    char value[256] = {};
    const DWORD length = GetEnvironmentVariableA(name, value, sizeof(value));
    return (length > 0 && length < sizeof(value)) ? std::string(value, length) : std::string();
}

std::uint32_t At(std::uintptr_t address) {
    return *reinterpret_cast<const std::uint32_t*>(address);
}

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

// The text of the menus' CMessageBox (constructor 0x4927e0: its CStaticText*
// +0xc4, whose std::string is at +0x28), or "" when there is none.
constexpr std::uint32_t kMessageBoxText = 0xc4;
constexpr std::uint32_t kMessageBoxFirstButton = 0xc8;   // the CMessageBox's buttons
constexpr std::uint32_t kMessageBoxSecondButton = 0xcc;
constexpr std::uint32_t kStaticTextString = 0x28;

std::string MessageBoxText(std::uintptr_t box) {
    if (box == 0 || At(box + kMessageBoxText) == 0) {
        return std::string();
    }
    const auto* text = reinterpret_cast<const String*>(At(box + kMessageBoxText) + kStaticTextString);
    return text->ptr != nullptr ? std::string(text->ptr, text->len) : std::string();
}

void Click(std::uintptr_t button) {
    reinterpret_cast<Thiscall0>(kButtonClick)(button, nullptr);
}

void SetEditText(std::uintptr_t edit, const std::string& text) {
    if (edit == 0) {
        return;
    }
    String s{};
    msvc6::Original_String_Tidy(&s, nullptr, 0);
    msvc6::Original_String_AssignChars(&s, nullptr, text.c_str(), static_cast<std::uint32_t>(text.size()));
    reinterpret_cast<Thiscall1>(kEditSetText)(edit, nullptr, Word(&s));
    msvc6::Original_String_Tidy(&s, nullptr, 1);
}

// Index of the DirectPlay TCP/IP provider in the shared data's list, or -1.
int FindTcpIpProvider(std::uintptr_t shared, std::uint32_t count) {
    const auto* providers = reinterpret_cast<const watcom::VectorBase*>(shared + kSharedProviders);
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::uintptr_t shortcut = reinterpret_cast<std::uintptr_t>(providers->data) + i * kShortcutBytes;
        const std::uint32_t guid = reinterpret_cast<Thiscall0>(kGetServiceProvider)(shortcut, nullptr);
        if (std::memcmp(reinterpret_cast<const void*>(static_cast<std::uintptr_t>(guid)),
                        game::g_dpspGuidTcpip.get(), 16) == 0) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

std::uint32_t Call0(std::uintptr_t function, std::uintptr_t self) {
    return reinterpret_cast<Thiscall0>(function)(self, nullptr);
}

std::uint32_t Call1(std::uintptr_t function, std::uintptr_t self, std::uint32_t a) {
    return reinterpret_cast<Thiscall1>(function)(self, nullptr, a);
}

std::uint32_t Call2(std::uintptr_t function, std::uintptr_t self, std::uint32_t a, std::uint32_t b) {
    return reinterpret_cast<Thiscall2>(function)(self, nullptr, a, b);
}

std::uintptr_t Settings() {
    return game::g_gameSettings.address();
}

void LogSettings(const char* role) {
    const game::GameSettings& settings = game::g_gameSettings.get();
    const std::string map = settings.map_name.ptr != nullptr
                                ? std::string(settings.map_name.ptr, settings.map_name.len)
                                : std::string();
    S3RE_LOG("lan: %s: waiting room: map '%s', seed %u, host %u, local player %u, %u player(s)", role,
             map.c_str(), settings.seed, settings.is_host, Call0(kLocalPlayerId, Settings()),
             Call0(kPlayerCount, Settings()));
}

// The local player's row in the waiting room's list, or -1.
int LocalPlayerRow(std::uintptr_t dialog) {
    const std::uint32_t local = Call0(kLocalPlayerId, Settings());
    for (std::uint32_t row = 0; row < kLaunchRows; ++row) {
        const std::uint32_t player = Call1(kPlayerIdForRow, dialog, row);
        if (player == kNoPlayer) {
            continue;
        }
        if (Call0(kPlayerOwner, Call1(kPlayerSetup, Settings(), player)) == local) {
            return static_cast<int>(row);
        }
    }
    return -1;
}

// The players as CanStartGame (0x4912d0) checks them.
std::vector<LanPlayerState> PlayerStates() {
    std::vector<LanPlayerState> players;
    const std::uint32_t count = Call0(kPlayerCount, Settings());
    for (std::uint32_t i = 0; i < count && i < kLaunchRows; ++i) {
        const std::uintptr_t setup = Call1(kPlayerSetup, Settings(), i);
        players.push_back({Call0(kPlayerValue58, setup), static_cast<std::uint8_t>(Call0(kPlayerReady, setup)),
                           Call0(kPlayerFilled, setup)});
    }
    return players;
}

bool LocalPlayerReady() {
    const std::uint32_t local = Call0(kLocalPlayerId, Settings());
    const std::uint32_t count = Call0(kPlayerCount, Settings());
    for (std::uint32_t i = 0; i < count && i < kLaunchRows; ++i) {
        const std::uintptr_t setup = Call1(kPlayerSetup, Settings(), i);
        if (Call0(kPlayerOwner, setup) == local) {
            return static_cast<std::uint8_t>(Call0(kPlayerReady, setup)) != 0;
        }
    }
    return false;
}

std::uintptr_t TeamUpDown(std::uintptr_t dialog, std::uint32_t team, std::uint32_t column) {
    const std::uint32_t row = Call1(kTeamRow, dialog, team);
    return Call2(kGetCellUpDown, dialog + kSetupTeamList, row, column);
}

void LogTeams(std::uintptr_t dialog) {
    const std::uint32_t teams = At(dialog + kSetupTeamCount);
    for (std::uint32_t team = 0; team < teams && team < kLaunchRows; ++team) {
        const std::uintptr_t players = TeamUpDown(dialog, team, kColumnPlayers);
        const std::uintptr_t computers = TeamUpDown(dialog, team, kColumnComputers);
        S3RE_LOG("lan: host:   team %u: players %d, computers %d", team,
                 players != 0 ? static_cast<int>(Call0(kUpDownGetValue, players)) : -1,
                 computers != 0 ? static_cast<int>(Call0(kUpDownGetValue, computers)) : -1);
    }
}

// --lan-computers N: team 0 gets N more players, all computer players
// (the setup dialog's team list, before its OK).
void AddComputerPlayers(LanState& s, std::uintptr_t dialog) {
    S3RE_LOG("lan: host: the setup's teams (%u):", At(dialog + kSetupTeamCount));
    LogTeams(dialog);
    const std::uintptr_t players = TeamUpDown(dialog, 0, kColumnPlayers);
    const std::uintptr_t computers = TeamUpDown(dialog, 0, kColumnComputers);
    if (players == 0 || computers == 0) {
        S3RE_LOG("lan: host: team 0 has no up-downs; no computer players");
        return;
    }
    const auto wanted = static_cast<std::uint32_t>(s.computersWanted);
    Call1(kUpDownSetValue, players, Call0(kUpDownGetValue, players) + wanted);
    Call1(kUpDownSetValue, computers, Call0(kUpDownGetValue, computers) + wanted);
    S3RE_LOG("lan: host: %d computer player(s) asked for in team 0; now:", s.computersWanted);
    LogTeams(dialog);
}

// --lan-open-slot (host): team 0 gets one more player slot, so a team
// switch (a guest's --lan-team-switch) has an open slot to move into; the
// waiting room closes it once every player is ready (CloseOpenSlots).
void AddOpenSlot(std::uintptr_t dialog) {
    const std::uintptr_t players = TeamUpDown(dialog, 0, kColumnPlayers);
    if (players == 0) {
        S3RE_LOG("lan: host: team 0 has no players up-down; no open slot");
        return;
    }
    Call1(kUpDownSetValue, players, Call0(kUpDownGetValue, players) + 1);
    S3RE_LOG("lan: host: one more slot asked for in team 0; now:");
    LogTeams(dialog);
}

// --lan-humans N: the setup's two teams have one human player each; team 1
// gets N - 2 more (the guests beyond the first).
void AddHumanPlayers(LanState& s, std::uintptr_t dialog) {
    const std::uintptr_t players = TeamUpDown(dialog, 1, kColumnPlayers);
    if (players == 0) {
        S3RE_LOG("lan: host: team 1 has no players up-down; no more human players");
        return;
    }
    const auto more = static_cast<std::uint32_t>(s.humansWanted - 2);
    Call1(kUpDownSetValue, players, Call0(kUpDownGetValue, players) + more);
    S3RE_LOG("lan: host: %d human player(s) asked for; now:", s.humansWanted);
    LogTeams(dialog);
}

// --lan-cells (host, S3RE_LAN_CELLS=1): once, when the waiting room
// opens, before anyone is ready, what a host can click without a message
// box, each undone again so the game stays the same: the race button of the
// Romans (+0x70c, its functor OnRaceButton 0x48ddf0; the host's requested
// race becomes the Romans), and on the first open slot (setup type +0x5c 0)
// the close-slot cell twice (OnCloseSlotCell 0x48cfd0: open -> closed ->
// open) and the remove-player cell twice (OnRemovePlayerCell 0x48c8b0:
// open -> computer -> open). The player types are logged before and after.
S3RE_CODE_CONSTANT std::uintptr_t kOnCloseSlotCell = S3RE_CODE(0x0048cfd0, CGameLaunchDialog_OnCloseSlotCell);     // CGameLaunchDialog::OnCloseSlotCell(column, row, c)
S3RE_CODE_CONSTANT std::uintptr_t kOnRemovePlayerCell = S3RE_CODE(0x0048c8b0, CGameLaunchDialog_OnRemovePlayerCell);  // CGameLaunchDialog::OnRemovePlayerCell(column, row, c)
constexpr std::uint32_t kLaunchRaceRomans = 0x70c;          // embedded race button (CGameLaunchDialog 0x48b8d0)

void LogSlotTypes(std::uintptr_t dialog, const char* when) {
    for (std::uint32_t row = 0; row < kLaunchRows; ++row) {
        const std::uint32_t player = Call1(kPlayerIdForRow, dialog, row);
        if (player == kNoPlayer) {
            continue;
        }
        S3RE_LOG("lan: host: cells %s: row %u player %u type %u", when, row, player,
                 Call0(kPlayerFilled, Call1(kPlayerSetup, Settings(), player)));
    }
}

void ClickCells(std::uintptr_t dialog) {
    LogSlotTypes(dialog, "before");
    S3RE_LOG("lan: host: cells: the Romans' race button");
    Click(dialog + kLaunchRaceRomans);
    int open = -1;
    for (std::uint32_t row = 0; row < kLaunchRows && open < 0; ++row) {
        const std::uint32_t player = Call1(kPlayerIdForRow, dialog, row);
        if (player != kNoPlayer && Call0(kPlayerFilled, Call1(kPlayerSetup, Settings(), player)) == 0) {
            open = static_cast<int>(row);
        }
    }
    if (open < 0) {
        S3RE_LOG("lan: host: cells: no open slot");
        return;
    }
    using Thiscall3Fn = std::uint32_t(__fastcall*)(std::uintptr_t, void*, std::uint32_t, std::uint32_t, std::uint32_t);
    for (const std::uintptr_t cell : {kOnCloseSlotCell, kOnCloseSlotCell, kOnRemovePlayerCell, kOnRemovePlayerCell}) {
        S3RE_LOG("lan: host: cells: %s on row %d", cell == kOnCloseSlotCell ? "close slot" : "remove player", open);
        reinterpret_cast<Thiscall3Fn>(cell)(dialog, nullptr, 0, static_cast<std::uint32_t>(open), 0);
    }
    LogSlotTypes(dialog, "after");
}

// --lan-cells (a guest, S3RE_LAN_CELLS=1): before it is ready, the guest
// uses its own row of the player list (CGameLaunchDialog +0xd0, a CListView)
// with real input (input_inject.cpp: window messages to the game window),
// one action per call: a left click on its team cell (column 3, the
// list's cell functor OnTeamCell 0x48d9e0: RequestParty for the team of
// that row, its own, so the teams stay), a left click into its chat cell
// (column 5, a CEditControl), then "hi s3re!" and a backspace typed there
// (CEditControl::OnChar; the cell functor OnChatCell 0x48d620 sends each
// change with Dirk::CPlayer::TypeChatKey 0x49f750). True while it acts.
constexpr std::uint32_t kLaunchPlayerList = 0xd0;  // CListView (CGameLaunchDialog 0x48b8d0)
constexpr std::uint32_t kColumnTeam = 3;
constexpr std::uint32_t kColumnChat = 5;

bool GuestCells(LanState& s, std::uintptr_t dialog) {
    const int row = LocalPlayerRow(dialog);
    if (row < 0 || s.guestCellsStage >= 3) {
        return false;
    }
    const std::uint32_t column = s.guestCellsStage == 0 ? kColumnTeam : kColumnChat;
    int x = 0;
    int y = 0;
    if (!ListViewCellCenter(dialog + kLaunchPlayerList, static_cast<std::uint32_t>(row), column, &x, &y)) {
        S3RE_LOG("lan: join: cells: no cell (%d, %u)", row, column);
        s.guestCellsStage = 3;
        return false;
    }
    switch (s.guestCellsStage++) {
    case 0:
        S3RE_LOG("lan: join: cells: click on the team cell of row %d at %d,%d", row, x, y);
        InjectClick(x, y, false);
        break;
    case 1:
        S3RE_LOG("lan: join: cells: click into the chat cell of row %d at %d,%d", row, x, y);
        InjectClick(x, y, false);
        break;
    default:
        S3RE_LOG("lan: join: cells: typing into the chat cell");
        for (const char c : std::string("hi s3re!\b")) {
            InjectChar(static_cast<unsigned char>(c));
        }
        break;
    }
    return true;
}

// --lan-team-switch (a guest, S3RE_LAN_TEAM_SWITCH=1): before it is
// ready, the guest uses the team cell of the first row whose player is in
// another team (the cell's functor called as the host's --lan-cells calls
// its cells: a click on another player's row does not reach it), OnTeamCell
// 0x48d9e0 -> Dirk::CPlayer::
// RequestParty 0x49f5a0 with that team: GameSettings::NextRequestStamp
// 0x435e90; on the host GameSettings::ResolveTeamRequests 0x4360e0 moves
// it: CTeam::MissingFreeSlots, Dirk::CPlayer::TakePlayer on an open slot
// or CTeam::AddWaitingPlayer / PlaceWaitingPlayers). Once its team
// changed (at most 4 tooling rounds later, about 10 s each) it uses the
// team cell of a row of its own team, and waits for the move back the same
// way. A team moves a player only into an open slot: the host's
// --lan-open-slot gives team 0 one. Then it types 120 characters into its
// chat cell (real input). True while it acts or waits.
S3RE_CODE_CONSTANT std::uintptr_t kOnTeamCell = S3RE_CODE(0x0048d9e0, CGameLaunchDialog_OnTeamCell);  // CGameLaunchDialog::OnTeamCell(column, row, c)

std::uint32_t RowParty(std::uintptr_t dialog, std::uint32_t row) {
    const std::uint32_t player = Call1(kPlayerIdForRow, dialog, row);
    return player == kNoPlayer ? kNoPlayer : Call0(kPlayerParty, Call1(kPlayerSetup, Settings(), player));
}

bool GuestTeamSwitch(LanState& s, std::uintptr_t dialog) {
    if (s.teamSwitchStage >= 6) {
        return false;
    }
    const int row = LocalPlayerRow(dialog);
    if (row < 0) {
        return false;
    }
    if (s.teamSwitchStage >= 4) {
        // Then a chat line longer than the 100 characters the chat keeps
        // (Dirk::CPlayer::TypeChatKey 0x49f750 cuts its front off), typed
        // into its own chat cell with real input like --lan-cells.
        int x = 0;
        int y = 0;
        if (!ListViewCellCenter(dialog + kLaunchPlayerList, static_cast<std::uint32_t>(row), kColumnChat, &x, &y)) {
            S3RE_LOG("lan: join: team switch: no chat cell in row %d", row);
            s.teamSwitchStage = 6;
            return false;
        }
        if (s.teamSwitchStage++ == 4) {
            S3RE_LOG("lan: join: team switch: click into the chat cell of row %d at %d,%d", row, x, y);
            InjectClick(x, y, false);
        } else {
            S3RE_LOG("lan: join: team switch: typing 120 characters into the chat cell");
            for (int i = 0; i < 120; ++i) {
                InjectChar(static_cast<unsigned char>('a' + i % 26));
            }
        }
        return true;
    }
    const std::uint32_t party = RowParty(dialog, static_cast<std::uint32_t>(row));
    if (s.teamSwitchStage == 1 || s.teamSwitchStage == 3) {
        const bool moved = s.teamSwitchStage == 1 ? party != s.teamSwitchHome : party == s.teamSwitchHome;
        if (!moved && ++s.teamSwitchWait < 4) {
            return true;
        }
        S3RE_LOG("lan: join: team switch: %s, now in team %u (row %d) after %d updates",
                 moved ? "moved" : "not moved", party, row, s.teamSwitchWait);
        s.teamSwitchWait = 0;
        ++s.teamSwitchStage;
        return true;
    }
    if (s.teamSwitchStage == 0) {
        s.teamSwitchHome = party;
    }
    int target = -1;
    for (std::uint32_t r = 0; r < kLaunchRows && target < 0; ++r) {
        const std::uint32_t p = RowParty(dialog, r);
        if (p != kNoPlayer && static_cast<int>(r) != row &&
            (s.teamSwitchStage == 0 ? p != s.teamSwitchHome : p == s.teamSwitchHome)) {
            target = static_cast<int>(r);
        }
    }
    if (target < 0) {
        S3RE_LOG("lan: join: team switch: no row to use (stage %d, team %u)", s.teamSwitchStage, party);
        s.teamSwitchStage = 6;
        return false;
    }
    S3RE_LOG("lan: join: team switch: in team %u (row %d), the team cell of row %d (team %u)", party, row, target,
             RowParty(dialog, static_cast<std::uint32_t>(target)));
    reinterpret_cast<Thiscall3>(kOnTeamCell)(dialog, nullptr, kColumnTeam, static_cast<std::uint32_t>(target), 0);
    ++s.teamSwitchStage;
    return true;
}

// Steps 4 and 5 in the waiting room.
void DriveWaitingRoom(LanState& s, std::uintptr_t dialog) {
    const char* role = s.role == Role::Host ? "host" : "join";
    if (!s.loggedSettings) {
        s.loggedSettings = true;
        LogSettings(role);
    }
    if (s.warp && !s.warpDone && s.role == Role::Host) {
        s.warpDone = true;
        S3RE_LOG("lan: host: clicking the warp button");
        Click(dialog + kLaunchWarpButton);
        S3RE_LOG("lan: host: the warp click returned");
        return;
    }
    if (s.cells && !s.cellsDone && s.role == Role::Host) {
        s.cellsDone = true;
        s.inCells = true;
        ClickCells(dialog);
        s.inCells = false;
        return;
    }
    if (s.cells && s.role != Role::Host && !s.ready && GuestCells(s, dialog)) {
        return;
    }
    if (s.teamSwitch && s.role != Role::Host && !s.ready && GuestTeamSwitch(s, dialog)) {
        return;
    }
    if (!s.ready) {
        if (LocalPlayerReady()) {
            S3RE_LOG("lan: %s: the local player is ready", role);
            s.ready = true;
        } else {
            const int row = LocalPlayerRow(dialog);
            S3RE_LOG("lan: %s: clicking Ready in row %d", role, row);
            if (row >= 0) {
                reinterpret_cast<Thiscall3>(kOnReadyCell)(dialog, nullptr, 0, static_cast<std::uint32_t>(row), 0);
            }
            return;
        }
    }
    if (s.role != Role::Host) {
        return;
    }
    std::vector<LanPlayerState> players = PlayerStates();
    if (s.openSlot) {
        // --lan-open-slot: once every human (--lan-humans, default 2) has
        // joined and every filled slot's player is ready and synchronized,
        // the open slots are closed (OnCloseSlotCell).
        bool allReady = true;
        bool open = false;
        std::size_t filled = 0;
        for (const LanPlayerState& p : players) {
            open |= p.filled == 0;
            filled += p.filled != 0 ? 1 : 0;
            allReady &= p.filled == 0 || (p.ready != 0 && p.value58 == 0);
        }
        if (open && allReady && filled >= static_cast<std::size_t>(s.humansWanted)) {
            for (std::uint32_t row = 0; row < kLaunchRows; ++row) {
                const std::uint32_t player = Call1(kPlayerIdForRow, dialog, row);
                if (player != kNoPlayer && Call0(kPlayerFilled, Call1(kPlayerSetup, Settings(), player)) == 0) {
                    S3RE_LOG("lan: host: open slot: closing row %u (player %u)", row, player);
                    reinterpret_cast<Thiscall3>(kOnCloseSlotCell)(dialog, nullptr, 0, row, 0);
                }
            }
            LogSlotTypes(dialog, "after closing");
            return;
        }
    }
    const StartBlocker blocker = FirstStartBlocker(players.data(), players.size());
    if (blocker != StartBlocker::None) {
        if (s.launchRounds++ % 10 == 0) {
            S3RE_LOG("lan: host: not starting yet: %s", StartBlockerText(blocker));
            for (std::size_t i = 0; i < players.size(); ++i) {
                S3RE_LOG("lan: host:   player %u: value58 %u, ready %u, filled %u", static_cast<unsigned>(i),
                         players[i].value58, players[i].ready, players[i].filled);
            }
        }
        return;
    }
    LogSettings(role);
    S3RE_LOG("lan: host: every player is ready; clicking Start");
    s.step = Step::Done;
    Click(dialog + kLaunchStartButton);
    S3RE_LOG("lan: host: the Start click returned");
}

// Steps 2 and 3 on the connection dialog.
// Every kHeartbeatMilliseconds a "lan: heartbeat" line with the tooling's
// step and what it waits on, so a run that stalls says where.
constexpr DWORD kHeartbeatMilliseconds = 10000;

// The shared data's busy flag is a byte; the three after it are padding the
// game never writes.
bool Busy(std::uintptr_t shared) {
    return *reinterpret_cast<const std::uint8_t*>(shared + kSharedBusy) != 0;
}

void LogHeartbeat(const LanState& s, const game::menus::CDrawThread* thread) {
    const std::uintptr_t screen = reinterpret_cast<std::uintptr_t>(thread->current_screen);
    const std::uint32_t vtable = screen != 0 ? At(screen) : 0;
    if (vtable == game::vtables::kCConnectionDialog) {
        const std::uintptr_t shared = At(screen + kConnShared);
        S3RE_LOG("lan: heartbeat: step %d, menu state %u, modal depth %u, message box %u; connection dialog: "
                 "net state %u, busy %u, sessions %u",
                 static_cast<int>(s.step), thread->menuState, thread->modal_depth, thread->unk134,
                 At(shared + kSharedNetState), static_cast<unsigned>(Busy(shared)),
                 reinterpret_cast<const watcom::VectorBase*>(shared + kSharedSessions)->length);
        return;
    }
    if (s.shared != 0) {
        S3RE_LOG("lan: heartbeat: step %d, menu state %u, modal depth %u, message box %u, screen vtable 0x%x; "
                 "net state %d, request %d, processing %d, busy %u, error flag %u",
                 static_cast<int>(s.step), thread->menuState, thread->modal_depth, thread->unk134, vtable,
                 static_cast<int>(At(s.shared + kSharedNetState)), static_cast<int>(At(s.shared + kSharedRequest)),
                 static_cast<int>(At(s.shared + kSharedProcessing)), static_cast<unsigned>(Busy(s.shared)),
                 *reinterpret_cast<const std::uint8_t*>(s.shared + kSharedErrorFlag));
        return;
    }
    S3RE_LOG("lan: heartbeat: step %d, menu state %u, modal depth %u, message box %u, screen vtable 0x%x",
             static_cast<int>(s.step), thread->menuState, thread->modal_depth, thread->unk134, vtable);
}

void DriveConnectionDialog(LanState& s, std::uintptr_t dialog) {
    const std::uintptr_t shared = At(dialog + kConnShared);
    s.shared = shared;
    const std::uint32_t providers =
        reinterpret_cast<const watcom::VectorBase*>(shared + kSharedProviders)->length;
    const std::uint32_t sessions = reinterpret_cast<const watcom::VectorBase*>(shared + kSharedSessions)->length;
    const bool busy = Busy(shared);
    switch (s.step) {
    case Step::Provider: {
        if (providers == 0 || busy) {
            return;
        }
        const int index = FindTcpIpProvider(shared, providers);
        if (index < 0) {
            S3RE_LOG("lan: %u provider(s), none is DirectPlay TCP/IP; stopped", providers);
            s.step = Step::Done;
            return;
        }
        S3RE_LOG("lan: %u provider(s); choosing TCP/IP (index %d); name '%s', address '%s'", providers,
                 index, s.name.c_str(), s.role == Role::Join ? s.address.c_str() : "");
        const std::uintptr_t list = At(dialog + kConnProviderList);
        reinterpret_cast<Thiscall2>(kListSetSelection)(list, nullptr, static_cast<std::uint32_t>(index), 1);
        reinterpret_cast<Thiscall2>(kOnProviderSelected)(dialog, nullptr, static_cast<std::uint32_t>(list),
                                                         static_cast<std::uint32_t>(index));
        SetEditText(At(dialog + kConnNameEdit), s.name);
        SetEditText(At(dialog + kConnAddressEdit), s.role == Role::Join ? s.address : std::string());
        s.step = s.role == Role::Host ? Step::HostNewGame : Step::JoinSearch;
        return;
    }
    case Step::HostNewGame:
        if (busy) {
            return;
        }
        S3RE_LOG("lan: host: clicking New Game (net state %u)", At(shared + kSharedNetState));
        s.step = Step::HostSetupOk;
        Click(At(dialog + kConnNewGameButton));
        return;
    case Step::JoinSearch:
        if (busy) {
            return;
        }
        S3RE_LOG("lan: join: clicking Search for games (net state %u)", At(shared + kSharedNetState));
        s.step = Step::JoinSelect;
        Click(At(dialog + kConnSearchButton));
        return;
    case Step::JoinSelect: {
        if (sessions == 0 || busy) {
            return;
        }
        S3RE_LOG("lan: join: %u session(s) found; selecting the first", sessions);
        const std::uintptr_t list = At(dialog + kConnGameList);
        reinterpret_cast<Thiscall2>(kListSetSelection)(list, nullptr, 0, 1);
        reinterpret_cast<Thiscall2>(kOnGameSelected)(dialog, nullptr, static_cast<std::uint32_t>(list), 0);
        s.step = Step::JoinClick;  // Join once the selection's request is done (busy: a message box)
        return;
    }
    case Step::JoinClick: {
        if (busy) {
            return;
        }
        S3RE_LOG("lan: join: clicking Join Game (net state %u)", At(shared + kSharedNetState));
        s.step = Step::Waiting;
        Click(At(dialog + kConnJoinButton));
        S3RE_LOG("lan: join: the Join Game click returned (net state %u)", At(shared + kSharedNetState));
        return;
    }
    default:
        return;
    }
}

}  // namespace

// --lan-setup-teams (host): before the setup's OK, its team controls with
// real input (window messages, input_inject.cpp), one stage per call:
// the team setup dropdown's arrow, a line of its drop list (CListBox::
// OnLButtonDown -> CDropdown::OnListSelect -> CGameSetupDialog::
// OnTeamSetupSelected), the team count up-down's up and down buttons
// (CUpDown::OnButtonClicked -> OnTeamCountChanged), and the dropdown back to
// its first line. Each stage logs the screen first ("screen: lan-setup-*",
// screen_hash.cpp) and the dropdown's state. True when done.
constexpr std::uint32_t kSetupTeamSetupDropdown = 0x14c8;  // CDropdown (game_setup_dialog_construct.cpp)
constexpr std::uint32_t kSetupTeamCountUpDown = 0x2270;    // CUpDown
constexpr std::uint32_t kDropdownArrowButton = 0x148;
constexpr std::uint32_t kDropdownListBox = 0x1c8;
constexpr std::uint32_t kUpDownUpButton = 0xfc;
constexpr std::uint32_t kUpDownDownButton = 0x17c;

void ClickControlMiddle(const char* what, std::uintptr_t control) {
    const RECT r = ControlRect(control);
    const int x = (r.left + r.right) / 2;
    const int y = (r.top + r.bottom) / 2;
    S3RE_LOG("lan: host: setup teams: %s at %d,%d", what, x, y);
    InjectClick(x, y, false);
}

void LogSetupTeams(std::uintptr_t dialog) {
    const std::uintptr_t list = dialog + kSetupTeamSetupDropdown + kDropdownListBox;
    const auto* vbtable = reinterpret_cast<const std::int32_t*>(static_cast<std::uintptr_t>(At(list + 4)));
    const std::uintptr_t element = list + 4 + vbtable[1];
    S3RE_LOG("lan: host: setup teams: team count %u, list items %u, selection %d, list disabled %u",
             At(dialog + kSetupTeamCount), At(element - 0x10), static_cast<std::int32_t>(At(element - 0x2c)),
             *reinterpret_cast<const std::uint8_t*>(element - 0x438));
}

bool DriveSetupTeams(LanState& s, game::menus::CDrawThread* thread, std::uintptr_t dialog) {
    const std::uintptr_t dropdown = dialog + kSetupTeamSetupDropdown;
    const std::uintptr_t list = dropdown + kDropdownListBox;
    const std::uintptr_t updown = dialog + kSetupTeamCountUpDown;
    int x = 0;
    int y = 0;
    LogSetupTeams(dialog);
    switch (s.setupTeamsStage++) {
        case 0:
            LogMenuScreen(thread, "lan-setup");
            ClickControlMiddle("team setup arrow", dropdown + kDropdownArrowButton);
            return false;
        case 1:
            LogMenuScreen(thread, "lan-setup-dropdown");
            ListBoxLineCenter(list, 1, &x, &y);
            S3RE_LOG("lan: host: setup teams: drop list line 1 at %d,%d", x, y);
            InjectClick(x, y, false);
            return false;
        case 2:
            LogMenuScreen(thread, "lan-setup-teams");
            ClickControlMiddle("team count up", updown + kUpDownUpButton);
            return false;
        case 3:
            LogMenuScreen(thread, "lan-setup-teams-up");
            ClickControlMiddle("team count up", updown + kUpDownUpButton);
            return false;
        case 4:
            LogMenuScreen(thread, "lan-setup-teams-up2");
            ClickControlMiddle("team count down", updown + kUpDownDownButton);
            return false;
        case 5:
            LogMenuScreen(thread, "lan-setup-teams-down");
            ClickControlMiddle("team setup arrow", dropdown + kDropdownArrowButton);
            return false;
        case 6:
            LogMenuScreen(thread, "lan-setup-dropdown-again");
            ListBoxLineCenter(list, 0, &x, &y);
            S3RE_LOG("lan: host: setup teams: drop list line 0 at %d,%d", x, y);
            InjectClick(x, y, false);
            return false;
        default:
            LogMenuScreen(thread, "lan-setup-after");
            return true;
    }
}

void DriveLanGame(game::menus::CDrawThread* thread) {
    LanState& s = g_lan;
    if (!s.initialized) {
        s.initialized = true;
        const std::string role = EnvironmentText("S3RE_LAN_ROLE");
        s.role = role == "host" || role == "lobbyhost"  ? Role::Host
                 : role == "join" || role == "lobbyjoin" ? Role::Join
                                                          : Role::Off;
        // In a lobby game the lobby tooling (lobby_start.cpp, --lobby-host /
        // --lobby-join) gets to the game setup or the waiting room.
        if (role == "lobbyhost") {
            s.step = Step::HostSetupOk;
        } else if (role == "lobbyjoin") {
            s.step = Step::Waiting;
        }
        s.name = EnvironmentText("S3RE_LAN_NAME");
        s.address = EnvironmentText("S3RE_LAN_ADDRESS");
        if (s.address.empty()) {
            s.address = "127.0.0.1";
        }
        s.computersWanted = std::atoi(EnvironmentText("S3RE_LAN_COMPUTERS").c_str());
        if (const int humans = std::atoi(EnvironmentText("S3RE_LAN_HUMANS").c_str()); humans >= 2) {
            s.humansWanted = humans;
        }
        s.cells = EnvironmentText("S3RE_LAN_CELLS") == "1";
        s.teamSwitch = EnvironmentText("S3RE_LAN_TEAM_SWITCH") == "1";
        s.openSlot = EnvironmentText("S3RE_LAN_OPEN_SLOT") == "1";
        s.setupTeams = EnvironmentText("S3RE_LAN_SETUP_TEAMS") == "1";
        s.warp = EnvironmentText("S3RE_LAN_WARP") == "1";
    }
    if (s.role == Role::Off) {
        return;
    }
    const std::uintptr_t screen = reinterpret_cast<std::uintptr_t>(thread->current_screen);
    if (thread->menuState != s.lastState || screen != s.lastScreen) {
        S3RE_LOG("lan: menu state %u, screen vtable 0x%x", thread->menuState, screen != 0 ? At(screen) : 0);
        s.lastState = thread->menuState;
        s.lastScreen = screen;
        s.frames = 0;
    }
    if (GetTickCount() - s.lastHeartbeat >= kHeartbeatMilliseconds) {
        s.lastHeartbeat = GetTickCount();
        LogHeartbeat(s, thread);
    }
    if (s.step == Step::Done) {
        return;
    }
    const bool messageBox = thread->unk134 != 0 && thread->message_box != 0;
    if (messageBox && s.inCells) {
        // A report of a cell (a lobby ladder game refuses to close or fill
        // slots: text 0x90138, one OK button): confirmed, as a person
        // would; the cell's code goes on (OnRemovePlayerCell then still
        // tells the lobby, UpdateGameGroup). A question (two buttons) is
        // left alone.
        const std::uintptr_t box = reinterpret_cast<std::uintptr_t>(thread->message_box);
        if (At(box + kMessageBoxSecondButton) == 0 && At(box + kMessageBoxFirstButton) != 0 &&
            ++s.cellBoxFrames >= kSettleFrames) {
            s.cellBoxFrames = 0;
            S3RE_LOG("lan: host: cells: message box \"%s\"; clicking its button", MessageBoxText(box).c_str());
            Click(At(box + kMessageBoxFirstButton));
        }
        return;
    }
    if (messageBox) {
        if (!s.loggedBox) {
            const std::uintptr_t screen0 = reinterpret_cast<std::uintptr_t>(thread->current_screen);
            const bool connection = screen0 != 0 && At(screen0) == game::vtables::kCConnectionDialog;
            S3RE_LOG("lan: a message box is shown (menu state %u, step %d%s%u): \"%s\"; left alone",
                     thread->menuState, static_cast<int>(s.step), connection ? ", connection dialog busy " : ", ",
                     connection ? static_cast<unsigned>(Busy(At(screen0 + kConnShared))) : 0u,
                     MessageBoxText(reinterpret_cast<std::uintptr_t>(thread->message_box)).c_str());
            s.loggedBox = true;
        }
        s.frames = 0;
        return;
    }
    s.loggedBox = false;
    if (thread->menuState == kStateVideo && s.step == Step::MainMenu) {
        if (++s.frames == kSettleFrames) {
            S3RE_LOG("lan: skipping the video");
            reinterpret_cast<Thiscall0>(kVideoFinished)(reinterpret_cast<std::uintptr_t>(thread), nullptr);
        }
        return;
    }
    if (s.step == Step::HostSetupOk && thread->modal_depth == 1 && screen != 0) {
        if (++s.modalFrames < kSettleFrames) {
            return;
        }
        s.modalFrames = 0;
        const std::uintptr_t captured = At(screen + kScreenModalGroup + kGroupCaptured);
        if (captured != 0 && At(captured) == game::vtables::kCMapSelectDialog_element) {
            const std::uintptr_t dialog = captured - kMapSelectElement;
            S3RE_LOG("lan: host: map selection: the random map with seed %s, clicking OK", kRandomMapSeed);
            SetEditText(dialog + kMapSelectSeedEdit, kRandomMapSeed);
            Click(dialog + kMapSelectOkButton);
            S3RE_LOG("lan: host: the map selection's OK click returned (modal depth %d)", thread->modal_depth);
        } else {
            S3RE_LOG("lan: host: a modal dialog whose element vtable is 0x%x (captured %08x); left alone",
                     captured != 0 ? At(captured) : 0, captured);
        }
        return;
    }
    const bool idle = thread->modal_depth == 0 && screen != 0;
    if (!idle || ++s.frames < kSettleFrames) {
        return;
    }
    s.frames = 0;
    const std::uint32_t vtable = At(screen);
    if (s.step == Step::MainMenu) {
        if (thread->menuState == kStateMainMenu && vtable == game::vtables::kCMainMenu) {
            S3RE_LOG("lan: main menu: clicking LAN");
            s.step = Step::Provider;
            Click(screen + kMainMenuLanButton);
        }
        return;
    }
    if (vtable == game::vtables::kCConnectionDialog) {
        DriveConnectionDialog(s, screen);
        return;
    }
    if (s.step == Step::HostSetupOk && vtable == game::vtables::kCGameSetupDialog) {
        if (s.setupTeams && !DriveSetupTeams(s, thread, screen)) {
            return;  // one stage per settled frame batch
        }
        if (s.computersWanted > 0) {
            AddComputerPlayers(s, screen);
        }
        if (s.openSlot) {
            AddOpenSlot(screen);
        }
        if (s.humansWanted > 2) {
            AddHumanPlayers(s, screen);
        }
        S3RE_LOG("lan: host: game setup dialog: clicking OK (its default map)");
        s.step = Step::Waiting;
        Click(screen + kSetupOkButton);
        S3RE_LOG("lan: host: the OK click returned (menu state %u)", thread->menuState);
        return;
    }
    if ((s.step == Step::Waiting || s.step == Step::Launch) && vtable == game::vtables::kCGameLaunchDialog) {
        s.step = Step::Launch;
        DriveWaitingRoom(s, screen);
    }
}

namespace {

// The menu-hang watchdog of --stay-active: the menus' Update stamps the time
// on every call; a thread of ours logs every thread's stack (crash_log.cpp,
// "menu-hang:") when no call came for kMenuHangSeconds, up to three times,
// so a time-out of a LAN run says where the menus wait.
constexpr DWORD kMenuHangSeconds = 20;
std::atomic<DWORD> g_lastMenuStep{0};

DWORD WINAPI MenuHangWatchdog(void*) {
    int dumps = 0;
    DWORD lastDumpedStep = 0;
    while (dumps < 3) {
        Sleep(1000);
        // Once a game runs, the menus' Update stops on purpose.
        if (game::g_gameTick != 0) {
            return 0;
        }
        const DWORD last = g_lastMenuStep.load();
        if (last != lastDumpedStep && GetTickCount() - last > kMenuHangSeconds * 1000) {
            S3RE_LOG("menu-hang: the menus' Update was not called for %lu s; the threads' stacks:",
                     static_cast<unsigned long>((GetTickCount() - last) / 1000));
            crash::LogAllThreadStacks("menu-hang");
            lastDumpedStep = last;
            ++dumps;
        }
    }
    return 0;
}

}  // namespace

void KeepMenusStepping(game::menus::CDrawThread* thread) {
    static const bool enabled = EnvironmentText("S3RE_STAY_ACTIVE") == "1";
    static int lastActive = -1;
    if (!enabled) {
        return;
    }
    if (g_lastMenuStep.exchange(GetTickCount()) == 0) {
        HANDLE watchdog = CreateThread(nullptr, 0, &MenuHangWatchdog, nullptr, 0, nullptr);
        if (watchdog != nullptr) {
            CloseHandle(watchdog);
        }
    }
    if (thread->wait_inactive != 0) {
        S3RE_LOG("stay-active: the menus' draw thread keeps stepping while the game is inactive");
        thread->wait_inactive = 0;
    }
    const std::uintptr_t app = reinterpret_cast<std::uintptr_t>(game::g_app.get());
    const int active = app != 0 ? static_cast<std::uint8_t>(Call0(kAppIsActive, app)) : -1;
    if (active != lastActive) {
        S3RE_LOG("stay-active: the game is %s (menu state %u)", active == 1 ? "active" : "inactive",
                 thread->menuState);
        lastActive = active;
    }
}

const char* StartBlockerText(StartBlocker blocker) {
    switch (blocker) {
    case StartBlocker::None:
        return "none";
    case StartBlocker::TooFewPlayers:
        return "fewer than two players";
    case StartBlocker::NotSynchronized:
        return "a player is not synchronized (Value58)";
    case StartBlocker::NotReady:
        return "a player is not ready (Flag54)";
    case StartBlocker::SlotOpen:
        return "a slot is not filled (+0x5c)";
    }
    return "?";
}

StartBlocker FirstStartBlocker(const LanPlayerState* players, std::size_t count) {
    if (count < 2) {
        return StartBlocker::TooFewPlayers;
    }
    for (std::size_t i = 0; i < count; ++i) {
        if (players[i].value58 != 0) {
            return StartBlocker::NotSynchronized;
        }
        if (players[i].ready == 0) {
            return StartBlocker::NotReady;
        }
        if (players[i].filled == 0) {
            return StartBlocker::SlotOpen;
        }
    }
    return StartBlocker::None;
}

// The start check's order is CanStartGame's: per player synchronized, ready,
// filled; the first failing check of the first failing player wins.
S3RE_TEST(LanTooling_StartBlockerFollowsCanStartGame) {
    const LanPlayerState ok{0, 1, 1};
    const LanPlayerState unsynced{3, 0, 0};
    const LanPlayerState unready{0, 0, 0};
    const LanPlayerState open{0, 1, 0};
    const LanPlayerState one[] = {ok};
    S3RE_EXPECT(FirstStartBlocker(one, 1) == StartBlocker::TooFewPlayers);
    S3RE_EXPECT(FirstStartBlocker(nullptr, 0) == StartBlocker::TooFewPlayers);
    const LanPlayerState two[] = {ok, ok};
    S3RE_EXPECT(FirstStartBlocker(two, 2) == StartBlocker::None);
    const LanPlayerState a[] = {ok, unsynced};
    S3RE_EXPECT(FirstStartBlocker(a, 2) == StartBlocker::NotSynchronized);
    const LanPlayerState b[] = {unready, unsynced};
    S3RE_EXPECT(FirstStartBlocker(b, 2) == StartBlocker::NotReady);
    const LanPlayerState c[] = {ok, open, unready};
    S3RE_EXPECT(FirstStartBlocker(c, 3) == StartBlocker::SlotOpen);
    const LanPlayerState d[] = {ok, ok, ok, ok};
    S3RE_EXPECT(FirstStartBlocker(d, 4) == StartBlocker::None);
    S3RE_EXPECT(std::string(StartBlockerText(StartBlocker::SlotOpen)).find("slot") != std::string::npos);
}

// The facts --stay-active relies on, read from S3.EXE itself: only the two
// draw threads' constructors set CGameThread's "wait while inactive" byte
// (mov byte ptr [esi+29h], 1 at 0x42c2ff and 0x49309c), and the logic and
// net threads keep the base OnActivate 0x5b6520 in slot 10 (no override
// that could pause them). A static check, no game window needed.
S3RE_TEST(LanTooling_OnlyDrawThreadsPauseWhileInactive) {
    const std::uint8_t setWait[] = {0xc6, 0x46, 0x29, 0x01};
    S3RE_EXPECT(std::memcmp(reinterpret_cast<const void*>(0x0042c2ffu), setWait, sizeof(setWait)) == 0);
    S3RE_EXPECT(std::memcmp(reinterpret_cast<const void*>(0x0049309cu), setWait, sizeof(setWait)) == 0);
    constexpr std::uintptr_t kBaseOnActivate = 0x005b6520;
    const std::uintptr_t kThreadVtables[] = {
        game::vtables::kCLogicThread,  game::vtables::kCNetThreadBase, game::vtables::kCNetBounceThread,
        game::vtables::kCNetThread,    game::vtables::kMenuCNetThread,
    };
    for (const std::uintptr_t vtable : kThreadVtables) {
        S3RE_EXPECT_EQ(At(vtable + 10 * 4), static_cast<std::uint32_t>(kBaseOnActivate));
    }
}

}  // namespace s3re::tooling
