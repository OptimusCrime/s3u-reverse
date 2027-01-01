// The step of the menus' network thread: one level up or down toward the state the menus ask for
// (Dirk\MenuNetThread.cpp).

#include "game/net/menu_net_thread_open.h"
#include "game/net/menu_net_thread_requests.h"
#include "game/net/net_small.h"
#include "game/framework/critical_section.h"
#include "game/framework/local_player.h"
#include "game/strings.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/replacements.h"
#include "game/texts.h"
#include "game/ui/game_settings_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "registration.h"
#include "system/program.h"
#include "system/threads.h"
#include "game/framework/running_session.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

using framework::NetworkError;

constexpr std::uint32_t kWaitMs = 500;
constexpr std::uint32_t kLineInvalidNetstate = 246;  // MenuNetThread.cpp
constexpr std::uint32_t kLineJoinBelow = 272;        // "was soll das?" (request kJoin below the state)
constexpr std::uint32_t kLineCreateBelow = 275;      // (request kCreate below the state)
constexpr std::uint32_t kStatusConnected = 0x900aa;  // raw-ok: text id

// ReceiveSetupMessage's results (net_session_receive_setup.cpp): the setup is complete, or why it ended. 2 and 7 have
// errors of their own, the others are NetworkError's numbers.
enum SetupMessage : std::uint32_t {
    kSetupConnected = 1,
    kSetupHostLeft = 2,
    kSetupSessionFull = 7,
};

void Assert(const GameText& text, std::uint32_t line) {
    Win32_ThrowAssertmentFailed(text.c_str(), texts::kMenuNetThreadFile.c_str(), line);
}

// What the step copies out of the shared data under its lock.
struct Snapshot {
    std::int32_t state;
    std::int32_t requested;
    std::uint8_t error_flag;
    std::uint8_t online;
};

// The step's locals.
struct Locals {
    std::optional<std::string> address;  // shared->address
    framework::CRunningSession session;
    std::string game_name;
    std::string player_name;
    std::string password;
};

// The setup messages that arrived for the local player (0x45f56a).
void ReceiveSetupMessages(menus::CNetThread& thread) {
    while (thread.local_player != nullptr && thread.local_player->HasMessages()) {
        const std::uint32_t message = thread.session->ReceiveSetupMessage();
        NetworkError error = NetworkError::kNone;
        switch (message) {
        case kSetupConnected: {
            framework::CLock lock{};  // Win32::CLock (one dword)
            lock.Lock(thread.shared->GetLock());
            thread.shared->net_state = static_cast<std::int32_t>(MenuNetState::kConnected);
            lock.Unlock();
            continue;
        }
        case kSetupHostLeft: error = NetworkError::kSessionLost; break;
        case kSetupSessionFull: error = NetworkError::kSessionFull; break;
        case static_cast<std::uint32_t>(NetworkError::kThrownOut):
        case static_cast<std::uint32_t>(NetworkError::kSetupRefused):
        case static_cast<std::uint32_t>(NetworkError::kKicked):
        case static_cast<std::uint32_t>(NetworkError::kPlayersDiffer):
        case static_cast<std::uint32_t>(NetworkError::kSavegameRefused):
            error = static_cast<NetworkError>(message);
            break;
        default: continue;
        }
        thread.LeaveSession(1, 1);
        thread.shared->SetNetError(error);
    }
}

// The shared state copied under the lock (0x45f61e).
Snapshot TakeSnapshot(menus::CNetThread& thread, Locals& l) {
    const GameLock locked(thread.shared->GetLock());
    Snapshot s{};
    MenuSharedData& shared = (*thread.shared);
    s.state = shared.net_state;
    s.requested = shared.requested_state;
    l.address = shared.address;
    l.session = shared.session;
    s.error_flag = shared.error_flag;
    s.online = shared.online;
    l.game_name = shared.game_name;
    l.player_name = shared.player_name;
    l.password = shared.password;
    if (s.state == static_cast<std::int32_t>(MenuNetState::kConnected)) {
        shared.status_text = kStatusConnected;
    }
    return s;
}

void OpenSession(menus::CNetThread& thread, Locals& l, std::uint32_t lobby) {
    MenuCNetThread_OpenSession(&thread, l.session, &l.player_name, &l.password, lobby);
}

