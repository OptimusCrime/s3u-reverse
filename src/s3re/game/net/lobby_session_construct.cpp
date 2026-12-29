// CLobbySession's constructor (0x005c4930, Dirk\lobbyclient.cpp).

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

namespace s3re::game {
void Win32_ThrowOutOfMemory(const char* text, const char* file, std::int32_t line);  // game/framework/win32_errors.cpp

namespace {

constexpr std::uint32_t kFirstPort = 3343;
constexpr std::uint32_t kAddressInUse = 10048;  // WSAEADDRINUSE
constexpr std::uint32_t kProtocolArg = 250;

constexpr std::int32_t kGuardLine = 263;
constexpr std::int32_t kProtocolLine = 296;
constexpr std::int32_t kHelperLine = 300;

void CheckMemory(const void* object, const GameText& what, std::int32_t line) {
    if (object == nullptr) {
        Win32_ThrowOutOfMemory(what.c_str(), texts::kLobbyClientSourceFile.c_str(), line);
    }
}

// Opens the session's socket on the first free port. Without a socket the
// session is one whose connection is lost.
void OpenSocket(lobby::LobbySession* session) {
    try {
        for (std::uint32_t port = kFirstPort;; ++port) {
            try {
                session->Open(port);
                return;
            } catch (lobby::CSocketError* exception) {
                if (exception->GetCode() != kAddressInUse) {
                    throw;
                }
                delete exception;
            }
        }
    } catch (lobby::CSocketError* exception) {
        DebugLog(texts::kLogSocketInitFailed, exception->GetCode());
        session->connectionLost = 1;
        delete exception;
    }
}

}  // namespace

S3RE_METHOD(0x005c4930, lobby::LobbySession::LobbySession);

// Purpose: the lobby client's session: its socket, the connection's protocol
// and the thread that serves them.
lobby::LobbySession::LobbySession() {
    lock = new framework::CCriticalSection();
    CheckMemory(lock, texts::kLpGuard, kGuardLine);
    OpenSocket(this);
    connection = new lobby_protocol::LobbyProtocol(this, &local, kProtocolArg);
    CheckMemory(connection, texts::kLpProtocol, kProtocolLine);
    helperThread = new lobby::CHelperThread(connection, this, lock);
    CheckMemory(helperThread, texts::kLpHelperThread, kHelperLine);
    helperThread->CMessagedThread::Start(framework::AppThread());
}

}  // namespace s3re::game
