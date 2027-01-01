// The menus' network thread refreshes and sends lists (Dirk\MenuNetThread.cpp).

#include "containers/vector.h"
#include "game/framework/critical_section.h"
#include "game/net/ftp_thread_layout.h"
#include "game/framework/framework_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/globals.h"
#include "game/net/menu_net_thread_layout.h"
#include "game/net/menu_shared_layout.h"
#include "game/net/net_session_layout.h"
#include "game/ui/game_settings_layout.h"
#include "registration.h"
#include "game/framework/running_session.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace s3re::game {

namespace {

using KeyVector = containers::Vector<unsigned short>;
constexpr std::int32_t kNoPlayer = -1;
constexpr std::uint32_t kStatusConnectionsRefreshed = 0x90010;  // raw-ok: text id
constexpr std::uint32_t kStatusSessionsReset = 0x90010;         // raw-ok: text id

using Member0 = std::uint32_t (*)(std::uint32_t);
using Member1 = std::uint32_t (*)(std::uint32_t, std::uint32_t a);

}  // namespace

S3RE_METHOD(0x00460120, menus::CNetThread::RefreshConnections);
S3RE_METHOD(0x00462650, menus::CNetThread::SendTypedKeys);
S3RE_METHOD(0x00461a20, menus::CNetThread::ResetSessions);
S3RE_METHOD(0x004653f0, menus::CFTPThread::ResponseText);

// Stores the list of available connections for the multiplayer menu in the shared menu data: TCP/IP, if this computer
// has a network.
void menus::CNetThread::RefreshConnections() {
    const menus::CNetThread* const thread = this;
    const GameLock locked(thread->shared->GetLock());
    thread->shared->net_state = static_cast<std::int32_t>(MenuNetState::kIdle);
    if (thread->shared->connections.empty() && host::HasNetwork()) {
        thread->shared->connections.Append("Internet TCP/IP Connection For DirectPlay");  // (the name it always had)
    }
    thread->shared->last_error = framework::NetworkError::kNone;
    thread->shared->status_text = kStatusConnectionsRefreshed;
}

// While joining or hosting a network game, sends the keys the local player typed (in the game setup's chat) through the
// net session.
void menus::CNetThread::SendTypedKeys() {
    KeyVector keys;
    {
        const GameLock locked(shared->GetLock());
        const auto state = static_cast<MenuNetState>(shared->net_state);
        const auto player = static_cast<std::int32_t>(g_gameSettings->LocalPlayerId());
        if ((state != MenuNetState::kJoin && state != MenuNetState::kCreate) || player == kNoPlayer) {
            return;
        }
        keys = g_gameSettings->PlayerSetupById(static_cast<std::uint32_t>(player))->TakeTypedKeys();
    }
    if (!keys.empty()) {
        session->SendTypedKeys(keys);
    }
}

// Moves the multiplayer menu's net state to `state` and forgets the listed sessions and the chosen one (used by the
// menu net thread's step when a connection or session is closed or fails).
void menus::CNetThread::ResetSessions(std::uint32_t state) {
    const menus::CNetThread* const thread = this;
    const GameLock locked(thread->shared->GetLock());
    thread->shared->net_state = static_cast<std::int32_t>(state);
    thread->shared->ForgetSessions();
    thread->shared->unk074 = nullptr;
    thread->shared->last_error = framework::NetworkError::kNone;
    thread->shared->status_text = kStatusSessionsReset;
    thread->shared->session = framework::CRunningSession();
}

// A copy of the FTP transfer's text, probably the server's last response (read when the transfer failed with an
// extended error).
const std::string& menus::CFTPThread::ResponseText() const { return status; }

}  // namespace s3re::game
