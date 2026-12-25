// Ending the program by itself after a check run (--exit-after-ticks).

#include "tooling/shutdown.h"

#include "crash_log.h"
#include "log.h"
#include "tooling/simulate.h"
#ifdef S3RE_PORTABLE
#include "portable/system/window_events.h"
#endif

#include <windows.h>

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

DWORD WINAPI ShutdownWatchdog(LPVOID) {
    Sleep(15000);
    S3RE_LOG("clean shutdown did not finish within 15 s; terminating");
    crash::LogAllThreadStacks("hang");
    TerminateProcess(GetCurrentProcess(), 0);
    return 0;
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
    if (HANDLE thread = CreateThread(nullptr, 0, ShutdownWatchdog, nullptr, 0, nullptr)) {
        CloseHandle(thread);
    }
}

}  // namespace s3re::tooling
