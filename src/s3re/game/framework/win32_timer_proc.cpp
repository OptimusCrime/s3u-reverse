// Win32::CTimer's multimedia-timer callback (Win32\Synchronize.cpp).
//
// Win32::CTimer::TimeProc (0x0060d640): the TIMECALLBACK timeSetEvent
//   calls (CTimer::Start 0x60d0a0 passes it with the timer as dwUser):
//   stdcall (uTimerID, uMsg, dwUser, dw1, dw2), ret 14h; sets the timer's
//   CEvent (+0x1c) through CEvent::Set 0x42cf80, whose EAX it returns. No
//   function start in Ghidra's list (re/extra_functions.tsv, manual,
//   console-r12).

#include "game/framework/framework_layout.h"
#include "hooks.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"

#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CEvent_Set(void* self, void* /*edx*/);  // framework/win32_synchronize.cpp

namespace {

constexpr std::uintptr_t kEventSet = 0x0042cf80;  // Win32::CEvent::Set (verified)

}  // namespace

// Purpose: Runs on the multimedia timer's thread when a timer started with
// timeSetEvent fires: wakes whoever waits on the timer by setting its event.
std::uint32_t __stdcall Win32_CTimer_TimeProc(std::uint32_t, std::uint32_t, std::uintptr_t user, std::uintptr_t,
                                              std::uintptr_t) {
    const auto* timer = reinterpret_cast<const framework::CTimer*>(user);
    using SetFn = std::uint32_t(__fastcall*)(std::uintptr_t event, void* edx);
    return S3RE_CALL_AS(kEventSet, Win32_CEvent_Set, SetFn)(timer->event, nullptr);
}

using TimeProcFn = std::uint32_t(__stdcall*)(std::uint32_t id, std::uint32_t message, std::uintptr_t user,
                                             std::uintptr_t dw1, std::uintptr_t dw2);
S3RE_HOOK(0x0060d640, Win32_CTimer_TimeProc, TimeProcFn, Original_Win32_CTimer_TimeProc, Win32_CTimer_TimeProc);

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests: random arguments and a timer with a random event pointer;
// CEvent::Set is a stub that records its ECX and returns a value made from
// it. Compared: the recorded ECX and EAX.
// ---------------------------------------------------------------------------

namespace {

std::uint32_t g_setCalls = 0;
std::uint32_t g_setThis = 0;

int CompareTimeProc(test::Context& ctx, TimeProcFn candidate, int cases) {
    int failures = 0;
    framework::CTimer timer{};
    test::CalleeStubs stubs;
    stubs.Install<0, kEventSet>([](CGameData*, std::uint32_t self, const std::uint32_t*) -> std::uint32_t {
        ++g_setCalls;
        g_setThis = self;
        return self * 0x9E3779B9u + 7;
    });
    for (int i = 0; i < cases; ++i) {
        timer.event = ctx.rng().Next32();
        const std::uint32_t id = ctx.rng().Next32();
        const std::uint32_t message = ctx.rng().Next32();
        const std::uint32_t dw1 = ctx.rng().Next32();
        const std::uint32_t dw2 = ctx.rng().Next32();
        const auto user = reinterpret_cast<std::uintptr_t>(&timer);
        g_setCalls = 0;
        const std::uint32_t expectedEax = Original_Win32_CTimer_TimeProc(id, message, user, dw1, dw2);
        const std::uint32_t expectedCalls = g_setCalls;
        const std::uint32_t expectedThis = g_setThis;
        g_setCalls = 0;
        const std::uint32_t actualEax = candidate(id, message, user, dw1, dw2);
        bool same = S3RE_EXPECT_EQ(expectedEax, actualEax);
        same = S3RE_EXPECT_EQ(expectedCalls, g_setCalls) && same;
        same = S3RE_EXPECT_EQ(expectedThis, g_setThis) && same;
        if (!same && ++failures > 3) {
            return failures;
        }
    }
    return failures;
}

// Wrong: sets the event at +0x18 (the timer id) instead.
std::uint32_t __stdcall WrongTimeProc(std::uint32_t, std::uint32_t, std::uintptr_t user, std::uintptr_t,
                                      std::uintptr_t) {
    const auto* timer = reinterpret_cast<const framework::CTimer*>(user);
    using SetFn = std::uint32_t(__fastcall*)(std::uintptr_t event, void* edx);
    return S3RE_CALL_AS(kEventSet, Win32_CEvent_Set, SetFn)(timer->timer_id, nullptr);
}

}  // namespace

S3RE_TEST(Win32TimerProc_MatchesOriginal) {
    CompareTimeProc(ctx, &Win32_CTimer_TimeProc, 500);
}

S3RE_TEST(Win32TimerProc_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareTimeProc(probe, &WrongTimeProc, 50) > 0);
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
