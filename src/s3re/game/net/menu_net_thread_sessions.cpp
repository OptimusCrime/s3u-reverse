// The menus' network thread refreshes the lists of games and players (Dirk\MenuNetThread.cpp).

#include "containers/vector.h"
#include "game/framework/directx_input_layout.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/framework/network_error.h"
#include "game/globals.h"
#include "game/framework/netsession_layout.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/net_session_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/framework/critical_section.h"
#include "registration.h"
#include "game/framework/running_session.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kStatusSessionsListed = 0x90013;  // raw-ok: text id
constexpr std::uint32_t kStatusSessionLost = 0x90012;     // raw-ok: text id

using SessionVector = containers::SortedVector<framework::CRunningSession>;
using PlayerVector = containers::SortedPointerVector<framework::CPlayer>;

using framework::CRunningSession;
using framework::NetworkError;
using Member1 = std::uint32_t (*)(std::uint32_t, std::uint32_t a);
using Member3 = std::uint32_t (*)(std::uint32_t, std::uint32_t a, std::uint32_t b, std::uint32_t c);

// Looks for sessions; returns the error.
NetworkError FindSessions(const menus::CNetThread* thread, SessionVector* list) {
    try {
        *list = thread->session->FindSessions(thread->password);
        return NetworkError::kNone;
    } catch (framework::NetworkException* caught) {
        return framework::TakeError(caught);
    }
}

// The reset to "no session selected" (0x462213 / 0x4624a5).
void ResetSelectedSession(MenuSharedData* shared) {
    shared->session = CRunningSession();
    shared->net_state = static_cast<std::int32_t>(MenuNetState::kConnectionOpen);
    shared->last_error = NetworkError::kSessionLost;
    shared->status_text = kStatusSessionLost;
}

// The selected session's players; returns the error.
void FetchSelectedPlayers(const menus::CNetThread* thread, PlayerVector* players, const CRunningSession* copy,
                          NetworkError* error) {
    try {
        *players = thread->session->PlayersOf(*copy);
    } catch (framework::NetworkException* caught) {
        *error = framework::TakeError(caught);
    }
}

// The selected session's players (0x46233b).
void RefreshSelectedPlayers(const menus::CNetThread* thread, NetworkError error) {
    MenuSharedData* const shared = thread->shared;
    CRunningSession selected;
    {
        const GameLock locked(shared->GetLock());
        selected = shared->session;
    }
    PlayerVector players;
    FetchSelectedPlayers(thread, &players, &selected, &error);
    const GameLock locked(shared->GetLock());
    shared->ForgetPlayers();
    shared->players = players;
    if (error != NetworkError::kNone) {
        ResetSelectedSession(shared);
    }
}

}  // namespace

S3RE_METHOD(0x00461f60, menus::CNetThread::RefreshSessionLists);

// In the network game menu, refreshes the list of open sessions (games) and the players of the selected one for the
// dialogs, and falls back to "no session" when the selected game disappeared.
void menus::CNetThread::RefreshSessionLists() {
    const menus::CNetThread* const thread = this;
    SessionVector list;
    NetworkError error = NetworkError::kNone;
    bool enumerate = false;
    bool selected = false;
    {
        const GameLock locked(thread->shared->GetLock());
        const std::int32_t state = thread->shared->net_state;
        enumerate = state == static_cast<std::int32_t>(MenuNetState::kConnectionOpen) ||
                    state == static_cast<std::int32_t>(MenuNetState::kSessionSelected);
    }
    if (enumerate) {
        error = FindSessions(thread, &list);
        const GameLock locked(thread->shared->GetLock());
        MenuSharedData* const shared = thread->shared;
        shared->last_error = error;
        shared->status_text = kStatusSessionsListed;
        if (error != NetworkError::kNone) {
            LeaveSession(1, 1);
            (thread->shared)->SetNetError(error);
        }
        shared->sessions = list;
    }
    {
        const GameLock locked(thread->shared->GetLock());
        MenuSharedData* const shared = thread->shared;
        const std::int32_t state = shared->net_state;
        if (state >= static_cast<std::int32_t>(MenuNetState::kSessionSelected) && shared->error_flag == 0) {
            if (state == static_cast<std::int32_t>(MenuNetState::kSessionSelected)) {
                const bool found = shared->sessions.Contains(shared->session);
                if (found) {
                    selected = true;
                    if (error != NetworkError::kNone) {
                        ResetSelectedSession(shared);
                    }
                } else {
                    error = NetworkError::kSessionLost;
                    ResetSelectedSession(shared);
                }
            } else {
                shared->players = thread->session->Players();
            }
        } else {
            shared->ForgetPlayers();
        }
    }
    if (selected) {
        RefreshSelectedPlayers(thread, error);
    }
}  // L destroyed (0x46257d)

}  // namespace s3re::game
