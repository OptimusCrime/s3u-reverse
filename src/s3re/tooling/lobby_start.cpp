// Lobby tooling: pointing the game at our own lobby server and logging on
// without a person, for the lobby / multiplayer checks
// (docs/lobby_server_plan.md, protocol: re/lobby_protocol.md).
//
// Tooling, not a reimplementation. Everything here also runs in original
// mode (`s3re_launcher --original`), and it only calls the game's own code
// through its addresses, so the original and our build go through the same
// functions (ours or the original, whichever is installed).
//
// --lobby-server HOST:PORT (S3RE_LOBBY_SERVER): the client learns its index
// servers from the value names of HKLM\...\Siedler3\1.0\Index Server, read
// once at startup by GameConfig::ReadSettings 0x40d700 into the
// configuration's WCValOrderedVector<String> at +0x3c (default
// siedler3svr.bluebyte.de:3344 when there is none). Its two readers
// (CMenuSharedData::ConnectToLobby 0x4676e0, which hands the list to
// CLobbyClient, and the console's enter-state code) only read it later, and
// nothing writes it back to the registry. So the hook on ReadSettings
// (S3RE_HOOK_ALWAYS: our ReadSettings, or the original in original mode)
// replaces the list after the call with the one given entry, through the
// game's own vector code (resize(0) 0x40a580, length 0, insertAt 0x4148a0,
// as ReadSettings fills it). Registry and hosts file stay untouched. The
// text is parsed by the game like a registry entry (CSocketAddress: host
// before the ':', atoi of the port; a host name is resolved later).
//
// --lobby-logon NAME [--lobby-password TEXT] (S3RE_LOBBY_LOGON,
// S3RE_LOBBY_PASSWORD; default password empty): clicks what a player clicks,
// from the menu thread's per-frame Update (hook in savegame_start.cpp):
//   0. a video (the intro, menu state 10) is skipped after kSettleFrames
//      frames with Menus::CDrawThread::OnVideoFinished 0x497c40, what
//      OnKeyDown 0x494210 does for any key in that state;
//   1. main menu (menu state 0, no message box, no modal dialog), after
//      kSettleFrames frames: CButton::Click 0x41a9b0 on the main menu's
//      Internet button (CMainMenu +0x4d4; its functor runs
//      CMainMenu::OnInternetButton 0x4760b0: DirectPlay and serial checks,
//      then PostCommand(8), which OnMainMenuResult 0x494990 turns into a
//      new CLogonDialog in menu state 6);
//   2. logon dialog (state 6): the dialog asks "first logon?" (text
//      0x9010d, a yes/no message box run by CLogonDialog::OnPoll 0x439c20
//      when the configuration's FirstLogon is set; yes would open the
//      create-player dialog): answered with the box's second button
//      (CMessageBox +0xcc, command 2), as a person who already has a
//      player would. Then, after kSettleFrames frames without a message
//      box: CEditControl::SetText 0x418b40 on the name (+0x1bc) and
//      password (+0x24c) edits, and Click on the log-on button (+0x370,
//      text 0x900a1, the dialog's default button; its functor is
//      CLogonDialog::LogOn 0x43a130, which takes the serial from the
//      configuration and runs the CLogonStatusDialog that talks to the
//      index server). The other button sharing LogOn (+0x2dc) would open
//      the create-player dialog first.
//   Anything else (a message box on the main menu, e.g. the serial prompt
//   or "DirectPlay is missing") is logged and left for a person: the
//   tooling never types or answers a serial prompt.
// Every menu state change is logged ("lobby-logon: menu state N").
//
// --lobby-chat TEXT (S3RE_LOBBY_CHAT; needs --lobby-logon): goes on in the
// lobby (menu state 7, the screen a Menus::priv::CLobbyDialog) as a player
// would, each step after kSettleFrames idle frames and only once the
// previous step's answer from the server is on the screen:
//   3. Click on the zones button (+0x1044; its functor is
//      CLobbyDialog_OnZoneButton 0x4424a0: lobby manager state 2, joins
//      group 2);
//   4. when the zone list (+0x5d8c, the subgroups of group 2, filled by
//      CLobbyDialog::OnIdle 0x4465e0) has entries: the zone list's cell
//      functor CLobbyDialog::OnRoomListCell 0x442a30 for the first zone
//      (JoinStateGroup: joins the zone);
//   5. when the channel list (+0x5da8, the zone's subgroups) has entries:
//      CLobbyDialog_JoinGroupAt 0x442c90 for the first channel (manager
//      state 3, joins the channel);
//   6. when the manager (shared data +0x164) is in state 3 and the member
//      list (+0x5dfc) shows at least one other member besides us: TEXT
//      into the chat edit (+0x2a5c) and CLobbyDialog::OnSendChat 0x443de0
//      (what the send button and Enter do), once.
// --lobby-host (S3RE_LOBBY_HOST=1): after step 6 (or without a chat line,
// once in the channel):
//   7. CLobbyDialog::OnNewGame 0x443340 (the New Game button's handler:
//      PostCommand(12) unless the net thread is busy), which opens the game
//      setup; from there the LAN host tooling goes on (role "lobbyhost":
//      the map selection, the setup's OK, the waiting room;
//      tooling/lan_start.cpp).
// --lobby-join (S3RE_LOBBY_JOIN=1): after step 6 (or without a chat line,
// once in the channel):
//   7. when the channel's game list (+0x5dc4, filled by OnIdle from the
//      channel's subgroups) has a game: CLobbyDialog::OnJoinGame 0x4435f0
//      for the first (the game list's join; it checks the build info and
//      asks the net thread to join the host's DirectPlay session, then
//      opens the waiting room); the waiting room is the LAN joiner's
//      tooling (role "lobbyjoin", tooling/lan_start.cpp).
// --lobby-patch (S3RE_LOBBY_PATCH=1; with --lobby-logon, for an index
// server that offers patches, tools/check_lobby.py --patch): after the
// log-on click, in the logon status dialog (still menu state 6):
//   3. the question whether to download the update (text 0x90064, a yes/no
//      box of CLogonStatusDialog::OnPoll 0x43adb0) is answered yes (the
//      box's first button, +0xc8): CLogonStatusDialog::RunDownloadDialog
//      0x43bed0 runs the CDownloadDialog and its CFTPThread;
//   4. every later message box (the download dialog's error report,
//      CDownloadDialog::OnPoll 0x43d1e0) is confirmed with its first
//      button, as a person would; the download dialog and the logon
//      status dialog close (RunDownloadDialog: Close(1) after an error,
//      Close(11) after success, which quits the menus), and the steps end
//      when the logon dialog is idle again (or the main menu is shown).
//   Each box's text (its CStaticText +0xc4, the text +0x28) is logged
//   ("lobby-patch:"). The
//   download is kept out of the game folder and never registered (and so
//   never run) by --ftp-dir (ftp_redirect.cpp).
// --lobby-logon-plan LIST (S3RE_LOBBY_LOGON_PLAN; with --lobby-logon, for a
// server with the matching -logon-plan, tools/check_lobby.py --logon-plan):
// before the log-on of step 2, the comma-separated attempts of the list,
// each on the idle logon dialog (from the main menu: Internet again):
//   reject-char   CEditControl::OnChar 0x419280 on the name edit with 0xE4
//                 (a non-ASCII character the edit refuses: its rejected
//                 functor Lobby_ShowMessage90159 0x439f40 shows text
//                 0x90159); the box confirmed;
//   cancel        Click on the dialog's third button (+0x404, its functor
//                 CLogonDialog::OnCancel 0x439f30: Lobby_ForgetLogin(1),
//                 the main menu);
//   status-cancel name and password, the log-on click; in the logon status
//                 dialog (for a server that holds the attempt), after
//                 kStatusCancelMillis Click on its Cancel button (+0x158;
//                 CLogonStatusDialog::OnCancel 0x43ada0 -> Close(1));
//   error         name and password, the log-on click (for a server that
//                 refuses the attempt); every message box confirmed;
//   create        the dialog's first button (+0x2dc, LogOn with the
//                 create-player dialog first): in the modal
//                 CCreatePlayerDialog (constructor 0x43bf90) OK (+0x344,
//                 OnConfirm 0x43c670) with the edits as shown (the name
//                 is the logon dialog's, SetNameText 0x43c440; no
//                 password: text 0x90071), with the name set again, with
//                 a repetition that differs (0x90072), each box
//                 confirmed, then with the password repeated; the logon
//                 goes on as a new player (logon flag bit 1). Last in the
//                 list: the logon it makes is the run's.
// The steps log as "lobby-plan: ..." (with each box's text). The
// configuration changes in memory only (Lobby_ForgetLogin's and the new
// player's SetLobbyLogin, FirstLogon); nothing calls WriteSettings on
// these paths (its callers: SetSerial, the console's exit), the runs end
// by --exit-after-seconds (TerminateProcess), and check_lobby.py runs them
// with --registry-guard (registry_guard.cpp) and compares the registry
// before and after.
// --lobby-script FILE (S3RE_LOBBY_SCRIPT): after step 6 (or without a chat
// line, once in the channel), the script's steps (lobby_script.cpp), then
// --lobby-host / --lobby-join if given.
// The steps log as "lobby-chat: ...". A screen that is not the lobby
// dialog, or a manager error, stops them.

