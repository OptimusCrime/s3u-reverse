// LobbyClient::priv::CHelperThread's constructor, destructor and idle
// handler (the code sits in the DirectX\Dsound.cpp range; OnStart / Main
// are in lobby_helper_thread.cpp). The object (layout lobby::HelperThread):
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
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/framework/thread_layout.h"
#include "msvc6/throw.h"

#include <windows.h>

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

using lobby::HelperThread;

using Thread0Fn = std::uint32_t(__fastcall*)(void* self, void* edx);

s3re::game::lobby::HelperThread* __fastcall LobbyClient_CHelperThread_Construct(s3re::game::lobby::HelperThread* self, void* edx, lobby_protocol::LobbyProtocol* protocol,
                                                            s3re::game::lobby::LobbySession* session, s3re::game::framework::CCriticalSection* lock,
                                                            std::uint32_t mostDerived);
void __fastcall LobbyClient_CHelperThread_Destroy(framework::ThreadThis<HelperThread>* self, void* edx);
void __fastcall LobbyClient_CHelperThread_OnIdle(framework::QueueOverrideThis<HelperThread>* self, void* edx);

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

#if S3RE_WITH_TESTS
std::uint32_t Word(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }
std::uint32_t& At(void* p, std::int32_t offset) {
    return *reinterpret_cast<std::uint32_t*>(static_cast<std::uint8_t*>(p) + offset);
}
#endif  // S3RE_WITH_TESTS
lobby_protocol::LobbyProtocol* Pointer(lobby_protocol::LobbyProtocol* value) { return value; }
std::uint8_t* Bytes(void* p) { return static_cast<std::uint8_t*>(p); }

