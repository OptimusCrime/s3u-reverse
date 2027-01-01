// The menus' network thread joins a game (Dirk\MenuNetThread.cpp).

#include "game/net/menu_net_thread_open.h"
#include "game/framework/directx_input_layout.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/framework/network_error.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/framework/critical_section.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kStatusJoined = 0x90012;  // raw-ok: text id
constexpr std::uint32_t kCountdown = 5;
constexpr std::uint32_t kLobbyStateJoined = 5;

using framework::NetworkError;
using RunningSession = framework::CRunningSession;

using Member1 = std::uint32_t (*)(std::uint32_t, std::uint32_t a);
using Member2 = std::uint32_t (*)(std::uint32_t, std::uint32_t a, std::uint32_t b);
bool Superseded(const menus::CNetThread* thread) { return (thread->shared->IsRequestSuperseded() & 0xff) != 0; }

// The session looked up in the lobby (0x460730).
NetworkError CheckLobbySession(const menus::CNetThread* thread, const RunningSession* session) {
    const std::optional<RunningSession> found = thread->session->FindSession(session->instance, thread->password);
    if (!found) {
        return NetworkError::kTimeout;
    }
    NetworkError error = NetworkError::kNone;
    if (!Superseded(thread)) {
        if ((found->flags & framework::session_flags::kSessionJoinDisabled) != 0) {
            error = NetworkError::kClosedToNewPlayers;
        }
        if (found->current_players == found->max_players) {
            error = NetworkError::kSessionFull;
        }
    }
    return error;
}

// Joins the game; returns its error.
NetworkError JoinGame(menus::CNetThread* thread) {
    try {
        thread->session->JoinGame(thread->chosen, thread->password);
        return NetworkError::kNone;
    } catch (framework::NetworkException* caught) {
        return framework::TakeError(caught);
    }
}

// The session taken over and opened (0x46082d).
NetworkError OpenTheSession(menus::CNetThread* thread, const RunningSession* session) {
    thread->chosen = *session;
    thread->game_name = texts::kEmpty.c_str();
    return JoinGame(thread);
}

// The local player.
void AddLocalPlayerBody(menus::CNetThread* thread, const std::string* playerName, std::uint32_t lobby,
                        std::string* lobbyName) {
    std::uint32_t id = lobby;
    if ((lobby & 0xff) != 0) {
        const lobby::Player player = thread->shared->lobby_client->GetOwnPlayer();
        id = player.clan;
        *lobbyName = player.text1c;
        DebugLog(texts::kNetClanCreate, id, lobbyName->c_str());
    }
    thread->local_player = thread->session->CreateLocalPlayer(playerName, id, lobbyName);
    thread->waits.Append(framework::CLocalPlayer::WaitableOf(thread->local_player));
    thread->poll_countdown = kCountdown;
}
NetworkError AddLocalPlayer(menus::CNetThread* thread, const std::string* playerName, std::uint32_t lobby,
                            std::string* lobbyName, NetworkError error) {
    try {
        AddLocalPlayerBody(thread, playerName, lobby, lobbyName);
        return error;
    } catch (framework::NetworkException* caught) {
        return framework::TakeError(caught);
    }
}

// The shared state under the lock (0x460b49).
void PublishJoined(menus::CNetThread* thread, NetworkError error) {
    const GameLock locked(thread->shared->GetLock());
    MenuSharedData* const shared = thread->shared;
    shared->net_state = static_cast<std::int32_t>(MenuNetState::kJoin);
    shared->ForgetSessions();
    thread->shared->unk074 = thread->local_player;
    thread->shared->last_error = error;
    thread->shared->status_text = kStatusJoined;
    if (thread->shared->online != 0) {
        std::string text(texts::kEmpty.c_str());
        thread->shared->lobby_manager->ChangeState(kLobbyStateJoined, &thread->shared->lobby_group, &text);
    }
    DebugLog(texts::kNetOpenSessionStep7);
}

}  // namespace

void MenuCNetThread_OpenSession(menus::CNetThread* self, RunningSession& session, const std::string* playerName,
                                const std::string* password, std::uint32_t lobby);

S3RE_FUNCTION(0x004605f0, MenuCNetThread_OpenSession);

// In the network game menu, joins the chosen multiplayer session (checking it first when it comes from the lobby), adds
// the local player and tells the dialogs and the lobby the outcome.
void MenuCNetThread_OpenSession(menus::CNetThread* self, RunningSession& session, const std::string* playerName,
                                const std::string* password, std::uint32_t lobby) {
    const bool viaLobby = (lobby & 0xff) != 0;

    std::string lobbyName;
    NetworkError error = NetworkError::kNone;
    DebugLog(texts::kNetOpenSessionBegin);
    DebugLog(texts::kNetOpenSessionStep1);
    self->shared->BeginNetOperation(0);
    DebugLog(texts::kNetOpenSessionStep2);
    if (viaLobby) {
        self->password = texts::kNetLobbyGamePassword.c_str();
    } else {
        self->password = *password;
    }
    DebugLog(texts::kNetOpenSessionStep3);
    if (viaLobby) {
        error = CheckLobbySession(self, &session);
    }
    DebugLog(texts::kNetOpenSessionStep4);
    if (error == NetworkError::kNone && !Superseded(self)) {
        error = OpenTheSession(self, &session);
    }
    DebugLog(texts::kNetOpenSessionStep5);
    if (error == NetworkError::kNone && !Superseded(self)) {
        error = AddLocalPlayer(self, playerName, lobby, &lobbyName, error);
    }
    DebugLog(texts::kNetOpenSessionStep6);
    if (error == NetworkError::kNone) {
        PublishJoined(self, error);
    } else {
        self->LeaveSession(1, 1);
        self->shared->SetNetError(error);
        DebugLog(texts::kNetOpenSessionStep8);
    }
    self->shared->EndNetOperation(0);

    const std::string text = framework::NameOf(error);
    DebugLog(texts::kNetLeaveOpenSession, static_cast<std::uint32_t>(error), text.c_str());
}

}  // namespace s3re::game