#include "game/call.h"
#include "system/environment_variables.h"
#include "tooling/lobby_start.h"

#include "tooling/dialog_class.h"
#include "tooling/lobby_script.h"
#include "tooling/menu_controls.h"

#include "game/framework/game_config_registry.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/lobby_dialog_layout.h"
#include "game/ui/lobby_dialog_methods.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/ui/lobby_small_dialogs_layout.h"
#include "game/ui/menu_dialogs_layout.h"
#include "game/ui/menu_draw_thread_methods.h"
#include "game/ui/menus_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "log.h"
#include "tooling/tool_time.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::tooling {

namespace {

using msvc6::String;

S3RE_CODE_CONSTANT std::uintptr_t kVectorResize = S3RE_CODE(0x0040a580, StringVector_Resize);    // WCValVector<String>::resize
S3RE_CODE_CONSTANT std::uintptr_t kVectorInsertAt = S3RE_CODE(0x004148a0, StringVector_InsertAt);  // WCValOrderedVector<String>::insertAt

using ResizeFn = void(__fastcall*)(watcom::VectorBase* self, void* edx, std::uint32_t capacity);
using InsertAtFn = std::uint32_t(__fastcall*)(watcom::VectorBase* self, void* edx, std::uint32_t index, const String* text);

// Menu states (Menus::CDrawThread +0x104).
constexpr std::uint32_t kStateMainMenu = 0;
constexpr std::uint32_t kStateLogon = 6;
constexpr std::uint32_t kStateVideo = 10;
constexpr std::uint32_t kStateLobby = 7;


// CLobbyManager::state in a channel.
constexpr std::uint32_t kManagerStateChat = 3;

// Frames to wait on a screen before clicking (the menus are up and idle).
constexpr int kSettleFrames = 20;

constexpr unsigned char kRejectedChar = 0xe4;         // a non-ASCII letter: the logon edits refuse it
constexpr std::uint32_t kStatusCancelMillis = 3000;

std::string EnvironmentText(const char* name) {
    char value[256] = {};
    const std::uint32_t length = LauncherOption(name, value, sizeof(value));
    return (length > 0 && length < sizeof(value)) ? std::string(value, length) : std::string();
}

// --- --lobby-server --------------------------------------------------------

void __fastcall GameConfig_ReadSettingsWithTooling(game::GameConfig* self, void* edx);

}  // namespace

