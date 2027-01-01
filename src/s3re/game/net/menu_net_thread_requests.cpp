// Menus::CNetThread's handlers of two menu requests (Dirk\MenuNetThread.cpp,
// wip/net-r16; called by its step, slot 9 0x45f4c0). thiscall; the thread's
// fields in menu_net_thread.cpp (+0x44 the CMenuSharedData, layout in
// net/menu_shared_layout.h; +0x48 the CNetSession; +0x70 the chosen
// DirectX::CRunningSession, its string at +0xc0). Both take their argument
// by value and destroy it at the end.

#include "game/framework/critical_section.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>

namespace s3re::game {

namespace {

constexpr std::uint32_t kStatusConnectionOpen = 0x90011;   // status text ids (+0x78)  // raw-ok: text id
constexpr std::uint32_t kStatusSessionSelected = 0x90013;  // raw-ok: text id

}  // namespace

void MenuCNetThread_OpenConnection(menus::CNetThread* self, const std::optional<std::string>& address);
void MenuCNetThread_SelectSession(menus::CNetThread* self, const framework::CRunningSession& session);

S3RE_FUNCTION(0x004602d0, MenuCNetThread_OpenConnection);
S3RE_FUNCTION(0x00460420, MenuCNetThread_SelectSession);

// Purpose: Opens the chosen connection for the
// multiplayer menus and forgets the sessions listed so far.
void MenuCNetThread_OpenConnection(menus::CNetThread* self, const std::optional<std::string>& address) {
    MenuSharedData* const shared = self->shared;
    shared->BeginNetOperation(0);
    if (!address) {  // (no connection chosen)
        framework::ThrowNetworkError(framework::NetworkError::kInvalidParameters, texts::kDPInitializeConnection);
    }
    self->session->Connect(*address);
    {
        const GameLock locked(shared->GetLock());
        shared->net_state = static_cast<std::int32_t>(MenuNetState::kConnectionOpen);
        shared->ForgetSessions();
        shared->last_error = framework::NetworkError::kNone;
        shared->status_text = kStatusConnectionOpen;
    }
    shared->EndNetOperation(0);
}

// Purpose: Remembers the session the player chose in the multiplayer menu's
// list and forgets the list.
void MenuCNetThread_SelectSession(menus::CNetThread* self, const framework::CRunningSession& session) {
    MenuSharedData* const shared = self->shared;
    const GameLock locked(shared->GetLock());
    self->chosen = session;
    shared->net_state = static_cast<std::int32_t>(MenuNetState::kSessionSelected);
    shared->ForgetSessions();
    shared->last_error = framework::NetworkError::kNone;
    shared->status_text = kStatusSessionSelected;
}

}  // namespace s3re::game
