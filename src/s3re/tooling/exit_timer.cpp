// --exit-after-seconds N (S3RE_EXIT_AFTER_SECONDS): ends the game N seconds
// after the DLL was loaded, for unattended runs that have no game ticks to
// count (lobby runs: --exit-after-ticks counts simulation ticks only).
//
// Tooling, runs in original mode too. A thread of ours sleeps, writes the
// call counts to s3re.log (as the DLL's detach would) and then ends the
// process with TerminateProcess, exit code 0. That is no clean shutdown:
// the game's exit code does not run, so the settings are not written back
// to the registry, and an open lobby connection is not closed (the server
// sees a timeout). For a run that must not end early use the launcher's
// --timeout (exit code 1) instead.

#include "tooling/exit_timer.h"

#include "crash_log.h"
#include "hooks.h"
#include "log.h"

#include <windows.h>

#include <cstdint>
#include <cstdlib>

namespace s3re::tooling {

namespace {

DWORD WINAPI ExitAfter(void* parameter) {
    const auto seconds = static_cast<DWORD>(reinterpret_cast<std::uintptr_t>(parameter));  // x64-ok: a number
    Sleep(seconds * 1000);
    S3RE_LOG("exit-after-seconds: %lu seconds passed; ending the game (exit code 0)", seconds);
    crash::LogAllThreadStacks("exit-stacks");  // where each thread is (a run that timed out)
    hooks::LogCallCounts();
    TerminateProcess(GetCurrentProcess(), 0);
    return 0;
}

}  // namespace

void StartExitTimer() {
    char text[32] = {};
    const DWORD length = GetEnvironmentVariableA("S3RE_EXIT_AFTER_SECONDS", text, sizeof(text));
    if (length == 0 || length >= sizeof(text)) {
        return;
    }
    const unsigned long seconds = std::strtoul(text, nullptr, 10);
    if (seconds == 0) {
        return;
    }
    S3RE_LOG("exit-after-seconds: the game ends after %lu seconds", seconds);
    HANDLE thread = CreateThread(nullptr, 0, &ExitAfter,
                                 reinterpret_cast<void*>(static_cast<std::uintptr_t>(seconds)), 0, nullptr);
    if (thread != nullptr) {
        CloseHandle(thread);
    }
}

}  // namespace s3re::tooling
