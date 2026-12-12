// LobbyClient::priv::CHelperThread, the lobby client's worker thread (a
// Win32::CMessagedThread with virtual bases; the code sits in the
// DirectX\Dsound.cpp range): its OnStart and Main overrides. Both are
// reached through the vtordisp thunks 0x5e1650 / 0x5e1660 (slots 4 and 5
// of the thread's vtable), so ECX points 0x18 bytes into the object; the
// object's vbtable pointer is at ECX - 0x18.
//
// OnStart (0x005c44f0, was Sound_sub_5c44f0): Win32::CMessagedThread::
//   OnStart (0x60f430) on ECX - 0xc, then Win32::CThread::SetPriority(2)
//   (0x60e9d0) on the virtual base CThread (vbtable entry 1). EAX:
//   SetPriority's.
// Main (0x005c4510, was Sound_sub_5c4510): Win32::CMessageQueue::
//   RunWithIdle (0x60d6d0) on the virtual base CMessageQueue (vbtable
//   entry 2), as a tail jump. EAX: RunWithIdle's.
//
// Left: the constructor 0x5c43c0 and destructor 0x5c44a0 (virtual bases,
// constructor flags) and the message handler 0x5c4520 (a loop with a
// catch (...) and a 64 KB frame buffer): docs/todo/evidence.md.

#include "game/call.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <cstdint>
#include <cstring>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::game {
std::uint32_t __fastcall Win32_CMessagedThread_OnStart(void* self, void*);  // game/framework/win32_app_start.cpp
std::uint32_t __fastcall Win32_CThread_SetPriority(
    void* self, void*, std::uint32_t priority);  // game/framework/win32_synchronize.cpp
std::uint32_t __fastcall Win32_CMessageQueue_RunWithIdle(void* self,
                                                         void*);  // game/framework/win32_timer_queue.cpp
}  // namespace s3re::game

namespace s3re::game {

using HelperThreadFn = std::uint32_t(__fastcall*)(void* self, void* edx);

std::uint32_t __fastcall LobbyClient_CHelperThread_OnStart(void* self, void* edx);
std::uint32_t __fastcall LobbyClient_CHelperThread_Main(void* self, void* edx);

namespace {

constexpr std::uintptr_t kMessagedThreadOnStart = 0x0060f430;  // Win32::CMessagedThread::OnStart
constexpr std::uintptr_t kThreadSetPriority = 0x0060e9d0;      // Win32::CThread::SetPriority(level)
constexpr std::uintptr_t kRunWithIdle = 0x0060d6d0;            // Win32::CMessageQueue::RunWithIdle
constexpr std::uint32_t kThreadPart = 0x18;          // ECX's distance from the object start
constexpr std::uint32_t kMessagedThreadPart = 0x0c;  // ECX's distance from the CMessagedThread part
constexpr std::uint32_t kThreadBase = 1;             // vbtable entries: the virtual base CThread ...
constexpr std::uint32_t kMessageQueueBase = 2;       // ... and CMessageQueue
constexpr std::uint32_t kHelperPriority = 2;         // THREAD_PRIORITY_HIGHEST

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using ThisArgFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

std::uint8_t* At(void* self, std::int32_t offset) { return static_cast<std::uint8_t*>(self) + offset; }

// The virtual base `entry` of the object that starts kThreadPart bytes
// before `self`.
void* VirtualBase(void* self, std::uint32_t entry) {
    std::uint8_t* const object = At(self, -static_cast<std::int32_t>(kThreadPart));
    const auto* const vbtable = *reinterpret_cast<const std::int32_t* const*>(object);
    return object + vbtable[entry];
}

}  // namespace

S3RE_HOOK(0x005c44f0, LobbyClient_CHelperThread_OnStart, HelperThreadFn, Original_LobbyClient_CHelperThread_OnStart,
          LobbyClient_CHelperThread_OnStart);

// Purpose: start-up of the lobby client's worker thread: the messaged
// thread's start-up, then a high thread priority.
std::uint32_t __fastcall LobbyClient_CHelperThread_OnStart(void* self, void* /*edx*/) {
    S3RE_CALL(kMessagedThreadOnStart, Win32_CMessagedThread_OnStart)(
        At(self, -static_cast<std::int32_t>(kMessagedThreadPart)), nullptr);
    return S3RE_CALL(kThreadSetPriority, Win32_CThread_SetPriority)(VirtualBase(self, kThreadBase), nullptr,
                                                                    kHelperPriority);
}

S3RE_HOOK(0x005c4510, LobbyClient_CHelperThread_Main, HelperThreadFn, Original_LobbyClient_CHelperThread_Main,
          LobbyClient_CHelperThread_Main);

// Purpose: the worker thread's body: the message loop of its queue.
std::uint32_t __fastcall LobbyClient_CHelperThread_Main(void* self, void* /*edx*/) {
    return S3RE_CALL(kRunWithIdle, Win32_CMessageQueue_RunWithIdle)(VirtualBase(self, kMessageQueueBase), nullptr);
}

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// LobbyHelperThread: both functions on a 0x40-byte object with random
// bytes and a vbtable of random offsets (inside the object); the three
// callees are recording stubs that return random values. Compared: EAX,
// the calls (ECX relative to the object, arguments), the object.

namespace {

struct Run {
    std::vector<test::StubCall> calls;
    std::uint32_t eax = 0;
    std::uint8_t object[0x40];
};

std::uint32_t g_results[2];

Run RunOne(HelperThreadFn fn, const std::uint8_t* start, const std::int32_t* vbtable) {
    Run run;
    std::memcpy(run.object, start, sizeof(run.object));
    std::memcpy(run.object, &vbtable, 4);
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(run.object));
        stubs.Install<0, kMessagedThreadOnStart>([](CGameData*, std::uint32_t, const std::uint32_t*) {
            return g_results[0];
        });
        stubs.Install<1, kThreadSetPriority>([](CGameData*, std::uint32_t, const std::uint32_t*) {
            return g_results[1];
        });
        stubs.Install<0, kRunWithIdle>([](CGameData*, std::uint32_t, const std::uint32_t*) {
            return g_results[0] ^ g_results[1];
        });
        run.eax = fn(run.object + kThreadPart, nullptr);
        run.calls = stubs.Take();
    }
    return run;
}

