// Ending the program by itself after a check run (--exit-after-ticks).

#include "tooling/shutdown.h"

#include "crash_log.h"
#include "log.h"
#include "tooling/tool_time.h"
#include "system/c_library.h"
#include "tooling/simulate.h"
#ifdef S3RE_PORTABLE
#include "portable/system/window_events.h"
#else
#include <windows.h>
#endif

#include <atomic>

namespace s3re::tooling {

namespace {

std::atomic<bool> g_requested{false};

#ifndef S3RE_PORTABLE
BOOL CALLBACK CloseProcessWindow(HWND window, LPARAM) {
    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    if (pid == GetCurrentProcessId()) {
        PostMessageA(window, WM_CLOSE, 0, 0);
    }
    return TRUE;
}
#endif

void ShutdownWatchdog() {
    PauseThisThread(15000);
    S3RE_LOG("clean shutdown did not finish within 15 s; terminating");
    crash::LogAllThreadStacks("hang");
    KillProgram(0);
}

}  // namespace

bool ShutdownRequested() { return g_requested; }

void RequestShutdown() {
    g_requested = true;
    if (SimulationOnly()) {
        return;
    }
#ifdef S3RE_PORTABLE
    portable::CloseAllWindows();
#else
    EnumWindows(CloseProcessWindow, 0);
#endif
    RunAside(&ShutdownWatchdog);
}

}  // namespace s3re::tooling