void ReplaceIndexServers(watcom::VectorBase* servers, const char* server) {
    reinterpret_cast<ResizeFn>(kVectorResize)(servers, nullptr, 0);
    servers->length = 0;
    reinterpret_cast<InsertAtFn>(kVectorInsertAt)(servers, nullptr, servers->length, GameText(server).get());
}

namespace {

void __fastcall GameConfig_ReadSettingsWithTooling(game::GameConfig* self, void* edx) {
    if (hooks::OriginalMode()) {
        game::config_registry::Original_GameConfig_ReadSettings(self, edx);
    } else {
        game::config_registry::GameConfig_ReadSettings(self, edx);
    }
    const std::string server = EnvironmentText("S3RE_LOBBY_SERVER");
    if (!server.empty()) {
        auto* servers = &self->index_servers;
        S3RE_LOG("lobby-server: index server list (%u entries from the registry or the default) "
                 "replaced by %s",
                 servers->length, server.c_str());
        ReplaceIndexServers(servers, server.c_str());
    }
}

// --- --lobby-logon -----------------------------------------------------------

enum class Step {
    Off, MainMenu, LogonDialog, Patch, LobbyZones, LobbyZone, LobbyChannel, LobbyChat, LobbyScript, LobbyNewGame, LobbyJoinGame, Done
};

struct LogonState {
    bool initialized = false;
    Step step = Step::Off;
    std::string name;
    std::string password;
    std::string chat;
    bool host = false;  // --lobby-host
    bool join = false;  // --lobby-join
    bool patch = false;  // --lobby-patch
    int boxes = 0;       // message boxes answered in the patch steps
    // --lobby-logon-plan
    std::vector<std::string> plan;
    std::size_t planNext = 0;
    std::string action;   // the plan step under way (empty: none)
    std::uint32_t actionStart = 0;
    bool statusCancelled = false;
    int createStage = 0;  // the create-player dialog's OK clicks so far
    int planFrames = 0;
    int frames = 0;  // frames waited on the current screen
    std::uint32_t lastState = 0xffffffffu;
};

LogonState g_logon;  // only touched by the menu thread

// --lobby-chat: steps 3..6 (header comment), on the lobby dialog.
void DriveLobbyChat(LogonState& s, game::menus::CDrawThread* thread, bool idle) {
    if (thread->menuState != kStateLobby || !idle) {
        s.frames = 0;
        return;
    }
    if (const std::string screen = ClassNameOf(thread->current_screen); screen != "CLobbyDialog") {
        S3RE_LOG("lobby-chat: the screen in menu state %u is not the lobby dialog (%s); stopped",
                 thread->menuState, screen.c_str());
        s.step = Step::Done;
        return;
    }
    auto* const dialog = static_cast<game::CLobbyDialog*>(thread->current_screen);
    const std::uint32_t rooms = dialog->zones.Plain()->length;
    const std::uint32_t channels = dialog->channels.Plain()->length;
    const std::uint32_t games = dialog->games.Plain()->length;
    const std::uint32_t players = dialog->players.Plain()->length;
    const std::uint32_t managerState = dialog->shared->lobby_manager->state;
    bool ready = false;
    switch (s.step) {
    case Step::LobbyZones: ready = true; break;
    case Step::LobbyZone: ready = rooms > 0; break;
    case Step::LobbyChannel: ready = channels > 0; break;
    case Step::LobbyChat: ready = managerState == kManagerStateChat && players >= 2; break;
    case Step::LobbyNewGame: ready = managerState == kManagerStateChat; break;
    case Step::LobbyJoinGame: ready = managerState == kManagerStateChat && games > 0; break;
    default: return;
    }
    if (!ready || ++s.frames < kSettleFrames) {
        return;
    }
    s.frames = 0;
    switch (s.step) {
    case Step::LobbyZones:
        S3RE_LOG("lobby-chat: lobby (manager state %u): clicking the zones button", managerState);
        s.step = Step::LobbyZone;
        Click(&dialog->zone_buttons[1]);
        break;
    case Step::LobbyZone:
        S3RE_LOG("lobby-chat: %u zone(s) shown; choosing the first", rooms);
        s.step = Step::LobbyChannel;
        dialog->OnRoomListCell(0, 0);
        break;
    case Step::LobbyChannel:
        S3RE_LOG("lobby-chat: %u channel(s) shown; joining the first", channels);
        s.step = Step::LobbyChat;
        dialog->JoinGroupAt(0, 0);
        break;
    case Step::LobbyChat:
        s.step = LobbyScriptGiven() ? Step::LobbyScript
                 : s.host           ? Step::LobbyNewGame
                 : s.join           ? Step::LobbyJoinGame
                                    : Step::Done;
        if (s.chat.empty()) {
            S3RE_LOG("lobby-chat: in the channel with %u member(s)", players);
            break;
        }
        S3RE_LOG("lobby-chat: in the channel with %u member(s); sending '%s'", players, s.chat.c_str());
        SetEditText(&dialog->chat_edit, s.chat);
        dialog->OnSendChat(nullptr);
        S3RE_LOG("lobby-chat: sent");
        break;
    case Step::LobbyNewGame:
        // The rest (map selection, setup OK, waiting room) is the LAN
        // host's tooling (lan_start.cpp, role "lobbyhost").
        S3RE_LOG("lobby-host: in the channel (manager state %u): clicking New Game", managerState);
        s.step = Step::Done;
        dialog->ShowLobbyMessage(0);  // (posts the command that opens the game setup)
        S3RE_LOG("lobby-host: the New Game click returned (menu state %u)", thread->menuState);
        break;
    case Step::LobbyJoinGame:
        S3RE_LOG("lobby-join: %u game(s) in the channel; joining the first", games);
        s.step = Step::Done;
        dialog->OnJoinGame(0, 0);
        S3RE_LOG("lobby-join: the join returned (menu state %u)", thread->menuState);
        break;
    default:
        break;
    }
}

// A message box's text on one line.
std::string BoxText(const game::CMessageBox* box) {
    std::string out = MessageBoxText(box);
    for (char& c : out) {
        if (c == '\n' || c == '\r') {
            c = ' ';
        }
    }
    return out;
}

// --lobby-patch: steps 3 and 4 (header comment), from the logon click on.
void DrivePatchDownload(LogonState& s, game::menus::CDrawThread* thread, bool messageBox, bool idle) {
    if (thread->menuState == kStateMainMenu || (thread->menuState == kStateLogon && idle && s.boxes > 0)) {
        if (++s.frames < kSettleFrames) {
            return;
        }
        S3RE_LOG("lobby-patch: %s after %d message box(es); done",
                 thread->menuState == kStateMainMenu ? "in the main menu" : "back in the logon dialog", s.boxes);
        s.step = Step::Done;
        return;
    }
    if (!messageBox) {
        s.frames = 0;
        return;
    }
    if (++s.frames < kSettleFrames) {
        return;
    }
    s.frames = 0;
    const game::CMessageBox* const box = thread->message_box;
    game::CButton* const first = box->ok_button;
    game::CButton* const second = box->cancel_button;
    ++s.boxes;
    S3RE_LOG("lobby-patch: message box %d in menu state %u (%s): '%s'; clicking its first button", s.boxes,
             thread->menuState, second != nullptr ? "two buttons" : "one button", BoxText(box).c_str());
    if (first != nullptr) {
        Click(first);
    }
}

std::vector<std::string> SplitList(const std::string& text) {
    std::vector<std::string> items;
    std::size_t start = 0;
    while (start <= text.size()) {
        const std::size_t comma = text.find(',', start);
        const std::string item = text.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
        if (!item.empty()) {
            items.push_back(item);
        }
        if (comma == std::string::npos) {
            break;
        }
        start = comma + 1;
    }
    return items;
}

// The create-player dialog's next OK click (stages 0..3; see the header).
void CreatePlayerStage(LogonState& s, game::CCreatePlayerDialog* created) {
    const int stage = s.createStage++;
    switch (stage) {
    case 0:
        S3RE_LOG("lobby-plan: create: OK with every edit empty");
        break;
    case 1:
        S3RE_LOG("lobby-plan: create: OK with the name only");
        SetEditText(&created->name_edit, s.name);
        break;
    case 2:
        S3RE_LOG("lobby-plan: create: OK with a repetition that differs");
        SetEditText(&created->password_edit, s.password.empty() ? "secret" : s.password);
        SetEditText(&created->repeat_edit, "different");
        break;
    default:
        S3RE_LOG("lobby-plan: create: OK with the password repeated");
        SetEditText(&created->repeat_edit, s.password.empty() ? "secret" : s.password);
        break;
    }
    Click(&created->ok_button);
    S3RE_LOG("lobby-plan: create: the OK click returned");
}

// Inside a plan step (nested in its modal dialogs and boxes): the boxes
// confirmed, the status dialog cancelled, the create-player dialog filled.
void DrivePlanAction(LogonState& s, game::menus::CDrawThread* thread, bool messageBox) {
    if (messageBox) {
        if (++s.planFrames < kSettleFrames) {
            return;
        }
        s.planFrames = 0;
        const game::CMessageBox* const box = thread->message_box;
        game::CButton* const first = box->ok_button;
        game::CButton* const second = box->cancel_button;
        // A question is answered with its second button, as the logon
        // does (lobby-logon), a report confirmed.
        S3RE_LOG("lobby-plan: %s: message box in menu state %u (%s): '%s'; clicking its %s button", s.action.c_str(),
                 thread->menuState, second != nullptr ? "two buttons" : "one button", BoxText(box).c_str(),
                 second != nullptr ? "second" : "first");
        Click(second != nullptr ? second : first);
        return;
    }
    if (s.action == "status-cancel" && !s.statusCancelled) {
        auto* const status = ModalDialog<game::CLogonStatusDialog>(thread->current_screen, "CLogonStatusDialog");
        if (status != nullptr && TickClock() - s.actionStart >= kStatusCancelMillis) {
            s.statusCancelled = true;
            S3RE_LOG("lobby-plan: status-cancel: clicking the logon status dialog's Cancel");
            Click(&status->cancel_button);
            S3RE_LOG("lobby-plan: status-cancel: the Cancel click returned");
        }
        return;
    }
    if (s.action == "create" && s.createStage < 4) {
        auto* const created = ModalDialog<game::CCreatePlayerDialog>(thread->current_screen, "CCreatePlayerDialog");
        if (created == nullptr || thread->modal_depth == 0) {
            s.planFrames = 0;
            return;
        }
        if (++s.planFrames < kSettleFrames) {
            return;
        }
        s.planFrames = 0;
        CreatePlayerStage(s, created);
    }
}

// --lobby-logon-plan on the idle logon dialog: the next step. False when
// the plan is done (the normal log-on follows).
bool StartPlanStep(LogonState& s, game::menus::CDrawThread* thread) {
    if (s.planNext >= s.plan.size()) {
        return false;
    }
    auto* const dialog = static_cast<game::CLogonDialog*>(thread->current_screen);
    const std::string step = s.plan[s.planNext++];
    s.action = step;
    s.actionStart = TickClock();
    s.statusCancelled = false;
    s.createStage = 0;
    s.planFrames = 0;
    S3RE_LOG("lobby-plan: step %u: %s", static_cast<unsigned>(s.planNext), step.c_str());
    if (step == "reject-char") {
        const bool handled = TypeInto(&dialog->name_edit, kRejectedChar);
        S3RE_LOG("lobby-plan: reject-char: OnChar returned %u", handled ? 1u : 0u);
    } else if (step == "cancel") {
        Click(&dialog->cancel_button);
        S3RE_LOG("lobby-plan: cancel: the click returned (menu state %u)", thread->menuState);
    } else if (step == "status-cancel" || step == "error") {
        SetEditText(&dialog->name_edit, s.name);
        SetEditText(&dialog->password_edit, s.password);
        Click(&dialog->button370);
        S3RE_LOG("lobby-plan: %s: the log-on click returned (menu state %u)", step.c_str(), thread->menuState);
    } else if (step == "create") {
        // The logon the create-player dialog leads to is the run's own.
        s.step = s.patch ? Step::Patch
                 : s.chat.empty() && !s.host && !s.join && !LobbyScriptGiven() ? Step::Done
                                                                                 : Step::LobbyZones;
        Click(&dialog->log_on_button);
        S3RE_LOG("lobby-plan: create: the click returned (menu state %u, %d OK clicks)", thread->menuState,
                 s.createStage);
    } else {
        S3RE_LOG("lobby-plan: unknown step '%s'", step.c_str());
    }
    s.action.clear();
    s.frames = 0;
    return true;
}

}  // namespace

