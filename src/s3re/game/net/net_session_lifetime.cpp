// The network session's construction and end (Dirk\Net.cpp).

#include "game/framework/directx_drawer.h"
#include "game/framework/critical_section.h"
#include "game/framework/directx_input_layout.h"
#include "game/framework/netsession_layout.h"
#include "game/ui/game_settings_layout.h"
#include "game/debug_log.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/framework/network_error.h"
#include "game/globals.h"
#include "game/net/net_session_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {}  // namespace s3re::game

namespace s3re::game {

namespace {

// The fields about the players, as at the start.
void ResetPlayerFields(net::NetSession* session) {
    session->local_player = nullptr;
    session->remote_player = nullptr;
    std::memset(&session->closed, 0, offsetof(net::NetSession, sync_list) - offsetof(net::NetSession, closed));
}

}  // namespace

S3RE_METHOD(0x0046f9c0, net::NetSession::NetSession);
S3RE_METHOD(0x0046fad0, net::NetSession::~NetSession);
S3RE_METHOD(0x00470170, net::NetSession::CloseSession);

// Builds the game's network session object (the session with the game's GUID, its player names and the sync table).
net::NetSession::NetSession() : CGameNetSession(g_applicationGuid.get()) { ResetPlayerFields(this); }

namespace {}  // namespace

net::NetSession::~NetSession() noexcept(false) = default;

// Closes the network session when a multiplayer game is left: resets the game settings, forgets the local player and
// the sync entries and closes the session.
namespace {

// Closes the session; a network error (on a LAN host after New Game, every time) is of no interest any more.
void CloseAndForgetErrors(net::NetSession* self) {
    try {
        self->DPClose();
    } catch (framework::NetworkException* caught) {
        delete caught;
    }
}

// CloseSession's work under the lock.
void CloseUnderLock(net::NetSession* self) {
    DebugLog(texts::kNetCloseSession);
    g_gameSettings.get().Reset();
    ResetPlayerFields(self);
    self->sync_list.Clear();
    CloseAndForgetErrors(self);
}

}  // namespace

void net::NetSession::CloseSession() {
    framework::CCriticalSection* const settings =
        static_cast<framework::CCriticalSection*>(ReturnThis(&g_gameSettings.get()));
    const GameLock locked(settings);
    CloseUnderLock(this);
}

}  // namespace s3re::game
