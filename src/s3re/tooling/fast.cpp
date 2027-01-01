// --fast: the logic thread ticks as fast as it can (S3RE_FAST).
//
// CLogicThread::Step 0x53db30 waits on its bag of waitables and runs a tick when its 64 ms timer is signalled (15.6 ticks a
// second). Here the wait only polls, and reports the timer when nothing is signalled. What a tick does stays the same; only
// the steps between ticks get fewer, and the draw thread, with a timer of its own, draws fewer frames per tick.
//
// The game's own fast-forward (g_stepCountdown) is no replacement: UpdateEnvironment and others skip work while it runs, so
// the simulation would differ.

#include "system/environment_variables.h"
#include "tooling/fast.h"

#include "registration.h"
#include "log.h"
#include "game/framework/thread_layout.h"
#include "game/logic/logic_thread_layout.h"
#include "system/compiler.h"

#include <cstdint>

namespace s3re::tooling {

using game::framework::CWaitableBag;
using game::framework::CWin32Waitable;

const bool g_fastLogicTicks = HasLauncherOption("S3RE_FAST");

namespace {

bool g_logged = false;  // only touched by the logic thread
bool g_ended = false;   // the same

// The wait of the logic step in fast mode: poll, and report the timer when
// nothing was signalled.
const CWin32Waitable* FastLogicWait(CWaitableBag& waitSet, const CWin32Waitable& timer) {
    if (!g_logged) {
        g_logged = true;
        S3RE_LOG("fast: logic thread ticks without waiting for its 64 ms timer");
    }
    const CWin32Waitable* const signalled = waitSet.WaitFor(0, false);
    return signalled != nullptr ? signalled : &timer;
}

}  // namespace

void EndFastLogicTicks() { g_ended = true; }

const CWin32Waitable* WaitForLogicTick(CWaitableBag& waitSet, const CWin32Waitable& timer, std::uint32_t timeoutMs,
                                       bool throwOnTimeout) {
    if (g_fastLogicTicks && !g_ended) {
        return FastLogicWait(waitSet, timer);
    }
    return waitSet.WaitFor(timeoutMs, throwOnTimeout);
}

}  // namespace s3re::tooling