void DriveLobbyLogon(game::menus::CDrawThread* thread) {
    LogonState& s = g_logon;
    if (!s.initialized) {
        s.initialized = true;
        s.name = EnvironmentText("S3RE_LOBBY_LOGON");
        s.password = EnvironmentText("S3RE_LOBBY_PASSWORD");
        s.chat = EnvironmentText("S3RE_LOBBY_CHAT");
        s.host = EnvironmentText("S3RE_LOBBY_HOST") == "1";
        s.join = EnvironmentText("S3RE_LOBBY_JOIN") == "1";
        s.patch = EnvironmentText("S3RE_LOBBY_PATCH") == "1";
        s.plan = SplitList(EnvironmentText("S3RE_LOBBY_LOGON_PLAN"));
        s.step = s.name.empty() ? Step::Off : Step::MainMenu;
    }
    if (s.step == Step::Off) {
        return;
    }
    if (thread->menuState != s.lastState) {
        S3RE_LOG("lobby-logon: menu state %u", thread->menuState);
        s.lastState = thread->menuState;
        s.frames = 0;
    }
    if (s.step == Step::Done) {
        return;
    }
    const bool messageBox = thread->unk134 != 0 && thread->message_box != 0;
    const bool idle = !messageBox && thread->modal_depth == 0 && thread->current_screen != 0;

    if (thread->menuState == kStateVideo) {
        if (++s.frames == kSettleFrames) {
            S3RE_LOG("lobby-logon: skipping the video (as a key press does)");
            thread->OnVideoFinished();
        }
        return;
    }

    if (!s.action.empty()) {
        DrivePlanAction(s, thread, messageBox);
        return;
    }
    if (s.step == Step::LobbyScript) {
        if (!DriveLobbyScript(thread)) {
            s.step = s.host ? Step::LobbyNewGame : s.join ? Step::LobbyJoinGame : Step::Done;
        }
        return;
    }
    if (s.step == Step::Patch) {
        DrivePatchDownload(s, thread, messageBox, idle);
        return;
    }
    if (s.step >= Step::LobbyZones) {
        DriveLobbyChat(s, thread, idle);
        return;
    }

    if (s.step == Step::MainMenu) {
        if (thread->menuState != kStateMainMenu) {
            return;
        }
        if (messageBox && s.planNext > 0) {
            // A plan step's report, shown over the main menu: confirmed.
            if (++s.frames >= kSettleFrames) {
                const game::CMessageBox* const box = thread->message_box;
                S3RE_LOG("lobby-plan: message box in the main menu: '%s'; clicking its first button",
                         BoxText(box).c_str());
                s.frames = 0;
                game::CButton* const first = box->ok_button;
                Click(first != nullptr ? first : box->cancel_button);
            }
            return;
        }
        if (messageBox) {
            S3RE_LOG("lobby-logon: a message box on the main menu; left for a person, logon stopped");
            s.step = Step::Done;
            return;
        }
        if (!idle || ++s.frames < kSettleFrames) {
            return;
        }
        S3RE_LOG("lobby-logon: main menu: clicking Internet");
        s.step = Step::LogonDialog;
        s.frames = 0;
        Click(&static_cast<game::CMainMenu*>(thread->current_screen)->internet_button);
        return;
    }

    // Step::LogonDialog
    if (thread->menuState == kStateMainMenu && s.planNext > 0) {
        // A plan step ended in the main menu: Internet again (once the menu
        // is idle; right after the Internet click it is still shown).
        if (!idle || ++s.frames < kSettleFrames) {
            if (!idle) {
                s.frames = 0;
            }
            return;
        }
        S3RE_LOG("lobby-plan: back in the main menu");
        s.step = Step::MainMenu;
        s.frames = 0;
        return;
    }
    if (thread->menuState != kStateLogon) {
        return;
    }
    if (messageBox) {
        if (game::CButton* const second = thread->message_box->cancel_button; second != nullptr) {
            S3RE_LOG("lobby-logon: logon dialog: a question (first logon?): answering with its "
                     "second button");
            s.frames = 0;
            Click(second);
        } else if (s.planNext > 0 && ++s.frames >= kSettleFrames) {
            // A box a plan step left (shown after its call returned).
            const game::CMessageBox* const box = thread->message_box;
            S3RE_LOG("lobby-plan: message box in menu state %u (one button): '%s'; clicking it", thread->menuState,
                     BoxText(box).c_str());
            s.frames = 0;
            Click(box->ok_button);
        }
        return;
    }
    if (!idle) {
        s.frames = 0;
        return;
    }
    if (++s.frames < kSettleFrames) {
        return;
    }
    if (StartPlanStep(s, thread)) {
        return;
    }
    S3RE_LOG("lobby-logon: logon dialog: name '%s', password of %u characters; clicking log on",
             s.name.c_str(), static_cast<unsigned>(s.password.size()));
    s.step = s.patch ? Step::Patch
             : s.chat.empty() && !s.host && !s.join && !LobbyScriptGiven() ? Step::Done
                                                                             : Step::LobbyZones;
    s.frames = 0;
    auto* const dialog = static_cast<game::CLogonDialog*>(thread->current_screen);
    SetEditText(&dialog->name_edit, s.name);
    SetEditText(&dialog->password_edit, s.password);
    Click(&dialog->button370);  // runs the logon status dialog modally
    S3RE_LOG("lobby-logon: the log-on click returned (menu state %u)", thread->menuState);
}

}  // namespace s3re::tooling