// The catch clauses' filter: a Lobby::CSocketError* (its pointer kept).
int CatchSocketError(const EXCEPTION_POINTERS* info, framework::CException** caught) {
    const msvc6::CatchMatch match = msvc6::MatchPointerCatch(info->ExceptionRecord, type_descriptor::kCSocketErrorPointer,
                                                             ".PAVCSocketError@Lobby@@");
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// The catch blocks' body: the error reported to the session and deleted,
// the thread told to quit.
void ReportSocketError(HelperThread* thread, framework::CException* error) {
    thread->session->ReportConnectionError(error);
    if (error != nullptr) {
        msvc6::DeleteCaughtException(error);
    }
    thread->Post(kWmQuit, 0, 0);
}

// The first catch block: the report under the session's lock.
void ReportSocketErrorLocked(HelperThread* thread, framework::CException* error) {
    framework::CLock lock{};  // Win32::CLock (one dword)
    lock.Lock(thread->lock);
    __try {
        ReportSocketError(thread, error);
    } __finally {
        lock.Unlock();
    }
}

// The wait on the session, with the log of a slow one.
void WaitForSession(HelperThread* thread) {
    const auto timeGetTime = g_importTimeGetTime.get();
    timeGetTime();
    const std::uint32_t start = timeGetTime();
    thread->session->Wait(kWaitMilliseconds, 0);
    if (static_cast<std::int32_t>(timeGetTime() - start) >= kSlowWaitMilliseconds) {
        GameDebugLog(texts::kLobVeryLongWait, timeGetTime() - start);
    }
}

// Hands every waiting frame to the protocol handler.
void ReceiveFrames(HelperThread* thread, char* buffer) {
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

void ReceiveFramesLocked(HelperThread* thread, framework::CLock* lock, char* buffer) {
    __try {
        framework::CException* error = nullptr;
        __try {
            ReceiveFrames(thread, buffer);
            thread->protocol->UpdatePlayers();
        } __except (CatchSocketError(GetExceptionInformation(), &error)) {
            ReportSocketError(thread, error);
        }
    } __finally {
        if (AbnormalTermination()) {
            lock->Unlock();
        }
    }
}

}  // namespace

using Thread4Fn = decltype(&LobbyClient_CHelperThread_Construct);
S3RE_HOOK(0x005c43c0, LobbyClient_CHelperThread_Construct, Thread4Fn, Original_LobbyClient_CHelperThread_Construct,
          LobbyClient_CHelperThread_Construct);

// The class's vtables (the constructor and the destructor store them).
static void StoreHelperThreadVtables([[maybe_unused]] HelperThread* self) {
    S3RE_ORIGINAL_VTABLE(static_cast<framework::CThread*>(self), kCHelperThreadThreadBase);
    S3RE_ORIGINAL_VTABLE(static_cast<framework::CWin32Handle*>(self), kCHelperThreadThreadBase2);
    S3RE_ORIGINAL_VTABLE(static_cast<framework::CMessageQueue*>(self), kCHelperThreadQueueBase);
}

HelperThread::HelperThread(lobby_protocol::LobbyProtocol* frameHandler, LobbySession* servedSession,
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

HelperThread::~HelperThread() noexcept(false) {
    S3RE_PART_FUNCTION(HelperThread_DestroyPart, 4);
    StoreHelperThreadVtables(this);
}

// Both under their second names (S3RE_PART_FUNCTION). The destructor gets the
// CThread, the hooked function its CWin32Handle part.
extern "C" {
HelperThread* __fastcall HelperThread_ConstructPart(HelperThread* self, S3RE_PART_EDX(void* edx)
                                                    lobby_protocol::LobbyProtocol* protocol,
                                                    lobby::LobbySession* session, framework::CCriticalSection* lock,
                                                    std::uint32_t mostDerived) noexcept(false);
void __fastcall HelperThread_DestroyPart(framework::CThread* self) noexcept(false);
}

// Purpose: constructor of the lobby client's worker thread (it serves the
// session's socket and hands the frames to the protocol handler).
s3re::game::lobby::HelperThread* __fastcall LobbyClient_CHelperThread_Construct(HelperThread* thread, void* /*edx*/, lobby_protocol::LobbyProtocol* protocol,
                                                            s3re::game::lobby::LobbySession* session, s3re::game::framework::CCriticalSection* lock,
                                                            std::uint32_t mostDerived) {
    return HelperThread_ConstructPart(thread, S3RE_PART_EDX(nullptr) protocol, session, lock, mostDerived);
}

S3RE_HOOK(0x005c44a0, LobbyClient_CHelperThread_Destroy, decltype(&LobbyClient_CHelperThread_Destroy), Original_LobbyClient_CHelperThread_Destroy,
          LobbyClient_CHelperThread_Destroy);

// Purpose: destructor of the lobby client's worker thread.
void __fastcall LobbyClient_CHelperThread_Destroy(framework::ThreadThis<HelperThread>* self, void* /*edx*/) {
    HelperThread_DestroyPart(framework::ObjectOfHandle<framework::CThread>(self));
}

S3RE_HOOK(0x005c4520, LobbyClient_CHelperThread_OnIdle, decltype(&LobbyClient_CHelperThread_OnIdle), Original_LobbyClient_CHelperThread_OnIdle,
          LobbyClient_CHelperThread_OnIdle);

// Purpose: the worker thread's idle work: waits up to half a second on the
// lobby socket and hands every received frame to the protocol handler; a
// socket error is reported to the session and ends the thread.
void __fastcall LobbyClient_CHelperThread_OnIdle(framework::QueueOverrideThis<HelperThread>* self, void* /*edx*/) {
    HelperThread* const thread = framework::ObjectFromQueue(self);
    char buffer[kFrameBytes];
    framework::CException* error = nullptr;
    __try {
        WaitForSession(thread);
    } __except (CatchSocketError(GetExceptionInformation(), &error)) {
        ReportSocketErrorLocked(thread, error);
    }
    framework::CLock lock{};  // Win32::CLock (one dword)
    lock.Lock(thread->lock);
    ReceiveFramesLocked(thread, &lock, buffer);
    lock.Unlock();
}

void HelperThread::OnIdle() {
    LobbyClient_CHelperThread_OnIdle(framework::QueueOverridePlace(this), nullptr);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyHelperThreadLifetime: the three functions on an object at world +
// 0x40 (random bytes; the constructor without mostDerived and the
// destructor use a vbtable of random offsets in the world) with recording
// callee stubs. One call per case may throw (a CSocketError*, which OnIdle
// catches, or a CHResult*, which it doesn't); the test catches what comes
// out. OnIdle: the session at world + 0x200 with a vtable of ours (its slot
// 0 recorded), a fake clock in the timeGetTime import (steps per call drawn
// per case), the receive loop's length drawn per case, the frame buffer
// (a stack address) left out of the comparison, the DebugLog calls
// captured. Compared: EAX (relative), the calls in order, the world.

namespace {

constexpr std::uint32_t kWorldBytes = 0x400;
constexpr std::uint32_t kObjectAt = 0x40;
constexpr std::uint32_t kSessionAt = 0x200;
constexpr std::uint32_t kVbtableAt = 0x300;
constexpr std::uint32_t kVtableAt = 0x380;

enum : int { kConstruct, kDestroy, kOnIdle, kOps };

struct Case {
    std::uint32_t results[4];
    std::uint32_t throwAt;      // the call index that throws (0: none)
    const msvc6::ThrowInfo* throwInfo;   // what it throws
    std::uint32_t clockStep[2];
    std::uint32_t frames;       // how many frames the session has
};

Case g_case;
std::uint32_t g_callIndex = 0;
std::uint32_t g_clock = 0;
std::uint32_t g_clockCalls = 0;
std::uint32_t g_framesLeft = 0;
std::uint8_t* g_world = nullptr;
std::vector<std::uint32_t>* g_log = nullptr;

std::uint32_t Relative(std::uint32_t value) {
    return value - Word(g_world) < kWorldBytes ? value - Word(g_world) : value;
}

void* __fastcall DummyDelete(void* self, void*, std::uint32_t) { return self; }

void ThrowTestException(const msvc6::ThrowInfo* info) {
    static std::uintptr_t vtable[1] = {};
    static std::uintptr_t object[2] = {};
    vtable[0] = reinterpret_cast<std::uintptr_t>(&DummyDelete);
    object[0] = reinterpret_cast<std::uintptr_t>(vtable);
    void* thrown = object;
    msvc6::ThrowObject(&thrown, info);
}

// Every stub and fake: counts the call, maybe throws.
void Tick() {
    if (++g_callIndex == g_case.throwAt) {
        ThrowTestException(g_case.throwInfo);
    }
}

std::uint32_t __stdcall FakeTimeGetTime() {
    g_log->insert(g_log->end(), {0x7133, g_clock});
    g_clock += g_case.clockStep[g_clockCalls++ & 1];
    return g_clock;
}

std::uint32_t __fastcall FakeWait(void* self, void*, std::uint32_t a, std::uint32_t b) {
    g_log->insert(g_log->end(), {0x3a17, Relative(Word(self)), a, b});
    Tick();
    return g_case.results[3];
}

struct Run {
    std::uint32_t eax = 0;
    bool threw = false;
    std::vector<test::StubCall> calls;
    std::vector<std::uint32_t> log;
    std::vector<DebugLogCall> debugLog;
    std::vector<std::uint8_t> world;
};

bool RunGuarded(void* fn, int op, void* self, std::uint32_t* args, std::uint32_t* eax) {
    __try {
        if (op == kConstruct) {
            *eax = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(reinterpret_cast<Thread4Fn>(fn)(static_cast<s3re::game::lobby::HelperThread*>(self), nullptr, test::AnyPointer(args[0]),
                                                   test::AnyPointer(args[1]), test::AnyPointer(args[2]), args[3])));
        } else {
            *eax = reinterpret_cast<Thread0Fn>(fn)(self, nullptr);
        }
        return false;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return true;
    }
}

Run RunOne(void* fn, int op, const std::vector<std::uint8_t>& start, std::uint32_t* args) {
    Run run;
    static std::vector<std::uint8_t> scratch;  // one address for both runs (the world holds pointers into it)
    scratch = start;
    std::uint8_t* const base = scratch.data();
    g_world = base;
    g_log = &run.log;
    g_callIndex = 0;
    g_clock = g_case.results[0];
    g_clockCalls = 0;
    g_framesLeft = g_case.frames;
    std::uint8_t* const object = base + kObjectAt;
    // A vbtable of random offsets for the constructor without mostDerived and
    // the destructor (the constructor with mostDerived writes the real one).
    At(object, 0) = Word(base + kVbtableAt);
    At(object, 0xc) = Word(base + kSessionAt);
    At(base + kSessionAt, 0) = Word(base + kVtableAt);
    At(base + kVtableAt, 0) = Word(reinterpret_cast<void*>(&FakeWait));
    void* self = object;
    if (op == kDestroy) {
        self = framework::ThreadPlace(reinterpret_cast<HelperThread*>(object));
    } else if (op == kOnIdle) {
        self = framework::QueueOverridePlace(reinterpret_cast<HelperThread*>(object));
    }
    const TimeGetTimeImport fakeTime = &FakeTimeGetTime;
    test::PatchBytes(g_importTimeGetTime.address(), &fakeTime, 4);
    std::vector<DebugLogCall> debugLog;
    SetDebugLogCapture(&debugLog);
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(base));
        using A = const std::uint32_t*;
        const auto plain = [](CGameData*, std::uint32_t, A) {
            Tick();
            return g_case.results[1];
        };
        stubs.Install<3, kPostThreadMessage>(plain);
        stubs.Install<1, kLockConstruct>(plain);
        stubs.Install<0, kLockDestroy>(plain);
        stubs.Install<1, kReportConnectionError>(plain);
        stubs.Install<0, kSessionHasData>([](CGameData*, std::uint32_t, A) -> std::uint32_t {
            Tick();
            const bool more = g_framesLeft != 0;
            g_framesLeft -= more ? 1 : 0;
            return more ? (g_case.results[2] | 1) : (g_case.results[2] & 0xFFFFFF00u);
        });
        stubs.Install<3, kSessionReceive>([](CGameData*, std::uint32_t, A a) -> std::uint32_t {
            Tick();
            *reinterpret_cast<std::uint32_t*>(static_cast<std::uintptr_t>(a[2])) = g_callIndex * 7 + g_case.results[0];
            return g_case.results[1] ^ g_callIndex;
        });
        stubs.Install<3, kProtocolTake>(plain);
        stubs.Install<1, kProtocolKeeps>([](CGameData*, std::uint32_t, A) -> std::uint32_t {
            Tick();
            return (g_callIndex + g_case.results[3]) % 3 == 0 ? 0x5500u : 0x5501u;
        });
        stubs.Install<1, kSessionRelease>(plain);
        stubs.Install<0, kProtocolIdle>(plain);
        run.threw = RunGuarded(fn, op, self, args, &run.eax);
        run.calls = stubs.Take();
    }
    SetDebugLogCapture(nullptr);
    test::UnpatchBytes(g_importTimeGetTime.address());
    run.debugLog = debugLog;
    g_log = nullptr;
    for (auto& call : run.calls) {
        if (call.callee == kLockConstruct || call.callee == kLockDestroy) {
            call.self = 0;  // a stack local
        }
        if (call.callee == kSessionReceive) {
            call.args[0] = 0;  // the frame buffer (a stack local) ...
            call.args[2] = 0;  // ... and the id's address
        }
        if (call.callee == kProtocolTake) {
            call.args[1] = 0;  // the frame buffer
        }
        if (call.callee == kReportConnectionError) {
            call.args[0] = call.args[0] != 0 ? 1 : 0;  // the thrown object (a static of the test)
        }
    }
    run.eax = Relative(run.eax);
    run.world = scratch;
    return run;
}

struct Op {
    const char* name;
    void* original;
    void* ours;
};

void Compare(test::Context& ctx, const Op* ops, int cases, int onlyOp = -1) {
    std::vector<std::uint8_t> start(kWorldBytes);
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start.data(), start.size());
        auto* const vbtable = reinterpret_cast<std::int32_t*>(start.data() + kVbtableAt);
        // The bases somewhere behind the object's own part and vtordisp.
        vbtable[0] = 0;
        vbtable[1] = static_cast<std::int32_t>(0x18 + rng.Below(0x10) * 4);
        vbtable[2] = static_cast<std::int32_t>(vbtable[1] + 0x2c + rng.Below(0x10) * 4);
        At(start.data() + kObjectAt, 4) = 0;  // no started event
        const int drawn = static_cast<int>(rng.Below(kOps));
        const int op = onlyOp >= 0 ? onlyOp : drawn;
        for (auto& r : g_case.results) {
            r = rng.Next32();
        }
        g_case.throwAt = rng.Chance(1, 2) ? 1 + rng.Below(12) : 0;
        g_case.throwInfo = rng.Chance(3, 4) ? throw_info::kCSocketErrorPointer : throw_info::kCHResultPointer;
        g_case.clockStep[0] = rng.Chance(1, 2) ? rng.Below(3000) : 1999 + rng.Below(3);
        g_case.clockStep[1] = rng.Below(100);
        g_case.frames = rng.Below(4);
        std::uint32_t args[4] = {rng.Next32(), rng.Next32(), rng.Next32(), rng.Chance(1, 2) ? rng.Next32() : 0};
        const Run a = RunOne(ops[op].original, op, start, args);
        const Run b = RunOne(ops[op].ours, op, start, args);
        bool same = S3RE_EXPECT_EQ(a.threw, b.threw);
        if (!a.threw) {
            same &= S3RE_EXPECT_EQ(a.eax, b.eax);
        }
        same &= S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT(a.log == b.log);
        same &= S3RE_EXPECT(a.debugLog == b.debugLog);
        same &= S3RE_EXPECT(a.world == b.world);
        if (!same) {
            std::size_t first = 0;
            while (first < a.calls.size() && first < b.calls.size() && a.calls[first] == b.calls[first]) {
                ++first;
            }
            for (std::size_t i = first; i < first + 3; ++i) {
                for (const Run* r : {&a, &b}) {
                    if (i < r->calls.size()) {
                        const auto& c = r->calls[i];
                        ctx.Fail(__FILE__, __LINE__, "    %zu %s %06x %x %x %x %x", i, r == &a ? "orig" : "ours",
                                 static_cast<unsigned>(c.callee), c.self, c.args[0], c.args[1], c.args[2]);
                    }
                }
            }
            for (std::size_t i = 0; i < a.world.size(); ++i) {
                if (a.world[i] != b.world[i]) {
                    ctx.Fail(__FILE__, __LINE__, "    world +%zx %02x %02x", i, a.world[i], b.world[i]);
                    break;
                }
            }
            ctx.Fail(__FILE__, __LINE__, "  %s case %d (throw at %u)", ops[op].name, n,
                     static_cast<unsigned>(g_case.throwAt));
            return;
        }
    }
}

