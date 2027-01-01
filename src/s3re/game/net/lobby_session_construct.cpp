// The lobby session's constructor (Dirk\lobbyclient.cpp).

#include "game/framework/win32_errors.h"
#include "game/debug_log.h"
#include "game/framework/app_thread.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/lobby_errors_layout.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>
#include <memory>

namespace s3re::game {

namespace {

constexpr std::uint32_t kFirstPort = 3343;
constexpr std::uint32_t kAddressInUse = 10048;  // WSAEADDRINUSE
constexpr std::uint32_t kProtocolArg = 250;

// Opens the session's socket on the first free port. Without a socket the
// session is one whose connection is lost.
void OpenSocket(lobby::LobbySession* session) {
    try {
        for (std::uint32_t port = kFirstPort;; ++port) {
            try {
                session->Open(port);
                return;
            } catch (const lobby::CSocketError& exception) {
                if (exception.GetCode() != kAddressInUse) {
                    throw;
                }
            }
        }
    } catch (const lobby::CSocketError& exception) {
        DebugLog(texts::kLogSocketInitFailed, exception.GetCode());
        session->connectionLost = 1;
    }
}

}  // namespace

S3RE_METHOD(0x005c4930, lobby::LobbySession::LobbySession);

// The lobby client's session: its socket, the connection's protocol and the thread that serves them.
lobby::LobbySession::LobbySession() {
    lock = std::make_unique<framework::CCriticalSection>();
    OpenSocket(this);
    connection = std::make_unique<lobby_protocol::LobbyProtocol>(this, &local, kProtocolArg);
    helperThread = std::make_unique<lobby::CHelperThread>(connection.get(), this, lock.get());
    helperThread->CMessagedThread::Start(framework::AppThread());
}

lobby::LobbySession::LobbySession(Offline) {
    lock = std::make_unique<framework::CCriticalSection>();
    connection = std::make_unique<lobby_protocol::LobbyProtocol>(this, &local, kProtocolArg);
}

}  // namespace s3re::game