// One step up toward the request (0x45f729).
void StepUp(menus::CNetThread& thread, Locals& l, const Snapshot& s) {
    switch (s.requested) {
    case static_cast<std::int32_t>(MenuNetState::kIdle): thread.RefreshConnections(); break;
    case static_cast<std::int32_t>(MenuNetState::kConnectionOpen):
        MenuCNetThread_OpenConnection(&thread, l.address);
        break;
    case static_cast<std::int32_t>(MenuNetState::kSessionSelected):
        MenuCNetThread_SelectSession(&thread, l.session);
        break;
    case static_cast<std::int32_t>(MenuNetState::kJoin):
        if (s.online == 0) {
            OpenSession(thread, l, 0);
        } else {
            MenuCNetThread_OpenConnection(&thread, l.address);
            OpenSession(thread, l, 1);
        }
        break;
    case static_cast<std::int32_t>(MenuNetState::kCreate):
        if (s.online == 0) {
            if (s.state < static_cast<std::int32_t>(MenuNetState::kConnectionOpen)) {
                MenuCNetThread_OpenConnection(&thread, l.address);
            }
        } else {
            MenuCNetThread_OpenConnection(&thread, std::string());
        }
        thread.CreateSession(&l.player_name, &l.game_name, &l.password);
        break;
    case static_cast<std::int32_t>(MenuNetState::kConnected): Menu_LeaveSessionState(&thread); break;
    default: Assert(texts::kInvalidNetstate, kLineInvalidNetstate); break;
    }
}

// One step down toward the request (unsigned compare: a negative request does nothing).
void StepDown(menus::CNetThread& thread, const Snapshot& s) {
    switch (static_cast<std::uint32_t>(s.requested)) {
    case static_cast<std::uint32_t>(MenuNetState::kNone):
    case static_cast<std::uint32_t>(MenuNetState::kIdle):
        thread.LeaveSession(static_cast<std::uint32_t>(MenuNetState::kIdle), 0);
        thread.ResetSessions(static_cast<std::uint32_t>(s.requested));
        break;
    case static_cast<std::uint32_t>(MenuNetState::kConnectionOpen):
    case static_cast<std::uint32_t>(MenuNetState::kSessionSelected):
        thread.LeaveSession(static_cast<std::uint32_t>(s.requested), 0);
        break;
    case static_cast<std::uint32_t>(MenuNetState::kJoin): Assert(texts::kWasSollDas, kLineJoinBelow); break;
    case static_cast<std::uint32_t>(MenuNetState::kCreate): Assert(texts::kWasSollDas, kLineCreateBelow); break;
    default: break;
    }
}

// The lobby, the session's keep-alive and typed keys (0x45fbfb).
void UpdateSession(menus::CNetThread& thread) {
    {
        const GameLock locked(thread.shared->GetLock());
        const MenuSharedData& shared = (*thread.shared);
        if (shared.online != 0 && static_cast<std::uint8_t>(shared.lobby_client->IsLoggedIn()) != 0) {
            thread.shared->lobby_manager->Update();
        }
    }
    thread.PollSession();
    thread.SendTypedKeys();
    if (thread.shared->net_state == static_cast<std::int32_t>(MenuNetState::kCreate)) {
        const std::uint32_t humans = g_gameSettings->HumanPlayerCount();
        thread.session->SetMaxPlayers(humans);
    }
}

}  // namespace

void menus::CNetThread::Step() {
    auto& thread = *this;
    Locals l;
    Win32_CWin32WaitableBag_WaitFor(&thread.waits, kWaitMs, 0);
    ReceiveSetupMessages(thread);
    const Snapshot s = TakeSnapshot(thread, l);
    if (s.error_flag == 0 && s.state != static_cast<std::int32_t>(MenuNetState::kConnected)) {
        if (s.requested != s.state) {
            if (s.requested > s.state) {
                StepUp(thread, l, s);
            } else {
                StepDown(thread, s);
            }
            thread.shared->net_from_event->Pulse();  // wakes the menu dialogs waiting for the net thread
        }
        if (thread.shared->error_flag == 0) {
            thread.RefreshSessionLists();
        }
    }
    UpdateSession(thread);
}

}  // namespace s3re::game
