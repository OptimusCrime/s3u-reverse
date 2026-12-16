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
#include "tooling/lobby_start.h"

#include "tooling/lobby_script.h"

#include "game/framework/game_config_registry.h"
#include "game/globals.h"
#include "game/ui/menus_layout.h"
#include "game/vtables.h"
#include "hooks.h"
#include "log.h"
#include "msvc6/string.h"
#include "test/difftest.h"
#include "watcom/vector_base.h"

#include <windows.h>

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
S3RE_CODE_CONSTANT std::uintptr_t kButtonClick = S3RE_CODE(0x0041a9b0, CButton_Click);     // CButton::Click
S3RE_CODE_CONSTANT std::uintptr_t kEditSetText = S3RE_CODE(0x00418b40, CEditControl_SetText);     // CEditControl::SetText(const string&)
S3RE_CODE_CONSTANT std::uintptr_t kVideoFinished = S3RE_CODE(0x00497c40, MenuDrawThread_OnVideoFinished);   // Menus::CDrawThread::OnVideoFinished

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Thiscall2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);

// Menu states (Menus::CDrawThread +0x104).
constexpr std::uint32_t kStateMainMenu = 0;
constexpr std::uint32_t kStateLogon = 6;
constexpr std::uint32_t kStateVideo = 10;
constexpr std::uint32_t kStateLobby = 7;

// Offsets of the controls (constructors: CMainMenu 0x474010, CLogonDialog
// 0x438d70, CMessageBox 0x4927e0).
constexpr std::uint32_t kMainMenuInternetButton = 0x4d4;
constexpr std::uint32_t kLogonNameEdit = 0x1bc;
constexpr std::uint32_t kLogonPasswordEdit = 0x24c;
constexpr std::uint32_t kLogonButton = 0x370;
constexpr std::uint32_t kMessageBoxSecondButton = 0xcc;  // pointer; command 2
constexpr std::uint32_t kMessageBoxFirstButton = 0xc8;   // pointer; OK / yes (command 1)
constexpr std::uint32_t kMessageBoxText = 0xc4;          // CStaticText* (the shown text)
constexpr std::uint32_t kStaticTextString = 0x28;        // its std::string

// The lobby dialog (CLobbyDialog constructor 0x43e800, lobby_dialog_construct.cpp) and
// its handlers.
constexpr std::uint32_t kLobbyZonesButton = 0x1044;      // CButton: zone button for state 2
constexpr std::uint32_t kLobbyRooms = 0x5d8c;            // WCValOrderedVector<CGroup>: the zones
constexpr std::uint32_t kLobbyChannels = 0x5da8;         // WCValOrderedVector<CGroup>: the zone's channels
constexpr std::uint32_t kLobbyGames = 0x5dc4;            // WCValOrderedVector<CGroup>: the channel's games
constexpr std::uint32_t kLobbyPlayers = 0x5dfc;          // WCValOrderedVector<CPlayer>: the channel's members
constexpr std::uint32_t kLobbyChatEdit = 0x2a5c;         // CEditControl
constexpr std::uint32_t kLobbySharedData = 0xc8;         // CMenuSharedData*
constexpr std::uint32_t kSharedLobbyManager = 0x164;     // CLobbyManager*
constexpr std::uint32_t kManagerState = 0xc;             // 1..6
S3RE_CODE_CONSTANT std::uintptr_t kOnRoomListCell = S3RE_CODE(0x00442a30, CLobbyDialog_OnRoomListCell);   // CLobbyDialog::OnRoomListCell(element, index)
S3RE_CODE_CONSTANT std::uintptr_t kOnJoinGame = S3RE_CODE(0x004435f0, CLobbyDialog_OnJoinGame);       // CLobbyDialog::OnJoinGame(unused, index)
S3RE_CODE_CONSTANT std::uintptr_t kJoinGroupAt = S3RE_CODE(0x00442c90, CLobbyDialog_JoinGroupAt);      // CLobbyDialog_JoinGroupAt(unused, index)
S3RE_CODE_CONSTANT std::uintptr_t kOnSendChat = S3RE_CODE(0x00443de0, CLobbyDialog_OnSendChat);       // CLobbyDialog::OnSendChat(unused)
S3RE_CODE_CONSTANT std::uintptr_t kOnNewGame = S3RE_CODE(0x00443340, CLobbyDialog_ShowLobbyMessage);        // CLobbyDialog::OnNewGame(unused): PostCommand(12) unless busy
constexpr std::uint32_t kManagerStateChat = 3;

