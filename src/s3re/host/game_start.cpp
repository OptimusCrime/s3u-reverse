// The start and the end of the program, in place of the original's C runtime (WinMainCRTStartup 0x621bc6 and exit
// 0x61f097): the parts of the C runtime that ours needs, the game's global objects, WinMain.

#include "host/game_start.h"
#include "host/host_mode.h"

#include "game/debug_log.h"
#include "game/call.h"
#include "game/framework/global_objects.h"
#include "game/globals.h"
#include "log.h"
#include "system/c_library.h"
#include "system/program.h"
#include "tooling/simulate.h"
#include "tooling/wrapped.h"

#include <algorithm>
#include <cstdint>
#include <mutex>

namespace s3re::host {

std::uintptr_t CodeTarget(std::uintptr_t address) {
    std::size_t count = 0;
    const CodeAddress* const targets = CodeTargets(&count);
    const CodeAddress* const end = targets + count;
    const CodeAddress* const found = std::lower_bound(
        targets, end, address, [](const CodeAddress& target, std::uintptr_t a) { return target.original < a; });
    return found != end && found->original == address ? *found->ours : 0;
}

}  // namespace s3re::host

namespace {

std::mutex g_exitLock;
bool g_exiting = false;

}  // namespace

// Outside the anonymous namespace: game code calls it.
namespace s3re::host {

// The end of the program (exit 0x61f097): the global objects are destroyed. A second call, from one of their
// destructors or from another thread, ends the program at once.
void HostExit(int code) {
    {
        std::lock_guard<std::mutex> lock(g_exitLock);
        if (g_exiting) {
            s3re::EndProgram(code);
        }
        g_exiting = true;
    }
    S3RE_LOG("host: exit(%d)", code);
    s3re::game::DestroyGlobalObjects();
    s3re::EndProgram(code);
}

}  // namespace s3re::host

namespace {

// _wincmdln 0x629c3a: the command line after the program name.
char* CommandLineAfterProgram() {
    char* p = s3re::ProgramCommandLine();
    if (*p == '"') {
        ++p;
        while (*p != '\0' && *p != '"') {
            ++p;  // (the original steps over double-byte characters; a quotation mark is never half of one)
        }
        if (*p == '"') {
            ++p;
        }
    } else {
        while (static_cast<unsigned char>(*p) > ' ') {
            ++p;
        }
    }
    while (*p != '\0' && static_cast<unsigned char>(*p) <= ' ') {
        ++p;
    }
    return p;
}

}  // namespace

extern "C" int HostRun() {
    s3re::game::CreateGlobalObjects();

    const int show = s3re::FirstWindowShow();
    char* commandLine = CommandLineAfterProgram();
    if (s3re::tooling::SimulationOnly()) {
        return s3re::tooling::RunSimulation(s3re::LoadedLibrary(nullptr), commandLine);
    }
    S3RE_LOG("host: WinMain('%s', %d)", commandLine, show);
    const int code = s3re::game::Hooked_WinMain(s3re::LoadedLibrary(nullptr), nullptr, commandLine, show);
    s3re::host::HostExit(code);
    return code;
}
