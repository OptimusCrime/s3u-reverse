// Ending the program by itself after a check run (--exit-after-ticks).

#include "tooling/shutdown.h"

#include "log.h"
#include "tooling/tool_time.h"
#include "system/c_library.h"
#include "tooling/simulate.h"
#include "portable/system/window_events.h"

#include <atomic>

namespace s3re::tooling {

namespace {

std::atomic<bool> g_requested{false};

void ShutdownWatchdog() {
    PauseThisThread(15000);
    S3RE_LOG("clean shutdown did not finish within 15 s; terminating");
    KillProgram(0);
}

}  // namespace

bool ShutdownRequested() { return g_requested; }

void RequestShutdown() {
    g_requested = true;
    if (SimulationOnly()) {
        return;
    }
    portable::CloseAllWindows();
    RunAside(&ShutdownWatchdog);
}

}  // namespace s3re::tooling
