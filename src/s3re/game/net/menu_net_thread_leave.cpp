// The menus' network thread leaves a session (Dirk\MenuNetThread.cpp).

#include "game/framework/critical_section.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/call.h"
#include "game/framework/local_player.h"
#include "game/framework/framework_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "game/ui/lobby_manager_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kStatusLeft = 0x90013;   // status text id  // raw-ok: text id
constexpr std::uint32_t kManagerInGame = 5;      // the lobby manager's state that is told
constexpr std::uint32_t kNoState = 0xffffffffu;  // ChangeState's first argument

}  // namespace

S3RE_METHOD(0x00461c00, menus::CNetThread::LeaveSession);

// Takes the local player out of the list, resets the shared state to `state`, tells the lobby when a lobby game was
// running and closes the session.
void menus::CNetThread::LeaveSession(std::uint32_t state, std::uint32_t setRequest) {
    this->shared->BeginNetOperation(setRequest);
    if (const std::int32_t index = waits.IndexOf(framework::CLocalPlayer::WaitableOf(local_player));
        index != containers::kNotFound) {
        waits.RemoveAt(index);
    }

    // the shared state
    {
        const GameLock locked(this->shared->GetLock());
        auto* const shared = this->shared;
        shared->net_state = static_cast<std::int32_t>(state);
        if ((setRequest & 0xff) != 0) {
            shared->requested_state = static_cast<std::int32_t>(state);
        }
        shared->local_player = nullptr;
        local_player = nullptr;
        shared->players.Clear();
        shared->last_error = framework::NetworkError::kNone;
        shared->status_text = kStatusLeft;
    }

    // tell the lobby
    {
        const GameLock locked(this->shared->GetLock());
        auto* const shared = this->shared;
        if (shared->online != 0 && shared->lobby_manager->GetState() == kManagerInGame) {
            std::string text(texts::kEmpty.c_str());
            const lobby::Group none;
            shared->lobby_manager->ChangeState(kNoState, &none, &text);
        }
    }
    session->CloseSession();
    (this->shared)->EndNetOperation(setRequest);
}

}  // namespace s3re::game