// Frames to wait on a screen before clicking (the menus are up and idle).
constexpr int kSettleFrames = 20;

// --lobby-logon-plan: the logon dialog's other buttons and edits, the
// logon status dialog and the create-player dialog.
constexpr std::uint32_t kLogonCreateButton = 0x2dc;  // LogOn with the create-player dialog first
constexpr std::uint32_t kLogonCancelButton = 0x404;  // CLogonDialog::OnCancel
constexpr std::uint32_t kScreenCaptured = 0x38 + 0x30;  // the screen's group: the captured (modal) child element
constexpr std::uint32_t kStatusCancelButton = 0x158;  // CLogonStatusDialog's Cancel
constexpr std::uint32_t kStatusElement = 0x224;       // its virtual base (CScreenElement)
constexpr std::uint32_t kCreateNameEdit = 0xc8;       // CCreatePlayerDialog's edits
constexpr std::uint32_t kCreatePasswordEdit = 0x158;
constexpr std::uint32_t kCreateRepeatEdit = 0x1e8;
constexpr std::uint32_t kCreateOkButton = 0x344;
S3RE_CODE_CONSTANT std::uintptr_t kEditOnChar = S3RE_CODE(0x00419280, CEditControl_OnChar);    // CEditControl::OnChar (this = the edit + 0x70)
constexpr std::uint32_t kEditCharThis = 0x70;
constexpr std::uint32_t kCharMessageType = 3;
constexpr unsigned char kRejectedChar = 0xe4;         // a non-ASCII letter: the logon edits refuse it
constexpr DWORD kStatusCancelMillis = 3000;

#pragma pack(push, 1)
struct CharMessage {  // as lobby_script.cpp: the type, +4 the key byte, +6 the character
    std::uint32_t type;
    std::uint8_t key;
    std::uint8_t pad05;
    std::uint32_t character;
    std::uint8_t rest[10];
};
#pragma pack(pop)
static_assert(sizeof(CharMessage) == 0x14);
using OnCharFn = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, CharMessage message);

std::string EnvironmentText(const char* name) {
    char value[256] = {};
    const DWORD length = GetEnvironmentVariableA(name, value, sizeof(value));
    return (length > 0 && length < sizeof(value)) ? std::string(value, length) : std::string();
}

std::uint32_t Word(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

// A game string holding `text` (the game's _Tidy and assign).
void MakeString(String* s, const char* text) {
    *s = String{};
    msvc6::Original_String_Tidy(s, nullptr, 0);
    msvc6::Original_String_AssignChars(s, nullptr, text, static_cast<std::uint32_t>(std::strlen(text)));
}

void FreeString(String* s) {
    msvc6::Original_String_Tidy(s, nullptr, 1);
}

void Click(std::uintptr_t button) {
    reinterpret_cast<Thiscall0>(kButtonClick)(button, nullptr);
}

void SetEditText(std::uintptr_t edit, const std::string& text) {
    String s;
    MakeString(&s, text.c_str());
    reinterpret_cast<Thiscall1>(kEditSetText)(edit, nullptr, Word(&s));
    FreeString(&s);
}

// --- --lobby-server --------------------------------------------------------

std::uint32_t __fastcall GameConfig_ReadSettingsWithTooling(game::GameConfig* self, void* edx);

}  // namespace

void ReplaceIndexServers(watcom::VectorBase* servers, const char* server) {
    const auto vector = reinterpret_cast<std::uintptr_t>(servers);
    reinterpret_cast<Thiscall1>(kVectorResize)(vector, nullptr, 0);
    servers->length = 0;
    String text;
    MakeString(&text, server);
    reinterpret_cast<Thiscall2>(kVectorInsertAt)(vector, nullptr, servers->length, Word(&text));
    FreeString(&text);
}