// The configuration's registry reader, ours (console_config_read_settings.cpp)
// or the original in original mode, then --lobby-server.
namespace s3re::game::config_registry {
S3RE_HOOK_ALWAYS(0x0040d700, GameConfig_ReadSettings, decltype(&GameConfig_ReadSettings), Original_GameConfig_ReadSettings,
                 ::s3re::tooling::GameConfig_ReadSettingsWithTooling);
}  // namespace s3re::game::config_registry

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Test: ReplaceIndexServers on a vector made by the game's own constructor.
// ---------------------------------------------------------------------------

namespace s3re::tooling {

namespace {

constexpr std::uintptr_t kStringVectorConstruct = 0x00414510;  // WCVectorBase<String>(capacity, grow)
constexpr std::uintptr_t kStringVectorDestruct = 0x00414770;   // ~WCBareVectorBase<String>

std::string EntryText(const watcom::VectorBase& v, std::uint32_t i) {
    const auto* entries = static_cast<const String*>(v.data);
    return entries[i].ptr != nullptr ? std::string(entries[i].ptr, entries[i].len) : std::string();
}

}  // namespace

S3RE_TEST(LobbyTooling_ReplaceIndexServers) {
    watcom::VectorBase servers{};
    using ConstructFn = void*(__fastcall*)(watcom::VectorBase*, void*, std::uint32_t capacity, std::uint32_t grow);
    reinterpret_cast<ConstructFn>(kStringVectorConstruct)(&servers, nullptr, 10, 5);
    servers.vtable = game::vtables::kWCValOrderedVector_String;
    for (const char* text : {"siedler3svr.bluebyte.de:3344", "10.0.0.1:1", "x:2"}) {
        reinterpret_cast<InsertAtFn>(kVectorInsertAt)(&servers, nullptr, servers.length, GameText(text).get());
    }
    S3RE_EXPECT_EQ(servers.length, 3u);
    ReplaceIndexServers(&servers, "127.0.0.1:3344");
    S3RE_EXPECT_EQ(servers.length, 1u);
    if (servers.length == 1) {
        S3RE_EXPECT(EntryText(servers, 0) == "127.0.0.1:3344");
    }
    // A second replacement (the list is read once per start; this checks the
    // old entry is released, not leaked into a longer list).
    ReplaceIndexServers(&servers, "lobby.example:4000");
    S3RE_EXPECT_EQ(servers.length, 1u);
    if (servers.length == 1) {
        S3RE_EXPECT(EntryText(servers, 0) == "lobby.example:4000");
    }
    servers.vtable = game::vtables::kWCVectorBase_String;
    using DestructFn = void(__fastcall*)(watcom::VectorBase*, void*);
    reinterpret_cast<DestructFn>(kStringVectorDestruct)(&servers, nullptr);
}

}  // namespace s3re::tooling
#endif  // S3RE_WITH_TESTS
