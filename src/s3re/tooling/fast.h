#pragma once

// --fast (S3RE_FAST) for our CLogicThread::Step (fast.cpp).

#include "game/class_types.h"

#include <cstdint>

namespace s3re::tooling {

// True when --fast is on (read once when the DLL loads).
extern const bool g_fastLogicTicks;

// From here on at the normal speed (--finish-at: the logic thread goes on until the application has ended the game, and
// on a busy computer that were thousands of ticks, which the statistics show). On the logic thread.
void EndFastLogicTicks();

// The logic step's wait for its timer (CWaitableBag::WaitFor): the signalled object; with --fast a poll that reports
// the timer when nothing is signalled.
const game::framework::CWin32Waitable* WaitForLogicTick(game::framework::CWaitableBag& waitSet,
                                                        const game::framework::CWin32Waitable& timer,
                                                        std::uint32_t timeoutMs, bool throwOnTimeout);

}  // namespace s3re::tooling