void Compare(test::Context& ctx, HelperThreadFn original, HelperThreadFn ours, int cases) {
    std::uint8_t start[0x40];
    std::int32_t vbtable[3];
    for (int n = 0; n < cases; ++n) {
        test::Rng& rng = ctx.rng();
        rng.Fill(start, sizeof(start));
        for (auto& offset : vbtable) {
            offset = static_cast<std::int32_t>(rng.Below(0x10) * 4);
        }
        g_results[0] = rng.Next32();
        g_results[1] = rng.Next32();
        const Run a = RunOne(original, start, vbtable);
        const Run b = RunOne(ours, start, vbtable);
        bool same = S3RE_EXPECT(a.calls == b.calls);
        same &= S3RE_EXPECT_EQ(a.eax, b.eax);
        same &= S3RE_EXPECT_MEM_EQ(a.object + 4, b.object + 4, sizeof(a.object) - 4);
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d", n);
            return;
        }
    }
}

// Wrong: the priority goes to the CMessageQueue base.
std::uint32_t __fastcall WrongOnStart(void* self, void* /*edx*/) {
    reinterpret_cast<ThisFn>(kMessagedThreadOnStart)(At(self, -static_cast<std::int32_t>(kMessagedThreadPart)),
                                                     nullptr);
    return reinterpret_cast<ThisArgFn>(kThreadSetPriority)(VirtualBase(self, kMessageQueueBase), nullptr,
                                                           kHelperPriority);
}

}  // namespace

S3RE_TEST(LobbyHelperThread_MatchOriginal) {
    Compare(ctx, Original_LobbyClient_CHelperThread_OnStart, &LobbyClient_CHelperThread_OnStart, 500);
    Compare(ctx, Original_LobbyClient_CHelperThread_Main, &LobbyClient_CHelperThread_Main, 500);
}

S3RE_TEST(LobbyHelperThread_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    Compare(probe, Original_LobbyClient_CHelperThread_OnStart, &WrongOnStart, 200);
    S3RE_EXPECT(probe.failures() > 0);
}

}  // namespace s3re::game
