// LobbyClient::priv::CHelperThread's constructor, destructor and idle
// handler (the code sits in the DirectX\Dsound.cpp range; OnStart / Main
// are in lobby_helper_thread.cpp). The object (layout lobby::CHelperThread):
// a vbtable pointer at +0 (0x65d00c: the virtual bases CThread at +0x18
// and CMessageQueue at +0x44), the protocol handler (+8), the lobby
// session (+0xc, a LobbyClient::priv::CLobbySession) and the session's
// critical section (+0x10). All thiscall; names are ours.
//
// CHelperThread(protocol, session, lock, mostDerived) (0x005c43c0) ret 0x10:
//   when mostDerived: the vbtable pointer, Win32::CThread::CThread (0x60df70)
//   (0, 0) on +0x18 and Win32::CMessageQueue::CMessageQueue (0x60d690) (0)
//   on +0x44 (constructed-bases flags 1 and 3: when CMessageQueue's
//   constructor throws, ~CThread 0x60dff0 on +0x1c). Then Win32::
//   CMessagedThread::CMessagedThread (0x60f290) (0, 0, 0) on the object
//   (when it throws: the member at +0x44 destroyed (0x5befd0) if flag 2,
//   ~CThread on +0x1c if flag 1), the three fields, and the virtual bases'
//   vtables (0x65cfe8 and 0x65cfdc at the CThread base and 4 bytes after
//   it, 0x65cfcc at the CMessageQueue base) and vtordisps (the dword before
//   each base: its offset minus 0x18 / 0x44), both read through the
//   vbtable. EAX = this.
// ~CHelperThread (0x005c44a0): entered with ECX = object + 0x1c; the same
//   five vtable / vtordisp stores, then Win32::CMessagedThread::
//   ~CMessagedThread (0x60f340) on ECX - 0xc as a tail jump. EAX: its.
// OnIdle (0x005c4520, was Sound_sub_5c4520): the CMessageQueue's idle
//   slot 1 (through the vtordisp thunk 0x5e16e0: ECX = object + 0x44).
//   With a 64 KB frame buffer and timeGetTime (through the import
//   0x655358; called twice, the first result unused): the session's virtual
//   slot 0 (500, 0) (probably a socket wait of 500 ms); when that took 2000
//   ms or more (signed difference), DebugLog "LOB: Sehr lange 500
//   Millisekunden %i" (0x7a1380) with a new difference. A Lobby::
//   CSocketError* caught around these: under the session's lock (Win32::
//   CLock 0x60da00 / 0x60da20), ReportConnectionError (0x5c4fe0) on the
//   session, the error deleted (its slot 0 with 1) and WM_QUIT posted to
//   the thread (CMessagedThread::PostThreadMessage 0x60f480 (0x12, 0, 0)).
//   Then under the lock: while the session has data (0x5eeaf0, AL), it
//   receives a frame (0x5ee5d0 (buffer, 0x10000, &id): EAX the length)
//   that the protocol handler takes (0x6075b0 (id, buffer, length)); when
//   the handler's 0x608ee0 (id) gives AL = 0, the session's 0x5eea60 (id).
//   After the loop the protocol handler's 0x607390. A CSocketError*
//   caught in the loop or there: reported as above (no second lock; 0x607390
//   skipped). Then the lock's release.
//   EAX: ~CLock's. The catch clauses are written with SEH (__except with
//   msvc6::MatchPointerCatch), which runs them after the unwinding as
//   MSVC's do.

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
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "system/clock.h"
#include "game/framework/thread_layout.h"
#include "msvc6/throw.h"
#include "msvc6/try_finally.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::msvc6 {
void __cdecl JmpThunk_5befd0();                                             // msvc6/thunks_adjustor.cpp
}  // namespace s3re::msvc6

namespace s3re::game {
std::uint32_t __fastcall Win32_CMessagedThread_PostThreadMessage(
    s3re::game::framework::CMessagedThread* self, void*, std::uint32_t message, std::uintptr_t wParam,
    std::uintptr_t lParam);                                                 // game/framework/win32_synchronize.cpp
}  // namespace s3re::game