namespace {

std::uint32_t __fastcall GameConfig_ReadSettingsWithTooling(game::GameConfig* self, void* edx) {
    const std::uint32_t result = hooks::OriginalMode()
                                     ? game::config_registry::Original_GameConfig_ReadSettings(self, edx)
                                     : game::config_registry::GameConfig_ReadSettings(self, edx);
    const std::string server = EnvironmentText("S3RE_LOBBY_SERVER");
    if (!server.empty()) {
        auto* servers = reinterpret_cast<watcom::VectorBase*>(self->object3c);
        S3RE_LOG("lobby-server: index server list (%u entries from the registry or the default) "
                 "replaced by %s",
                 servers->length, server.c_str());
        ReplaceIndexServers(servers, server.c_str());
    }
    return result;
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
    DWORD actionStart = 0;
    bool statusCancelled = false;
    int createStage = 0;  // the create-player dialog's OK clicks so far
    int planFrames = 0;
    int frames = 0;  // frames waited on the current screen
    std::uint32_t lastState = 0xffffffffu;
};

LogonState g_logon;  // only touched by the menu thread

std::uint32_t At(std::uintptr_t address) {
    return *reinterpret_cast<const std::uint32_t*>(address);
}

std::uint32_t VectorLength(std::uintptr_t vector) {
    return reinterpret_cast<const watcom::VectorBase*>(vector)->length;
}

// --lobby-chat: steps 3..6 (header comment), on the lobby dialog.
void DriveLobbyChat(LogonState& s, game::menus::CDrawThread* thread, bool idle) {
    if (thread->menuState != kStateLobby || !idle) {
        s.frames = 0;
        return;
    }
    const std::uintptr_t dialog = reinterpret_cast<std::uintptr_t>(thread->current_screen);
    if (At(dialog) != game::vtables::kCLobbyDialog) {
        S3RE_LOG("lobby-chat: the screen in menu state %u is not the lobby dialog (vtable 0x%x); stopped",
                 thread->menuState, At(dialog));
        s.step = Step::Done;
        return;
    }
    const std::uintptr_t manager = At(At(dialog + kLobbySharedData) + kSharedLobbyManager);
    const std::uint32_t rooms = VectorLength(dialog + kLobbyRooms);
    const std::uint32_t channels = VectorLength(dialog + kLobbyChannels);
    const std::uint32_t players = VectorLength(dialog + kLobbyPlayers);
    const std::uint32_t managerState = At(manager + kManagerState);
    bool ready = false;
    switch (s.step) {
    case Step::LobbyZones: ready = true; break;
    case Step::LobbyZone: ready = rooms > 0; break;
    case Step::LobbyChannel: ready = channels > 0; break;
    case Step::LobbyChat: ready = managerState == kManagerStateChat && players >= 2; break;
    case Step::LobbyNewGame: ready = managerState == kManagerStateChat; break;
    case Step::LobbyJoinGame: ready = managerState == kManagerStateChat && VectorLength(dialog + kLobbyGames) > 0; break;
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
        Click(dialog + kLobbyZonesButton);
        break;
    case Step::LobbyZone:
        S3RE_LOG("lobby-chat: %u zone(s) shown; choosing the first", rooms);
        s.step = Step::LobbyChannel;
        reinterpret_cast<Thiscall2>(kOnRoomListCell)(dialog, nullptr, 0, 0);
        break;
    case Step::LobbyChannel:
        S3RE_LOG("lobby-chat: %u channel(s) shown; joining the first", channels);
        s.step = Step::LobbyChat;
        reinterpret_cast<Thiscall2>(kJoinGroupAt)(dialog, nullptr, 0, 0);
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
        SetEditText(dialog + kLobbyChatEdit, s.chat);
        reinterpret_cast<Thiscall1>(kOnSendChat)(dialog, nullptr, 0);
        S3RE_LOG("lobby-chat: sent");
        break;
    case Step::LobbyNewGame:
        // The rest (map selection, setup OK, waiting room) is the LAN
        // host's tooling (lan_start.cpp, role "lobbyhost").
        S3RE_LOG("lobby-host: in the channel (manager state %u): clicking New Game", managerState);
        s.step = Step::Done;
        reinterpret_cast<Thiscall1>(kOnNewGame)(dialog, nullptr, 0);
        S3RE_LOG("lobby-host: the New Game click returned (menu state %u)", thread->menuState);
        break;
    case Step::LobbyJoinGame:
        S3RE_LOG("lobby-join: %u game(s) in the channel; joining the first", VectorLength(dialog + kLobbyGames));
        s.step = Step::Done;
        reinterpret_cast<Thiscall2>(kOnJoinGame)(dialog, nullptr, 0, 0);
        S3RE_LOG("lobby-join: the join returned (menu state %u)", thread->menuState);
        break;
    default:
        break;
    }
}

std::string MessageBoxText(std::uintptr_t box) {
    const std::uint32_t control = At(box + kMessageBoxText);
    if (control == 0) {
        return {};
    }
    const auto* text = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(control) + kStaticTextString);
    if (text->ptr == nullptr) {
        return {};
    }
    std::string out(text->ptr, text->len);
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
    const std::uintptr_t box = reinterpret_cast<std::uintptr_t>(thread->message_box);
    const std::uint32_t first = At(box + kMessageBoxFirstButton);
    const std::uint32_t second = At(box + kMessageBoxSecondButton);
    ++s.boxes;
    S3RE_LOG("lobby-patch: message box %d in menu state %u (%s): '%s'; clicking its first button", s.boxes,
             thread->menuState, second != 0 ? "two buttons" : "one button", MessageBoxText(box).c_str());
    if (first != 0) {
        Click(first);
    }
}

