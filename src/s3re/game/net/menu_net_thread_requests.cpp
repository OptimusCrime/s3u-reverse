// The menus' network thread carries out two requests of the menus (Dirk\MenuNetThread.cpp).

#include "game/net/menu_net_thread_requests.h"
#include "game/framework/critical_section.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kStatusConnectionOpen = 0x90011;   // status text ids (+0x78)  // raw-ok: text id
constexpr std::uint32_t kStatusSessionSelected = 0x90013;  // raw-ok: text id

}  // namespace

S3RE_METHOD(0x004602d0, menus::CNetThread::OpenConnection);
S3RE_METHOD(0x00460420, menus::CNetThread::SelectSession);

// Opens the chosen connection for the multiplayer menus and forgets the sessions listed so far.
void menus::CNetThread::OpenConnection(const std::optional<std::string>& address) {
    MenuSharedData* const shared = this->shared;
    shared->BeginNetOperation(false);
    if (!address) {  // (no connection chosen)
        framework::ThrowNetworkError(framework::NetworkError::kInvalidParameters, texts::kDPInitializeConnection);
    }
    session->Connect(*address);
    {
        const GameLock locked(shared->GetLock());
        shared->net_state = static_cast<std::int32_t>(MenuNetState::kConnectionOpen);
        shared->ForgetSessions();
        shared->last_error = framework::NetworkError::kNone;
        shared->status_text = kStatusConnectionOpen;
    }
    shared->EndNetOperation(false);
}

// Remembers the session the player chose in the multiplayer menu's list and forgets the list.
void menus::CNetThread::SelectSession(const framework::CRunningSession& session) {
    MenuSharedData* const shared = this->shared;
    const GameLock locked(shared->GetLock());
    chosen = session;
    shared->net_state = static_cast<std::int32_t>(MenuNetState::kSessionSelected);
    shared->ForgetSessions();
    shared->last_error = framework::NetworkError::kNone;
    shared->status_text = kStatusSessionSelected;
}

}  // namespace s3re::game