#define S3RE_OP(fn) {#fn, reinterpret_cast<void*>(Original_##fn), reinterpret_cast<void*>(&fn)}

// Wrong: the constructor leaves the lock out.
HelperThread* __fastcall WrongConstruct(HelperThread* self, void* edx, lobby_protocol::LobbyProtocol* protocol,
                                        lobby::LobbySession* session, framework::CCriticalSection* /*lock*/,
                                        std::uint32_t mostDerived) {
    return LobbyClient_CHelperThread_Construct(self, edx, protocol, session, nullptr, mostDerived);
}

}  // namespace

S3RE_TEST(LobbyHelperThreadLifetime_MatchOriginal) {
    const Op ops[kOps] = {S3RE_OP(LobbyClient_CHelperThread_Construct), S3RE_OP(LobbyClient_CHelperThread_Destroy),
                          S3RE_OP(LobbyClient_CHelperThread_OnIdle)};
    Compare(ctx, ops, 3000);
}

S3RE_TEST(LobbyHelperThreadLifetime_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Op ops[kOps] = {};
    ops[kConstruct] = {"WrongConstruct", reinterpret_cast<void*>(Original_LobbyClient_CHelperThread_Construct),
                       reinterpret_cast<void*>(&WrongConstruct)};
    Compare(probe, ops, 400, kConstruct);
    S3RE_EXPECT(probe.failures() > 0);
}

#undef S3RE_OP
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
