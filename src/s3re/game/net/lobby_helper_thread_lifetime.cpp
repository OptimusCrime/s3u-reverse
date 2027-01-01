// The lobby client's worker thread: its construction, its end and the work it does while no message waits.

#include "game/framework/critical_section.h"
#include "game/net/lobby_errors_layout.h"
#include "game/framework/virtuals.h"
#include "game/net/lobby_udp_session_layout.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "game/global_access.h"
#include "game/globals.h"
#include "game/net/lobby_client_layout.h"
#include "game/net/protocol_layout.h"
#include "game/texts.h"
#include "registration.h"
#include "system/clock.h"
#include "game/framework/thread_layout.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

using lobby::CHelperThread;

namespace {

constexpr std::uint32_t kWmQuit = 0x12;
constexpr std::uint32_t kFrameBytes = 0x10000;
constexpr std::uint32_t kWaitMilliseconds = 500;
constexpr std::int32_t kSlowWaitMilliseconds = 2000;

lobby_protocol::LobbyProtocol* Pointer(lobby_protocol::LobbyProtocol* value) { return value; }

// The error reported to the session, the thread told to quit.
void ReportSocketError(CHelperThread* thread, framework::CException* error) {
    thread->session->ReportConnectionError(error);

    delete error;

    thread->Post(kWmQuit, 0, 0);
}

// The report under the session's lock.
void ReportSocketErrorLocked(CHelperThread* thread, framework::CException* error) {
    const GameLock locked(thread->lock);
    ReportSocketError(thread, error);
}

// The wait on the session, with the log of a slow one.
void WaitForSession(CHelperThread* thread) {
    Milliseconds();
    const std::uint32_t start = Milliseconds();
    thread->session->Wait(kWaitMilliseconds, 0);
    if (static_cast<std::int32_t>(Milliseconds() - start) >= kSlowWaitMilliseconds) {
        DebugLog(texts::kLobVeryLongWait, Milliseconds() - start);
    }
}

// Hands every waiting frame to the protocol handler.
void ReceiveFrames(CHelperThread* thread, char* buffer) {
    lobby::LobbySession* const session = thread->session;
    lobby_protocol::LobbyProtocol* const protocol = Pointer(thread->protocol);
    std::uint32_t capacity = kFrameBytes;
    while (static_cast<std::uint8_t>(session->IsReadable()) != 0) {
        lobby::SocketAddress* from;  // written by the receive
        const std::uint32_t length = session->Receive(buffer, capacity, &from);
        protocol->ReceiveData(from, buffer, length);
        if (static_cast<std::uint8_t>(protocol->HasPlayer(from)) == 0) {
            session->RemoveSender(from);
        }
    }
}

void ReceiveFramesLocked(CHelperThread* thread, framework::CLock* lock, char* buffer) {
    try {
        try {
            ReceiveFrames(thread, buffer);
            thread->protocol->UpdatePlayers();
        } catch (lobby::CSocketError* error) {
            ReportSocketError(thread, error);
        }
    } catch (...) {
        lock->Unlock();
        throw;
    }
}

}  // namespace

static void StoreHelperThreadVtables([[maybe_unused]] CHelperThread* self) {}

CHelperThread::CHelperThread(lobby_protocol::LobbyProtocol* frameHandler, LobbySession* servedSession,
                             framework::CCriticalSection* sessionLock)
    : CThread(0, 0),
      CMessageQueue(nullptr),
      CMessagedThread(0, 0),
      protocol(frameHandler),
      session(servedSession),
      lock(sessionLock) {
    StoreHelperThreadVtables(this);
}

CHelperThread::~CHelperThread() noexcept(false) { StoreHelperThreadVtables(this); }

S3RE_METHOD(0x005c4520, CHelperThread::OnIdle);

// The worker thread's idle work: waits up to half a second on the lobby socket and hands every received frame to the
// protocol handler; a socket error is reported to the session and ends the thread.
void CHelperThread::OnIdle() {
    char buffer[kFrameBytes];
    try {
        WaitForSession(this);
    } catch (lobby::CSocketError* error) {
        ReportSocketErrorLocked(this, error);
    }
    framework::CLock lock{};  // Win32::CLock (one dword)
    lock.Lock(this->lock);
    ReceiveFramesLocked(this, &lock, buffer);
    lock.Unlock();
}

}  // namespace s3re::game
