#pragma once

// --fast (S3RE_FAST) for our CLogicThread::Step (fast.cpp).

namespace s3re::game::framework {
struct CWin32Waitable;
template <typename T>
struct CWin32WaitableBag;
}  // namespace s3re::game::framework

namespace s3re::tooling {

// The wait set at CLogicThread+0x3dc.
using CWin32WaitableBag = game::framework::CWin32WaitableBag<game::framework::CWin32Waitable>;

// True when --fast is on (read once when the DLL loads).
extern const bool g_fastLogicTicks;

// From here on at the normal speed (--finish-at: the logic thread goes on until the application has ended the game, and
// on a busy computer that were thousands of ticks, which the statistics show). On the logic thread.
void EndFastLogicTicks();

// The logic step's wait for its timer: Win32::CWin32WaitableBag::WaitFor
// (0x463100, thiscall (timeout ms, throw on timeout)), which returns the
// signalled object; with --fast a poll that reports the timer object
// (CLogicThread+0x3bc) when nothing is signalled.
void* WaitForLogicTick(CWin32WaitableBag* waitSet, unsigned timeoutMs, bool throwOnTimeout);

}  // namespace s3re::tooling
