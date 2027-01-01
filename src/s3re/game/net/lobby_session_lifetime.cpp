// The lobby session's end.

#include "game/net/protocol_layout.h"
#include "game/framework/thread_layout.h"
#include "game/net/lobby_udp_session_layout.h"
#include "game/framework/framework_layout.h"
#include "game/call.h"
#include "game/framework/exceptions.h"
#include "game/net/lobby_client_layout.h"
#include "registration.h"
#include "msvc6/game_heap.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using lobby::LobbySession;

namespace {

constexpr std::uint32_t kWmQuit = 0x12;
constexpr std::uint32_t kStopWaitMilliseconds = 5000;

// The quit message and the wait for the thread's end.
void QuitAndWait(framework::CMessagedThread* thread) {
    thread->Post(kWmQuit, 0, 0);
    thread->Wait(kStopWaitMilliseconds, true);
}

}  // namespace

S3RE_METHOD(0x005c4f30, lobby::LobbySession::StopHelperThread);

// Stops the session's helper thread (a quit message, up to five seconds' wait) and deletes it.
void lobby::LobbySession::StopHelperThread() {
    LobbySession* const session = this;
    if (session->helperThread != nullptr) {
        try {
            QuitAndWait(session->helperThread);
        } catch (framework::CHResult* error) {
            delete error;
        }
        if (session->helperThread != nullptr) {
            delete static_cast<framework::CThread*>(session->helperThread);
        }
    }
    session->helperThread = nullptr;
}

S3RE_METHOD(0x005c4d30, lobby::LobbySession::~LobbySession);

// Destructor of the lobby client's session: stops its helper thread, deletes the connection and the lock, and destroys
// its lists.
lobby::LobbySession::~LobbySession() noexcept(false) {
    StopHelperThread();
    delete connection;
    connection = nullptr;
    delete lock;
    lock = nullptr;
    Close();
}

}  // namespace s3re::game
