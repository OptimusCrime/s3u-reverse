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
//      game setup dialog (vtable 0x6580b0) Click on OK (+0x3058, OnOk
//      0x488300; the dialog's default map) -> session creation and the
//      waiting room (CGameLaunchDialog, vtable 0x6581b0);
//      join: Click on "Search for games" (+0x134, OnSearchGames 0x47df70:
//      RequestOpenConnection with the address); when the session list
//      (shared data +0x34) has entries: SetSelection(0) on the game list
//      (+0x148), OnGameSelected 0x47ecc0 (list, 0), Click on "Join Game"
//      (+0x13c, OnJoinGame 0x47f480).
// Every menu state change, every screen (its vtable) and every step is
// logged as "lan: ...". A message box is logged with the dialog's state and
// left alone (the tooling never answers a serial prompt). The waiting room
// and the start of the game are not driven yet (the plan's next step).

#include "tooling/lan_start.h"

#include "game/tables.h"
#include "game/ui/menus_layout.h"
#include "game/vtables.h"
#include "log.h"
#include "msvc6/string.h"
#include "watcom/vector_base.h"

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::tooling {

namespace {

using msvc6::String;

using Thiscall0 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx);
using Thiscall1 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a);
using Thiscall2 = std::uint32_t(__fastcall*)(std::uintptr_t self, void* edx, std::uint32_t a, std::uint32_t b);

constexpr std::uintptr_t kButtonClick = 0x0041a9b0;         // CButton::Click
constexpr std::uintptr_t kEditSetText = 0x00418b40;         // CEditControl::SetText(const string&)
constexpr std::uintptr_t kVideoFinished = 0x00497c40;       // Menus::CDrawThread::OnVideoFinished
constexpr std::uintptr_t kListSetSelection = 0x0041f3b0;    // CListBox::SetSelection(index, ensureVisible)
constexpr std::uintptr_t kGetServiceProvider = 0x005bac80;  // CConnectionShortcut::GetServiceProvider
constexpr std::uintptr_t kOnProviderSelected = 0x0047db90;  // CConnectionDialog::OnProviderSelected
constexpr std::uintptr_t kOnGameSelected = 0x0047ecc0;      // CConnectionDialog::OnGameSelected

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
constexpr std::uint32_t kSharedBusy = 0x14;
constexpr std::uint32_t kSharedProviders = 0x18;  // WCValOrderedVector<CConnectionShortcut>
constexpr std::uint32_t kSharedSessions = 0x34;   // WCValSortedVector<CRunningSession>
constexpr std::uint32_t kShortcutBytes = 0x40;

constexpr std::uint32_t kSetupOkButton = 0x3058;  // embedded CTextButton (CGameSetupDialog 0x484410)

constexpr int kSettleFrames = 20;

enum class Role { Off, Host, Join };
enum class Step { MainMenu, Provider, HostNewGame, HostSetupOk, JoinSearch, JoinSelect, Waiting, Done };

struct LanState {
    bool initialized = false;
    Role role = Role::Off;
    Step step = Step::MainMenu;
    std::string name;
    std::string address;
    int frames = 0;
    std::uint32_t lastState = 0xffffffffu;
    std::uint32_t lastScreen = 0;
    bool loggedBox = false;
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
        const std::uintptr_t shortcut = providers->data + i * kShortcutBytes;
        const std::uint32_t guid = reinterpret_cast<Thiscall0>(kGetServiceProvider)(shortcut, nullptr);
        if (std::memcmp(reinterpret_cast<const void*>(static_cast<std::uintptr_t>(guid)),
                        game::g_dpspGuidTcpip.get(), 16) == 0) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

// Steps 2 and 3 on the connection dialog.
void DriveConnectionDialog(LanState& s, std::uintptr_t dialog) {
    const std::uintptr_t shared = At(dialog + kConnShared);
    const std::uint32_t providers =
        reinterpret_cast<const watcom::VectorBase*>(shared + kSharedProviders)->length;
    const std::uint32_t sessions = reinterpret_cast<const watcom::VectorBase*>(shared + kSharedSessions)->length;
    const bool busy = At(shared + kSharedBusy) != 0;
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
        S3RE_LOG("lan: join: %u session(s) found; selecting the first and clicking Join Game", sessions);
        const std::uintptr_t list = At(dialog + kConnGameList);
        reinterpret_cast<Thiscall2>(kListSetSelection)(list, nullptr, 0, 1);
        reinterpret_cast<Thiscall2>(kOnGameSelected)(dialog, nullptr, static_cast<std::uint32_t>(list), 0);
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

void DriveLanGame(game::menus::CDrawThread* thread) {
    LanState& s = g_lan;
    if (!s.initialized) {
        s.initialized = true;
        const std::string role = EnvironmentText("S3RE_LAN_ROLE");
        s.role = role == "host" ? Role::Host : role == "join" ? Role::Join : Role::Off;
        s.name = EnvironmentText("S3RE_LAN_NAME");
        s.address = EnvironmentText("S3RE_LAN_ADDRESS");
        if (s.address.empty()) {
            s.address = "127.0.0.1";
        }
    }
    if (s.role == Role::Off) {
        return;
    }
    const std::uintptr_t screen = thread->current_screen;
    if (thread->menuState != s.lastState || screen != s.lastScreen) {
        S3RE_LOG("lan: menu state %u, screen vtable 0x%x", thread->menuState, screen != 0 ? At(screen) : 0);
        s.lastState = thread->menuState;
        s.lastScreen = screen;
        s.frames = 0;
    }
    if (s.step == Step::Done) {
        return;
    }
    const bool messageBox = thread->unk134 != 0 && thread->message_box != 0;
    if (messageBox) {
        if (!s.loggedBox) {
            S3RE_LOG("lan: a message box is shown (menu state %u); left alone", thread->menuState);
            s.loggedBox = true;
        }
        s.frames = 0;
        return;
    }
    s.loggedBox = false;
    if (thread->menuState == kStateVideo) {
        if (++s.frames == kSettleFrames) {
            S3RE_LOG("lan: skipping the video");
            reinterpret_cast<Thiscall0>(kVideoFinished)(reinterpret_cast<std::uintptr_t>(thread), nullptr);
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
        S3RE_LOG("lan: host: game setup dialog: clicking OK (its default map)");
        s.step = Step::Waiting;
        Click(screen + kSetupOkButton);
        S3RE_LOG("lan: host: the OK click returned (menu state %u)", thread->menuState);
        return;
    }
    if (s.step == Step::Waiting && vtable == game::vtables::kCGameLaunchDialog) {
        S3RE_LOG("lan: in the waiting room (CGameLaunchDialog); not driven further yet");
        s.step = Step::Done;
    }
}

}  // namespace s3re::tooling
