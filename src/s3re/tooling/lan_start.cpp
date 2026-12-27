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
#include "system/environment_variables.h"
#include "tooling/lan_start.h"

#include "game/framework/connection_shortcut_methods.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/tables.h"
#include "game/ui/connection_dialog_methods.h"
#include "game/ui/dirk_player_methods.h"
#include "game/ui/game_launch_dialog_methods.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/game_settings_methods.h"
#include "game/ui/game_setup_dialog_methods.h"
#include "game/ui/list_box_methods.h"
#include "game/ui/list_view_methods.h"
#include "game/ui/menu_draw_thread_methods.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menus_layout.h"
#include "game/ui/up_down_methods.h"
#include "game/vtables.h"
#include "crash_log.h"
#include "log.h"
#include "tooling/tool_time.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "tooling/dialog_class.h"
#include "tooling/input_inject.h"
#include "tooling/menu_controls.h"
#include "tooling/screen_hash.h"
#include "watcom/vector_base.h"

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::tooling {

namespace {

using msvc6::String;

// The setup dialog's team list (CListView +0x2a08; ReadControls 0x488ac0
// reads it): per team row (TeamRow(i)) the players up-down in column 1, the
// computers among them in column 2; the team count +0x31cc. NewGame makes
// a team's last `computers` players computer players.
constexpr std::uint32_t kColumnPlayers = 1;
constexpr std::uint32_t kColumnComputers = 2;
S3RE_CODE_CONSTANT std::uintptr_t kAppIsActive = S3RE_CODE(0x005b8c40, DirectX_CApplication_IsActive);         // DirectX::CApplication::IsActive (AL)

constexpr std::uint32_t kStateMainMenu = 0;
constexpr std::uint32_t kStateVideo = 10;




// The map selection CGameSetupDialog opens by itself (OnChooseMap 0x4878b0 ->
// RunModalDialog 0x496cd0, which PushModal 0x417920s the dialog's element
// on the current screen's group (+0x38) as its captured child (+0x30)).
// The random map's seed the host types in (the dialog's default is rand(),
// different in every run; a fixed one gives ours and the original the same map).
constexpr const char* kRandomMapSeed = "4321";
constexpr std::uint32_t kLaunchRows = 20;            // rows searched for the local player (at most 20 players)
constexpr std::int32_t kNoPlayer = -1;

constexpr int kSettleFrames = 4;  // (the menus draw about twice a second)

enum class Role { Off, Host, Join };
enum class Step { MainMenu, Provider, HostNewGame, HostSetupOk, JoinSearch, JoinSelect, JoinClick, Waiting, Launch, Done };

struct LanState {
    bool initialized = false;
    game::MenuSharedData* shared = nullptr;  // the CMenuSharedData, once the connection dialog was seen (for the heartbeat)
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
    bool clan = false;        // --lan-clan (host): the setup's clan button before OK
    bool kick = false;        // --lan-kick (host): kick the guest, then Cancel
    int kickStage = 0;
    bool inKick = false;      // the kick's question is open (confirmed)
    bool inCells = false;     // ClickCells is running (its reports are confirmed)
    int cellBoxFrames = 0;
    int frames = 0;
    std::uint32_t lastState = 0xffffffffu;
    const game::ui::CDialog* lastScreen = nullptr;
    bool loggedBox = false;
    bool loggedSettings = false;
    bool ready = false;
    int launchRounds = 0;
    int modalFrames = 0;
    std::uint32_t lastHeartbeat = 0;
};

LanState g_lan;  // only touched by the menu thread

std::string EnvironmentText(const char* name) {
    char value[256] = {};
    const std::uint32_t length = LauncherOption(name, value, sizeof(value));
    return (length > 0 && length < sizeof(value)) ? std::string(value, length) : std::string();
}

// Index of the DirectPlay TCP/IP provider in the shared data's list, or -1.
int FindTcpIpProvider(game::MenuSharedData* shared) {
    const watcom::VectorBase& providers = *shared->shortcuts->Plain();
    auto* const shortcuts = static_cast<game::framework::CConnectionShortcut*>(providers.data);
    for (std::uint32_t i = 0; i < providers.length; ++i) {
        if (std::memcmp(shortcuts[i].GetServiceProvider(), game::g_dpspGuidTcpip.get(), 16) == 0) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

game::GameSettings& Settings() {
    return game::g_gameSettings.get();
}

std::uint32_t PlayerCount() {
    return Settings().player_setups->Plain()->length;
}

void LogSettings(const char* role) {
    const game::GameSettings& settings = game::g_gameSettings.get();
    const std::string map = settings.map_name.ptr != nullptr
                                ? std::string(settings.map_name.ptr, settings.map_name.len)
                                : std::string();
    S3RE_LOG("lan: %s: waiting room: map '%s', seed %u, host %u, local player %u, %u player(s)", role,
             map.c_str(), settings.seed, settings.is_host, Settings().LocalPlayerId(), PlayerCount());
}

// The local player's id before the session knows this computer; empty slots
// have it too.
constexpr std::uint32_t kNoLocalPlayer = 0xffffffff;

// The local player's row in the waiting room's list, or -1.
int LocalPlayerRow(game::CGameLaunchDialog* dialog) {
    const std::uint32_t local = Settings().LocalPlayerId();
    if (local == kNoLocalPlayer) {
        return -1;
    }
    for (std::uint32_t row = 0; row < kLaunchRows; ++row) {
        const std::int32_t player = dialog->PlayerIdForRow(row);
        if (player == kNoPlayer) {
            continue;
        }
        if (Settings().PlayerSetup(player)->value10 == local) {
            return static_cast<int>(row);
        }
    }
    return -1;
}

// The players as CanStartGame (0x4912d0) checks them.
std::vector<LanPlayerState> PlayerStates() {
    std::vector<LanPlayerState> players;
    const std::uint32_t count = PlayerCount();
    for (std::uint32_t i = 0; i < count && i < kLaunchRows; ++i) {
        game::DirkPlayer* const setup = Settings().PlayerSetup(static_cast<std::int32_t>(i));
        players.push_back({setup->Value58(), static_cast<std::uint8_t>(setup->Flag54()),
                           setup->type});
    }
    return players;
}

bool LocalPlayerReady() {
    const std::uint32_t local = Settings().LocalPlayerId();
    if (local == kNoLocalPlayer) {
        return false;
    }
    const std::uint32_t count = PlayerCount();
    for (std::uint32_t i = 0; i < count && i < kLaunchRows; ++i) {
        game::DirkPlayer* const setup = Settings().PlayerSetup(static_cast<std::int32_t>(i));
        if (setup->value10 == local) {
            return static_cast<std::uint8_t>(setup->Flag54()) != 0;
        }
    }
    return false;
}

game::CUpDown* TeamUpDown(game::CGameSetupDialog* dialog, std::uint32_t team, std::uint32_t column) {
    return dialog->team_list.GetCellUpDown(dialog->TeamRow(team), column);
}

void LogTeams(game::CGameSetupDialog* dialog) {
    const auto teams = static_cast<std::uint32_t>(dialog->shown_team_count);
    for (std::uint32_t team = 0; team < teams && team < kLaunchRows; ++team) {
        game::CUpDown* const players = TeamUpDown(dialog, team, kColumnPlayers);
        game::CUpDown* const computers = TeamUpDown(dialog, team, kColumnComputers);
        S3RE_LOG("lan: host:   team %u: players %d, computers %d", team,
                 players != nullptr ? players->GetValue() : -1,
                 computers != nullptr ? computers->GetValue() : -1);
    }
}

// --lan-computers N: team 0 gets N more players, all computer players
// (the setup dialog's team list, before its OK).
void AddComputerPlayers(LanState& s, game::CGameSetupDialog* dialog) {
    S3RE_LOG("lan: host: the setup's teams (%u):", static_cast<std::uint32_t>(dialog->shown_team_count));
    LogTeams(dialog);
    game::CUpDown* const players = TeamUpDown(dialog, 0, kColumnPlayers);
    game::CUpDown* const computers = TeamUpDown(dialog, 0, kColumnComputers);
    if (players == nullptr || computers == nullptr) {
        S3RE_LOG("lan: host: team 0 has no up-downs; no computer players");
        return;
    }
    const int wanted = s.computersWanted;
    players->SetValue(players->GetValue() + wanted);
    computers->SetValue(computers->GetValue() + wanted);
    S3RE_LOG("lan: host: %d computer player(s) asked for in team 0; now:", s.computersWanted);
    LogTeams(dialog);
}

// --lan-open-slot (host): team 0 gets one more player slot, so a team
// switch (a guest's --lan-team-switch) has an open slot to move into; the
// waiting room closes it once every player is ready (CloseOpenSlots).
void AddOpenSlot(game::CGameSetupDialog* dialog) {
    game::CUpDown* const players = TeamUpDown(dialog, 0, kColumnPlayers);
    if (players == nullptr) {
        S3RE_LOG("lan: host: team 0 has no players up-down; no open slot");
        return;
    }
    players->SetValue(players->GetValue() + 1);
    S3RE_LOG("lan: host: one more slot asked for in team 0; now:");
    LogTeams(dialog);
}

// --lan-humans N: the setup's two teams have one human player each; team 1
// gets N - 2 more (the guests beyond the first).
void AddHumanPlayers(LanState& s, game::CGameSetupDialog* dialog) {
    game::CUpDown* const players = TeamUpDown(dialog, 1, kColumnPlayers);
    if (players == nullptr) {
        S3RE_LOG("lan: host: team 1 has no players up-down; no more human players");
        return;
    }
    const int more = s.humansWanted - 2;
    players->SetValue(players->GetValue() + more);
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

void LogSlotTypes(game::CGameLaunchDialog* dialog, const char* when) {
    for (std::uint32_t row = 0; row < kLaunchRows; ++row) {
        const std::int32_t player = dialog->PlayerIdForRow(row);
        if (player == kNoPlayer) {
            continue;
        }
        S3RE_LOG("lan: host: cells %s: row %u player %u type %u", when, row, player,
                 Settings().PlayerSetup(player)->type);
    }
}

void ClickCells(game::CGameLaunchDialog* dialog) {
    LogSlotTypes(dialog, "before");
    S3RE_LOG("lan: host: cells: the Romans' race button");
    Click(&dialog->race_button1);
    int open = -1;
    for (std::uint32_t row = 0; row < kLaunchRows && open < 0; ++row) {
        const std::int32_t player = dialog->PlayerIdForRow(row);
        if (player != kNoPlayer && Settings().PlayerSetup(player)->type == 0) {
            open = static_cast<int>(row);
        }
    }
    if (open < 0) {
        S3RE_LOG("lan: host: cells: no open slot");
        return;
    }
    const auto row = static_cast<std::uint32_t>(open);
    for (int click = 0; click < 2; ++click) {
        S3RE_LOG("lan: host: cells: close slot on row %d", open);
        dialog->OnCloseSlotCell(0, row, 0);
    }
    for (int click = 0; click < 2; ++click) {
        S3RE_LOG("lan: host: cells: remove player on row %d", open);
        dialog->OnRemovePlayerCell(0, row, 0);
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
constexpr std::uint32_t kColumnTeam = 3;
constexpr std::uint32_t kColumnChat = 5;

bool GuestCells(LanState& s, game::CGameLaunchDialog* dialog) {
    const int row = LocalPlayerRow(dialog);
    if (row < 0 || s.guestCellsStage >= 3) {
        return false;
    }
    const std::uint32_t column = s.guestCellsStage == 0 ? kColumnTeam : kColumnChat;
    int x = 0;
    int y = 0;
    if (!ListViewCellCenter(reinterpret_cast<std::uintptr_t>(&dialog->player_list), static_cast<std::uint32_t>(row), column, &x, &y)) {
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

constexpr std::uint32_t kNoParty = 0xffffffffu;

std::uint32_t RowParty(game::CGameLaunchDialog* dialog, std::uint32_t row) {
    const std::int32_t player = dialog->PlayerIdForRow(row);
    return player == kNoPlayer ? kNoParty : Settings().PlayerSetup(player)->party;
}

bool GuestTeamSwitch(LanState& s, game::CGameLaunchDialog* dialog) {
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
        if (!ListViewCellCenter(reinterpret_cast<std::uintptr_t>(&dialog->player_list), static_cast<std::uint32_t>(row), kColumnChat, &x, &y)) {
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
        if (p != kNoParty && static_cast<int>(r) != row &&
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
    dialog->OnTeamCell(kColumnTeam, static_cast<std::uint32_t>(target), 0);
    ++s.teamSwitchStage;
    return true;
}

// --lan-kick (host, S3RE_LAN_KICK=1; no game starts): once a guest is in the
// waiting room and synchronized, the host uses the remove-player cell of its
// row (OnRemovePlayerCell 0x48c8b0: CNetSession::KillPlayer 0x471810 ->
// SendKillPlayer 0x471800), logs the slots a few rounds later and closes the
// waiting room with Cancel (OnCancel 0x48c550 ->
// CMenuSharedData::RequestLeaveSession 0x4672e0: back to the connection
// dialog). True until then.
bool HostKick(LanState& s, game::CGameLaunchDialog* dialog) {
    constexpr int kRoundsAfter = 4;
    if (s.kickStage == 0) {
        const std::vector<LanPlayerState> players = PlayerStates();
        const int own = LocalPlayerRow(dialog);
        for (std::uint32_t row = 0; row < kLaunchRows; ++row) {
            const std::int32_t player = dialog->PlayerIdForRow(row);
            if (player == kNoPlayer || static_cast<int>(row) == own || players[player].filled == 0 ||
                players[player].value58 != 0) {
                continue;
            }
            LogSlotTypes(dialog, "before the kick");
            S3RE_LOG("lan: host: kick: remove player on row %u", row);
            s.inKick = true;
            dialog->OnRemovePlayerCell(0, row, 0);
            s.inKick = false;
            s.kickStage = 1;
            break;
        }
        return true;
    }
    if (s.kickStage++ < kRoundsAfter) {
        return true;
    }
    LogSlotTypes(dialog, "after the kick");
    S3RE_LOG("lan: host: kick: clicking Cancel");
    s.step = Step::Done;
    Click(&dialog->cancel_button);
    return true;
}

// Steps 4 and 5 in the waiting room.
void DriveWaitingRoom(LanState& s, game::CGameLaunchDialog* dialog) {
    const char* role = s.role == Role::Host ? "host" : "join";
    if (!s.loggedSettings) {
        s.loggedSettings = true;
        LogSettings(role);
    }
    if (s.warp && !s.warpDone && s.role == Role::Host) {
        s.warpDone = true;
        S3RE_LOG("lan: host: clicking the warp button");
        Click(&dialog->warp_button);
        S3RE_LOG("lan: host: the warp click returned");
        return;
    }
    if (s.kick && s.role == Role::Host) {
        HostKick(s, dialog);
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
                dialog->OnReadyCell(0, static_cast<std::uint32_t>(row), 0);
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
                const std::int32_t player = dialog->PlayerIdForRow(row);
                if (player != kNoPlayer && Settings().PlayerSetup(player)->type == 0) {
                    S3RE_LOG("lan: host: open slot: closing row %u (player %u)", row, player);
                    dialog->OnCloseSlotCell(0, row, 0);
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
    Click(&dialog->start_button);
    S3RE_LOG("lan: host: the Start click returned");
}

// Steps 2 and 3 on the connection dialog.
// Every kHeartbeatMilliseconds a "lan: heartbeat" line with the tooling's
// step and what it waits on, so a run that stalls says where.
constexpr std::uint32_t kHeartbeatMilliseconds = 10000;

bool Busy(const game::MenuSharedData* shared) {
    return shared->busy != 0;
}

std::uint32_t SessionCount(const game::MenuSharedData* shared) {
    return shared->sessions->Plain()->length;
}

void LogHeartbeat(const LanState& s, const game::menus::CDrawThread* thread) {
    const std::string screenClass = ClassNameOf(thread->current_screen);
    if (screenClass == "CConnectionDialog") {
        const game::MenuSharedData* const shared = static_cast<const game::CConnectionDialog*>(thread->current_screen)->shared;
        S3RE_LOG("lan: heartbeat: step %d, menu state %u, modal depth %u, message box %u; connection dialog: "
                 "net state %u, busy %u, sessions %u",
                 static_cast<int>(s.step), thread->menuState, thread->modal_depth, thread->unk134,
                 static_cast<std::uint32_t>(shared->net_state), static_cast<unsigned>(Busy(shared)),
                 SessionCount(shared));
        return;
    }
    if (s.shared != nullptr) {
        S3RE_LOG("lan: heartbeat: step %d, menu state %u, modal depth %u, message box %u, screen %s; "
                 "net state %d, request %d, processing %d, busy %u, error flag %u",
                 static_cast<int>(s.step), thread->menuState, thread->modal_depth, thread->unk134, screenClass.c_str(),
                 s.shared->net_state, s.shared->requested_state,
                 s.shared->processing_request, static_cast<unsigned>(Busy(s.shared)),
                 s.shared->error_flag);
        return;
    }
    S3RE_LOG("lan: heartbeat: step %d, menu state %u, modal depth %u, message box %u, screen %s",
             static_cast<int>(s.step), thread->menuState, thread->modal_depth, thread->unk134, screenClass.c_str());
}

void DriveConnectionDialog(LanState& s, game::CConnectionDialog* dialog) {
    game::MenuSharedData* const shared = dialog->shared;
    s.shared = shared;
    const std::uint32_t providers = shared->shortcuts->Plain()->length;
    const std::uint32_t sessions = SessionCount(shared);
    const bool busy = Busy(shared);
    switch (s.step) {
    case Step::Provider: {
        if (providers == 0 || busy) {
            return;
        }
        const int index = FindTcpIpProvider(shared);
        if (index < 0) {
            S3RE_LOG("lan: %u provider(s), none is DirectPlay TCP/IP; stopped", providers);
            s.step = Step::Done;
            return;
        }
        S3RE_LOG("lan: %u provider(s); choosing TCP/IP (index %d); name '%s', address '%s'", providers,
                 index, s.name.c_str(), s.role == Role::Join ? s.address.c_str() : "");
        dialog->provider_list->SetSelection(static_cast<std::uint32_t>(index), 1);
        dialog->OnProviderSelected(0, index);  // (the sender, the list, is not read)
        SetEditText(dialog->name_edit, s.name);
        SetEditText(dialog->address_edit, s.role == Role::Join ? s.address : std::string());
        s.step = s.role == Role::Host ? Step::HostNewGame : Step::JoinSearch;
        return;
    }
    case Step::HostNewGame:
        if (busy) {
            return;
        }
        S3RE_LOG("lan: host: clicking New Game (net state %u)", static_cast<std::uint32_t>(shared->net_state));
        s.step = Step::HostSetupOk;
        Click(dialog->new_game_button);
        return;
    case Step::JoinSearch:
        if (busy) {
            return;
        }
        S3RE_LOG("lan: join: clicking Search for games (net state %u)", static_cast<std::uint32_t>(shared->net_state));
        s.step = Step::JoinSelect;
        Click(dialog->search_button);
        return;
    case Step::JoinSelect: {
        if (sessions == 0 || busy) {
            return;
        }
        S3RE_LOG("lan: join: %u session(s) found; selecting the first", sessions);
        dialog->game_list->SetSelection(0, 1);
        dialog->OnGameSelected(0, 0);
        s.step = Step::JoinClick;  // Join once the selection's request is done (busy: a message box)
        return;
    }
    case Step::JoinClick: {
        if (busy) {
            return;
        }
        S3RE_LOG("lan: join: clicking Join Game (net state %u)", static_cast<std::uint32_t>(shared->net_state));
        s.step = Step::Waiting;
        Click(dialog->join_button);
        S3RE_LOG("lan: join: the Join Game click returned (net state %u)", static_cast<std::uint32_t>(shared->net_state));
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

template <typename Control>
void ClickControlMiddle(const char* what, const Control& control) {
    const PixelRect r = ControlRect(reinterpret_cast<std::uintptr_t>(&control));
    const int x = (r.left + r.right) / 2;
    const int y = (r.top + r.bottom) / 2;
    S3RE_LOG("lan: host: setup teams: %s at %d,%d", what, x, y);
    InjectClick(x, y, false);
}

void LogSetupTeams(const game::CGameSetupDialog* dialog) {
    const game::ui::CListBox& list = dialog->team_setup_dropdown.list;
    S3RE_LOG("lan: host: setup teams: team count %u, list items %u, selection %d, list disabled %u",
             static_cast<std::uint32_t>(dialog->shown_team_count), list.items.length, list.selection, list.disabled);
}

bool DriveSetupTeams(LanState& s, game::menus::CDrawThread* thread, game::CGameSetupDialog* dialog) {
    const game::CDropdown& dropdown = dialog->team_setup_dropdown;
    const auto list = reinterpret_cast<std::uintptr_t>(static_cast<const game::ui::CListBox*>(&dropdown.list));
    const game::CUpDown& updown = dialog->team_count_updown;
    int x = 0;
    int y = 0;
    LogSetupTeams(dialog);
    switch (s.setupTeamsStage++) {
        case 0:
            LogMenuScreen(thread, "lan-setup");
            ClickControlMiddle("team setup arrow", dropdown.arrow);
            return false;
        case 1:
            LogMenuScreen(thread, "lan-setup-dropdown");
            ListBoxLineCenter(list, 1, &x, &y);
            S3RE_LOG("lan: host: setup teams: drop list line 1 at %d,%d", x, y);
            InjectClick(x, y, false);
            return false;
        case 2:
            LogMenuScreen(thread, "lan-setup-teams");
            ClickControlMiddle("team count up", updown.up);
            return false;
        case 3:
            LogMenuScreen(thread, "lan-setup-teams-up");
            ClickControlMiddle("team count up", updown.up);
            return false;
        case 4:
            LogMenuScreen(thread, "lan-setup-teams-up2");
            ClickControlMiddle("team count down", updown.down);
            return false;
        case 5:
            LogMenuScreen(thread, "lan-setup-teams-down");
            ClickControlMiddle("team setup arrow", dropdown.arrow);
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
        s.kick = EnvironmentText("S3RE_LAN_KICK") == "1";
        s.clan = EnvironmentText("S3RE_LAN_CLAN") == "1";
    }
    if (s.role == Role::Off) {
        return;
    }
    game::ui::CDialog* const screen = thread->current_screen;
    if (thread->menuState != s.lastState || screen != s.lastScreen) {
        S3RE_LOG("lan: menu state %u, screen %s", thread->menuState,
                 ClassNameOf(thread->current_screen).c_str());
        s.lastState = thread->menuState;
        s.lastScreen = screen;
        s.frames = 0;
    }
    if (TickClock() - s.lastHeartbeat >= kHeartbeatMilliseconds) {
        s.lastHeartbeat = TickClock();
        LogHeartbeat(s, thread);
    }
    if (s.step == Step::Done) {
        return;
    }
    const bool messageBox = thread->unk134 != 0 && thread->message_box != 0;
    if (messageBox && s.inKick) {
        // "Really kick this player?": yes.
        const game::CMessageBox* const box = thread->message_box;
        if (box->ok_button != nullptr && ++s.cellBoxFrames >= kSettleFrames) {
            s.cellBoxFrames = 0;
            S3RE_LOG("lan: host: kick: message box \"%s\"; clicking its first button", MessageBoxText(box).c_str());
            Click(box->ok_button);
        }
        return;
    }
    if (messageBox && s.inCells) {
        // A report of a cell (a lobby ladder game refuses to close or fill
        // slots: text 0x90138, one OK button): confirmed, as a person
        // would; the cell's code goes on (OnRemovePlayerCell then still
        // tells the lobby, UpdateGameGroup). A question (two buttons) is
        // left alone.
        const game::CMessageBox* const box = thread->message_box;
        if (box->cancel_button == nullptr && box->ok_button != nullptr &&
            ++s.cellBoxFrames >= kSettleFrames) {
            s.cellBoxFrames = 0;
            S3RE_LOG("lan: host: cells: message box \"%s\"; clicking its button", MessageBoxText(box).c_str());
            Click(box->ok_button);
        }
        return;
    }
    if (messageBox) {
        if (!s.loggedBox) {
            const bool connection = ClassNameOf(thread->current_screen) == "CConnectionDialog";
            S3RE_LOG("lan: a message box is shown (menu state %u, step %d%s%u): \"%s\"; left alone",
                     thread->menuState, static_cast<int>(s.step), connection ? ", connection dialog busy " : ", ",
                     connection ? static_cast<unsigned>(Busy(static_cast<const game::CConnectionDialog*>(screen)->shared)) : 0u,
                     MessageBoxText(thread->message_box).c_str());
            s.loggedBox = true;
        }
        s.frames = 0;
        return;
    }
    s.loggedBox = false;
    if (thread->menuState == kStateVideo && s.step == Step::MainMenu) {
        if (++s.frames == kSettleFrames) {
            S3RE_LOG("lan: skipping the video");
            thread->OnVideoFinished();
        }
        return;
    }
    if (s.step == Step::HostSetupOk && thread->modal_depth == 1 && screen != nullptr) {
        if (++s.modalFrames < kSettleFrames) {
            return;
        }
        s.modalFrames = 0;
        if (auto* const dialog = ModalDialog<game::CMapSelectDialog>(screen, "CMapSelectDialog"); dialog != nullptr) {
            S3RE_LOG("lan: host: map selection: the random map with seed %s, clicking OK", kRandomMapSeed);
            SetEditText(&dialog->seed_edit, kRandomMapSeed);
            Click(&dialog->ok_button);
            S3RE_LOG("lan: host: the map selection's OK click returned (modal depth %d)", thread->modal_depth);
        } else {
            S3RE_LOG("lan: host: a modal dialog that is not the map selection (%s); left alone",
                     ClassNameOf(thread->current_screen->captured).c_str());
        }
        return;
    }
    const bool idle = thread->modal_depth == 0 && screen != 0;
    if (!idle || ++s.frames < kSettleFrames) {
        return;
    }
    s.frames = 0;
    const std::string screenClass = ClassNameOf(thread->current_screen);
    if (s.step == Step::MainMenu) {
        if (thread->menuState == kStateMainMenu && screenClass == "CMainMenu") {
            S3RE_LOG("lan: main menu: clicking LAN");
            s.step = Step::Provider;
            Click(&static_cast<game::CMainMenu*>(screen)->lan_button);
        }
        return;
    }
    if (screenClass == "CConnectionDialog") {
        DriveConnectionDialog(s, static_cast<game::CConnectionDialog*>(screen));
        return;
    }
    if (s.step == Step::HostSetupOk && screenClass == "CGameSetupDialog") {
        auto* const setup = static_cast<game::CGameSetupDialog*>(screen);
        if (s.setupTeams && !DriveSetupTeams(s, thread, setup)) {
            return;  // one stage per settled frame batch
        }
        if (s.computersWanted > 0) {
            AddComputerPlayers(s, setup);
        }
        if (s.openSlot) {
            AddOpenSlot(setup);
        }
        if (s.humansWanted > 2) {
            AddHumanPlayers(s, setup);
        }
        if (s.clan) {
            // The players get their teams by clan (FindTeamForClan 0x433a90): without
            // the lobby every clan is 0, so the guest needs an open slot in team 0.
            S3RE_LOG("lan: host: game setup dialog: the clan button");
            Click(&setup->clan_button);
        }
        S3RE_LOG("lan: host: game setup dialog: clicking OK (its default map)");
        s.step = Step::Waiting;
        Click(&setup->ok_button);
        S3RE_LOG("lan: host: the OK click returned (menu state %u)", thread->menuState);
        return;
    }
    if ((s.step == Step::Waiting || s.step == Step::Launch) && screenClass == "CGameLaunchDialog") {
        s.step = Step::Launch;
        DriveWaitingRoom(s, static_cast<game::CGameLaunchDialog*>(screen));
    }
}

namespace {

// The menu-hang watchdog of --stay-active: the menus' Update stamps the time
// on every call; a thread of ours logs every thread's stack (crash_log.cpp,
// "menu-hang:") when no call came for kMenuHangSeconds, up to three times,
// so a time-out of a LAN run says where the menus wait.
constexpr std::uint32_t kMenuHangSeconds = 20;
std::atomic<std::uint32_t> g_lastMenuStep{0};

void MenuHangWatchdog() {
    int dumps = 0;
    std::uint32_t lastDumpedStep = 0;
    while (dumps < 3) {
        PauseThisThread(1000);
        // Once a game runs, the menus' Update stops on purpose.
        if (game::g_gameTick != 0) {
            return;
        }
        const std::uint32_t last = g_lastMenuStep.load();
        if (last != lastDumpedStep && TickClock() - last > kMenuHangSeconds * 1000) {
            S3RE_LOG("menu-hang: the menus' Update was not called for %lu s; the threads' stacks:",
                     static_cast<unsigned long>((TickClock() - last) / 1000));
            crash::LogAllThreadStacks("menu-hang");
            lastDumpedStep = last;
            ++dumps;
        }
    }
}

}  // namespace

void KeepMenusStepping(game::menus::CDrawThread* thread) {
    static const bool enabled = EnvironmentText("S3RE_STAY_ACTIVE") == "1";
    static int lastActive = -1;
    if (!enabled) {
        return;
    }
    if (g_lastMenuStep.exchange(TickClock()) == 0) {
        RunAside(&MenuHangWatchdog);
    }
    if (thread->wait_inactive != 0) {
        S3RE_LOG("stay-active: the menus' draw thread keeps stepping while the game is inactive");
        thread->wait_inactive = 0;
    }
    using IsActiveFn = std::uint32_t(__fastcall*)(const void* app, void* edx);
    const auto* const app = game::g_app.get();
    const int active =
        app != nullptr ? static_cast<std::uint8_t>(reinterpret_cast<IsActiveFn>(kAppIsActive)(app, nullptr)) : -1;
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

#if S3RE_WITH_TESTS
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
        S3RE_EXPECT_EQ(reinterpret_cast<const std::uint32_t*>(vtable)[10], static_cast<std::uint32_t>(kBaseOnActivate));
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::tooling