// The dialog shown modally over `screen` whose virtual base is `offset`
// bytes into it and whose first vbptr (+4) is `vbtable` (0: none).
std::uintptr_t ModalDialog(std::uintptr_t screen, std::uint32_t vbtable, std::uint32_t offset) {
    const std::uintptr_t element = screen != 0 ? At(screen + kScreenCaptured) : 0;
    if (element == 0) {
        return 0;
    }
    const std::uintptr_t dialog = element - offset;
    return At(dialog + 4) == vbtable ? dialog : 0;
}

std::uintptr_t CreatePlayerDialog(std::uintptr_t screen) {
    return ModalDialog(screen, game::vbtables::kCCreatePlayerDialog,
                       4 + At(game::vbtables::kCCreatePlayerDialog + 4));
}

std::uintptr_t LogonStatusDialog(std::uintptr_t screen) {
    return ModalDialog(screen, game::vbtables::kCLogonStatusDialog, kStatusElement);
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
void CreatePlayerStage(LogonState& s, std::uintptr_t created) {
    const int stage = s.createStage++;
    switch (stage) {
    case 0:
        S3RE_LOG("lobby-plan: create: OK with every edit empty");
        break;
    case 1:
        S3RE_LOG("lobby-plan: create: OK with the name only");
        SetEditText(created + kCreateNameEdit, s.name);
        break;
    case 2:
        S3RE_LOG("lobby-plan: create: OK with a repetition that differs");
        SetEditText(created + kCreatePasswordEdit, s.password.empty() ? "secret" : s.password);
        SetEditText(created + kCreateRepeatEdit, "different");
        break;
    default:
        S3RE_LOG("lobby-plan: create: OK with the password repeated");
        SetEditText(created + kCreateRepeatEdit, s.password.empty() ? "secret" : s.password);
        break;
    }
    Click(created + kCreateOkButton);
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
        const std::uintptr_t box = reinterpret_cast<std::uintptr_t>(thread->message_box);
        const std::uint32_t first = At(box + kMessageBoxFirstButton);
        const std::uint32_t second = At(box + kMessageBoxSecondButton);
        // A question is answered with its second button, as the logon
        // does (lobby-logon), a report confirmed.
        S3RE_LOG("lobby-plan: %s: message box in menu state %u (%s): '%s'; clicking its %s button", s.action.c_str(),
                 thread->menuState, second != 0 ? "two buttons" : "one button", MessageBoxText(box).c_str(),
                 second != 0 ? "second" : "first");
        Click(second != 0 ? second : first);
        return;
    }
    const std::uintptr_t screen = reinterpret_cast<std::uintptr_t>(thread->current_screen);
    if (s.action == "status-cancel" && !s.statusCancelled) {
        const std::uintptr_t status = LogonStatusDialog(screen);
        if (status != 0 && GetTickCount() - s.actionStart >= kStatusCancelMillis) {
            s.statusCancelled = true;
            S3RE_LOG("lobby-plan: status-cancel: clicking the logon status dialog's Cancel");
            Click(status + kStatusCancelButton);
            S3RE_LOG("lobby-plan: status-cancel: the Cancel click returned");
        }
        return;
    }
    if (s.action == "create" && s.createStage < 4) {
        const std::uintptr_t created = CreatePlayerDialog(screen);
        if (created == 0 || thread->modal_depth == 0) {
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
    const std::uintptr_t dialog = reinterpret_cast<std::uintptr_t>(thread->current_screen);
    const std::string step = s.plan[s.planNext++];
    s.action = step;
    s.actionStart = GetTickCount();
    s.statusCancelled = false;
    s.createStage = 0;
    s.planFrames = 0;
    S3RE_LOG("lobby-plan: step %u: %s", static_cast<unsigned>(s.planNext), step.c_str());
    if (step == "reject-char") {
        CharMessage message{};
        message.type = kCharMessageType;
        message.key = kRejectedChar;
        message.character = kRejectedChar;
        const std::uint32_t handled =
            reinterpret_cast<OnCharFn>(kEditOnChar)(dialog + kLogonNameEdit + kEditCharThis, nullptr, message);
        S3RE_LOG("lobby-plan: reject-char: OnChar returned %u", handled & 0xff);
    } else if (step == "cancel") {
        Click(dialog + kLogonCancelButton);
        S3RE_LOG("lobby-plan: cancel: the click returned (menu state %u)", thread->menuState);
    } else if (step == "status-cancel" || step == "error") {
        SetEditText(dialog + kLogonNameEdit, s.name);
        SetEditText(dialog + kLogonPasswordEdit, s.password);
        Click(dialog + kLogonButton);
        S3RE_LOG("lobby-plan: %s: the log-on click returned (menu state %u)", step.c_str(), thread->menuState);
    } else if (step == "create") {
        // The logon the create-player dialog leads to is the run's own.
        s.step = s.patch ? Step::Patch
                 : s.chat.empty() && !s.host && !s.join && !LobbyScriptGiven() ? Step::Done
                                                                                 : Step::LobbyZones;
        Click(dialog + kLogonCreateButton);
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
            reinterpret_cast<Thiscall0>(kVideoFinished)(reinterpret_cast<std::uintptr_t>(thread), nullptr);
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
                const std::uintptr_t box = reinterpret_cast<std::uintptr_t>(thread->message_box);
                S3RE_LOG("lobby-plan: message box in the main menu: '%s'; clicking its first button",
                         MessageBoxText(box).c_str());
                s.frames = 0;
                const std::uint32_t first = At(box + kMessageBoxFirstButton);
                Click(first != 0 ? first : At(box + kMessageBoxSecondButton));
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
        Click(reinterpret_cast<std::uintptr_t>(thread->current_screen) + kMainMenuInternetButton);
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
        const std::uint32_t second =
            *reinterpret_cast<const std::uint32_t*>(reinterpret_cast<std::uintptr_t>(thread->message_box) + kMessageBoxSecondButton);
        if (second != 0) {
            S3RE_LOG("lobby-logon: logon dialog: a question (first logon?): answering with its "
                     "second button");
            s.frames = 0;
            Click(second);
        } else if (s.planNext > 0 && ++s.frames >= kSettleFrames) {
            // A box a plan step left (shown after its call returned).
            const std::uintptr_t box = reinterpret_cast<std::uintptr_t>(thread->message_box);
            S3RE_LOG("lobby-plan: message box in menu state %u (one button): '%s'; clicking it", thread->menuState,
                     MessageBoxText(box).c_str());
            s.frames = 0;
            Click(At(box + kMessageBoxFirstButton));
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
    const std::uintptr_t dialog = reinterpret_cast<std::uintptr_t>(thread->current_screen);
    SetEditText(dialog + kLogonNameEdit, s.name);
    SetEditText(dialog + kLogonPasswordEdit, s.password);
    Click(dialog + kLogonButton);  // runs the logon status dialog modally
    S3RE_LOG("lobby-logon: the log-on click returned (menu state %u)", thread->menuState);
}

}  // namespace s3re::tooling

// The configuration's registry reader, ours (console_config_read_settings.cpp)
// or the original in original mode, then --lobby-server.
namespace s3re::game::config_registry {
S3RE_HOOK_ALWAYS(0x0040d700, GameConfig_ReadSettings, ConfigFn, Original_GameConfig_ReadSettings,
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
    const auto* entries = reinterpret_cast<const String*>(static_cast<std::uintptr_t>(v.data));
    return entries[i].ptr != nullptr ? std::string(entries[i].ptr, entries[i].len) : std::string();
}

}  // namespace

S3RE_TEST(LobbyTooling_ReplaceIndexServers) {
    watcom::VectorBase servers{};
    const auto vector = reinterpret_cast<std::uintptr_t>(&servers);
    reinterpret_cast<Thiscall2>(kStringVectorConstruct)(vector, nullptr, 10, 5);
    servers.vtable = game::vtables::kWCValOrderedVector_String;
    for (const char* text : {"siedler3svr.bluebyte.de:3344", "10.0.0.1:1", "x:2"}) {
        String s;
        MakeString(&s, text);
        reinterpret_cast<Thiscall2>(kVectorInsertAt)(vector, nullptr, servers.length, Word(&s));
        FreeString(&s);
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
    reinterpret_cast<Thiscall0>(kStringVectorDestruct)(vector, nullptr);
}

}  // namespace s3re::tooling
#endif  // S3RE_WITH_TESTS