namespace s3re::game {

using lobby::CHelperThread;

using Thread0Fn = std::uint32_t(__fastcall*)(void* self, void* edx);

s3re::game::lobby::CHelperThread* __fastcall LobbyClient_CHelperThread_Construct(s3re::game::lobby::CHelperThread* self, void* edx, lobby_protocol::LobbyProtocol* protocol,
                                                            s3re::game::lobby::LobbySession* session, s3re::game::framework::CCriticalSection* lock,
                                                            std::uint32_t mostDerived);
void __fastcall LobbyClient_CHelperThread_Destroy(framework::ThreadThis<CHelperThread>* self, void* edx);
void __fastcall LobbyClient_CHelperThread_OnIdle(framework::QueueOverrideThis<CHelperThread>* self, void* edx);

namespace {

constexpr std::uintptr_t kPostThreadMessage = 0x0060f480;      // Win32::CMessagedThread::PostThreadMessage
constexpr std::uintptr_t kLockConstruct = 0x0060da00;          // Win32::CLock::CLock(section)
constexpr std::uintptr_t kLockDestroy = 0x0060da20;            // Win32::CLock::~CLock
constexpr std::uintptr_t kReportConnectionError = 0x005c4fe0;  // CLobbySession::ReportConnectionError(error)
constexpr std::uintptr_t kSessionHasData = 0x005eeaf0;         // the session's "data waiting" test (AL)
constexpr std::uintptr_t kSessionReceive = 0x005ee5d0;         // (buffer, size, &id) -> length
constexpr std::uintptr_t kSessionRelease = 0x005eea60;         // (id)
constexpr std::uintptr_t kProtocolTake = 0x006075b0;           // the protocol handler: (id, buffer, length)
constexpr std::uintptr_t kProtocolKeeps = 0x00608ee0;          // (id) -> AL
constexpr std::uintptr_t kProtocolIdle = 0x00607390;

constexpr std::uint32_t kWmQuit = 0x12;
constexpr std::uint32_t kFrameBytes = 0x10000;
constexpr std::uint32_t kWaitMilliseconds = 500;
constexpr std::int32_t kSlowWaitMilliseconds = 2000;

lobby_protocol::LobbyProtocol* Pointer(lobby_protocol::LobbyProtocol* value) { return value; }
std::uint8_t* Bytes(void* p) { return static_cast<std::uint8_t*>(p); }

// The catch clauses' filter: a Lobby::CSocketError* (its pointer kept).
int CatchSocketError(msvc6::Thrown info, framework::CException** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(info, type_descriptor::kCSocketErrorPointer,
                                                             ".PAVCSocketError@Lobby@@");
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

// The catch blocks' body: the error reported to the session and deleted,
// the thread told to quit.
void ReportSocketError(CHelperThread* thread, framework::CException* error) {
    thread->session->ReportConnectionError(error);
    if (error != nullptr) {
        msvc6::DeleteCaughtException(error);
    }
    thread->Post(kWmQuit, 0, 0);
}

// The first catch block: the report under the session's lock.
void ReportSocketErrorLocked(CHelperThread* thread, framework::CException* error) {
    framework::CLock lock{};  // Win32::CLock (one dword)
    lock.Lock(thread->lock);
    S3RE_TRY {
        ReportSocketError(thread, error);
    } S3RE_FINALLY {
        lock.Unlock();
    } S3RE_END;
}

// The wait on the session, with the log of a slow one.
void WaitForSession(CHelperThread* thread) {
    Milliseconds();  // (asked twice, as the original does)
    const std::uint32_t start = Milliseconds();
    thread->session->Wait(kWaitMilliseconds, 0);
    if (static_cast<std::int32_t>(Milliseconds() - start) >= kSlowWaitMilliseconds) {
        GameDebugLog(texts::kLobVeryLongWait, Milliseconds() - start);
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
        if (static_cast<std::uint8_t>(
                protocol->HasPlayer(from)) == 0) {
            session->RemoveSender(from);
        }
    }
}

void ReceiveFramesLocked(CHelperThread* thread, framework::CLock* lock, char* buffer) {
    S3RE_TRY {
        framework::CException* error = nullptr;
        S3RE_TRY_CATCH {
            ReceiveFrames(thread, buffer);
            thread->protocol->UpdatePlayers();
        } S3RE_CATCH(CatchSocketError(S3RE_THROWN, &error)) {
            ReportSocketError(thread, error);
        } S3RE_CATCH_END
    } S3RE_FINALLY {
        if (S3RE_UNWINDING) {
            lock->Unlock();
        }
    } S3RE_END;
}

}  // namespace

using Thread4Fn = decltype(&LobbyClient_CHelperThread_Construct);
S3RE_HOOK(0x005c43c0, LobbyClient_CHelperThread_Construct, Thread4Fn, Original_LobbyClient_CHelperThread_Construct,
          LobbyClient_CHelperThread_Construct);

// The class's vtables (the constructor and the destructor store them).
static void StoreHelperThreadVtables([[maybe_unused]] CHelperThread* self) {
    S3RE_ORIGINAL_VTABLE(static_cast<framework::CThread*>(self), kCHelperThreadThreadBase);
    S3RE_ORIGINAL_VTABLE(static_cast<framework::CWin32Handle*>(self), kCHelperThreadThreadBase2);
    S3RE_ORIGINAL_VTABLE(static_cast<framework::CMessageQueue*>(self), kCHelperThreadQueueBase);
}

CHelperThread::CHelperThread(lobby_protocol::LobbyProtocol* frameHandler, LobbySession* servedSession,
                           framework::CCriticalSection* sessionLock)
    : CThread(0, 0, S3RE_ORIGINAL_VBTABLE(this, 0, kCHelperThread)),
      CMessageQueue(0u),
      CMessagedThread(0, 0),
      protocol(frameHandler),
      session(servedSession),
      lock(sessionLock) {
    S3RE_PART_FUNCTION(HelperThread_ConstructPart, 24);
    StoreHelperThreadVtables(this);
}

CHelperThread::~CHelperThread() noexcept(false) {
    S3RE_PART_FUNCTION(HelperThread_DestroyPart, 4);
    StoreHelperThreadVtables(this);
}

// Both under their second names (S3RE_PART_FUNCTION). The destructor gets the
// CThread, the hooked function its CWin32Handle part.
extern "C" {
S3RE_CONSTRUCT_PART(CHelperThread, HelperThread_ConstructPart, lobby_protocol::LobbyProtocol* protocol,
                    lobby::LobbySession* session, framework::CCriticalSection* lock, std::uint32_t mostDerived);
S3RE_DESTROY_PART(framework::CThread, HelperThread_DestroyPart);
}

// Purpose: constructor of the lobby client's worker thread (it serves the
// session's socket and hands the frames to the protocol handler).
s3re::game::lobby::CHelperThread* __fastcall LobbyClient_CHelperThread_Construct(CHelperThread* thread, void* /*edx*/, lobby_protocol::LobbyProtocol* protocol,
                                                            s3re::game::lobby::LobbySession* session, s3re::game::framework::CCriticalSection* lock,
                                                            std::uint32_t mostDerived) {
    return HelperThread_ConstructPart(thread, S3RE_PART_EDX(nullptr) protocol, session, lock, mostDerived);
}

S3RE_HOOK(0x005c44a0, LobbyClient_CHelperThread_Destroy, decltype(&LobbyClient_CHelperThread_Destroy), Original_LobbyClient_CHelperThread_Destroy,
          LobbyClient_CHelperThread_Destroy);

// Purpose: destructor of the lobby client's worker thread.
void __fastcall LobbyClient_CHelperThread_Destroy(framework::ThreadThis<CHelperThread>* self, void* /*edx*/) {
    HelperThread_DestroyPart(framework::ObjectOfHandle<framework::CThread>(self));
}

S3RE_HOOK(0x005c4520, LobbyClient_CHelperThread_OnIdle, decltype(&LobbyClient_CHelperThread_OnIdle), Original_LobbyClient_CHelperThread_OnIdle,
          LobbyClient_CHelperThread_OnIdle);

// Purpose: the worker thread's idle work: waits up to half a second on the
// lobby socket and hands every received frame to the protocol handler; a
// socket error is reported to the session and ends the thread.
void __fastcall LobbyClient_CHelperThread_OnIdle(framework::QueueOverrideThis<CHelperThread>* self, void* /*edx*/) {
    CHelperThread* const thread = framework::ObjectFromQueue(self);
    char buffer[kFrameBytes];
    framework::CException* error = nullptr;
    S3RE_TRY_CATCH {
        WaitForSession(thread);
    } S3RE_CATCH(CatchSocketError(S3RE_THROWN, &error)) {
        ReportSocketErrorLocked(thread, error);
    } S3RE_CATCH_END
    framework::CLock lock{};  // Win32::CLock (one dword)
    lock.Lock(thread->lock);
    ReceiveFramesLocked(thread, &lock, buffer);
    lock.Unlock();
}

void CHelperThread::OnIdle() {
    LobbyClient_CHelperThread_OnIdle(framework::QueueOverridePlace(this), nullptr);
}

}  // namespace s3re::game
