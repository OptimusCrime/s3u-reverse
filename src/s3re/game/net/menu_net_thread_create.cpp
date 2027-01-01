// The menus' network thread hosts a game (Dirk\MenuNetThread.cpp).

#include "game/framework/directx_input_layout.h"
#include "game/framework/running_session.h"
#include "game/framework/netsession_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/framework/local_player.h"
#include "game/debug_log.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/framework/network_error.h"
#include "game/globals.h"
#include "game/net/menu_shared_layout.h"
#include "game/ui/lobby_manager_layout.h"
#include "game/net/net_session_layout.h"
#include "game/tables.h"
#include "game/framework/critical_section.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kStatusCreating = 0x90014;  // raw-ok: text id
constexpr std::uint32_t kCountdown = 5;
constexpr std::uint32_t kHostedLobbyState1 = 3;  // the lobby manager's states that host the game
constexpr std::uint32_t kHostedLobbyState2 = 4;

using Member0 = std::uint32_t (*)(std::uint32_t);
using Member1 = std::uint32_t (*)(std::uint32_t, std::uint32_t a);
using framework::NetworkError;

bool IsSet(std::uint32_t flag) { return (flag & 0xff) != 0; }

// Opens the game; returns its error.
NetworkError OpenGame(const menus::CNetThread* thread) {
    try {
        thread->session->CreateGame(thread->game_name, thread->password);
        return NetworkError::kNone;
    } catch (framework::NetworkException* caught) {
        return framework::TakeError(caught);
    }
}

// The own lobby player's id and name, logged (0x461433).
std::uint32_t OwnLobbyPlayer(MenuSharedData* shared, std::string* name) {
    const lobby::Player player = shared->lobby_client->GetOwnPlayer();
    const std::uint32_t id = player.clan;
    *name = player.text1c;
    DebugLog(texts::kNetClanCreate, id, name->c_str());
    return id;
}

// The local player, its list link, the instance GUID (0x4614ec).
void AddLocalPlayer(menus::CNetThread* thread, const std::string* playerName, std::uint32_t id, std::string* lobbyName,
                    framework::Guid* guid) {
    thread->local_player = thread->session->CreateLocalPlayer(playerName, id, lobbyName);
    thread->waits.Append(framework::CLocalPlayer::WaitableOf(thread->local_player));
    thread->poll_countdown = kCountdown;
    *guid = thread->session->GetSessionDesc().instance;
}

// The lobby game's map name (0x46167a).
void LobbyMapName(std::string* map) {
    if (IsSet(g_gameSettings->IsSavegame())) {
        *map = std::string(texts::kBackslash.c_str()) + g_savedGameName.get();
    } else {
        *map = g_gameSettings->MapName();
    }
}

// The lobby game announced (online host) (0x461659).
void HostLobbyGame(menus::CNetThread* thread, std::string* map, const framework::Guid* guid) {
    if (thread->shared->lobby_manager->GetState() != kHostedLobbyState1 &&
        thread->shared->lobby_manager->GetState() != kHostedLobbyState2) {
        return;
    }
    LobbyMapName(map);
    std::uint32_t mode = 0;
    if (IsSet(g_gameSettings->Option2A())) {
        mode = IsSet(g_gameSettings->ByClan()) ? 2 : 1;
    }
    const std::uint32_t amazons = g_gameSettings->RandomRaceAmazons();
    const std::uint32_t teams = g_gameSettings->TeamCount();
    const std::uint32_t computers = g_gameSettings->ComputerPlayerCount();
    const std::uint32_t humans = g_gameSettings->HumanPlayerCount();
    const std::uint32_t layout = g_gameSettings->TeamLayoutKind();
    thread->shared->lobby_manager->HostGame(layout, &thread->game_name, guid, map, humans, computers, teams, mode,
                                            (amazons & 0xff) != 0);
}

// The shared state under the lock (0x4615a8).
void PublishCreated(menus::CNetThread* thread, NetworkError error, std::string* map, const framework::Guid* guid) {
    const GameLock locked(thread->shared->GetLock());
    MenuSharedData* const shared = thread->shared;
    shared->net_state = static_cast<std::int32_t>(MenuNetState::kCreate);
    shared->ForgetSessions();
    thread->shared->unk074 = thread->local_player;
    thread->shared->last_error = error;
    thread->shared->status_text = kStatusCreating;
    if (error != NetworkError::kNone) {
        thread->LeaveSession(1, 1);
        thread->shared->SetNetError(error);
    } else if (thread->shared->online != 0) {
        HostLobbyGame(thread, map, guid);
    }
}

}  // namespace

S3RE_METHOD(0x004611e0, menus::CNetThread::CreateSession);

// In the network game menu, creates (hosts) a new multiplayer session with the given name and password, adds the local
// player to it and, when playing through the lobby, announces the game there.
void menus::CNetThread::CreateSession(const std::string* playerName, const std::string* sessionName,
                                      const std::string* password) {
    std::string map;
    std::string lobbyName;
    std::uint32_t lobbyId = 0;
    DebugLog(texts::kNetCreateSessionBegin);
    shared->BeginNetOperation(0);

    chosen = framework::CRunningSession();
    game_name = *sessionName;
    if (shared->online != 0) {
        this->password = texts::kNetLobbyGamePassword.c_str();
    } else {
        this->password = *password;
    }
    const NetworkError error = OpenGame(this);

    framework::Guid guid = {};
    if (error == NetworkError::kNone) {
        if (shared->online != 0) {
            lobbyId = OwnLobbyPlayer(shared, &lobbyName);
        }
        AddLocalPlayer(this, playerName, lobbyId, &lobbyName, &guid);
    }
    PublishCreated(this, error, &map, &guid);
    shared->EndNetOperation(0);

    const std::string text = framework::NameOf(error);
    DebugLog(texts::kNetLeaveCreateSession, static_cast<std::uint32_t>(error), text.c_str());
}

}  // namespace s3re::game
