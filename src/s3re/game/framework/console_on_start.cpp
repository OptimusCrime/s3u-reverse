// The start of the application's thread (the original's Dirk\ConsoleInit.cpp).

#include "game/framework/win32_app_start.h"
#include "game/framework/win32_synchronize.h"
#include "game/framework/win32_thread_members.h"
#include "game/framework/console_thread_layout.h"
#include "game/debug_log.h"
#include "game/strings.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "system/handles.h"
#include "system/program.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"
#include "msvc6/game_heap.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <memory>

namespace s3re::msvc6 {}  // namespace s3re::msvc6

namespace s3re::game {

namespace {

constexpr std::uint32_t kPathBytes = 0x400;
constexpr std::uint32_t kThreadPriority = 2;  // THREAD_PRIORITY_HIGHEST
constexpr std::uint32_t kDetachNever = 1;     // GameConfig::GetDetachFlags
constexpr std::uint32_t kDetachAlways = 2;

void CreateSynchronization(CConsoleThread* thread) {
    const std::uint64_t checksum = Win32_CApplication_ChecksumCode(thread);
    g_buildInfo[0] = static_cast<std::uint32_t>(checksum);
    g_buildInfo[1] = static_cast<std::uint32_t>(checksum >> 32);
    Win32_CMutex_Create(&thread->mutex_c0, nullptr, 1u, g_appMutexName.c_str());

    g_mouseTypeChanged = std::make_unique<framework::CEvent>();
    g_mouseTypeChanged->Create(nullptr, 0u, 0u, nullptr);
}

// The program's folder, with its last backslash.
void SetGameFolder() {
    char path[kPathBytes];
    path[0] = 0;
    FileOfLibrary(nullptr, path, kPathBytes);
    const std::string program(path);
    g_gameFolder.get() = program.substr(0u, static_cast<std::uint32_t>(std::strrchr(path, '\\') - path) + 1);
}

void ParseCommandLines(CConsoleThread* thread) {
    thread->ParseCommandLine();
    const std::string line = OrEmpty(thread->commandLine);
    g_config.get().ParseCommandLine(&line);
}

void LogVersion() {
    DebugLog(texts::kEmpty);
    DebugLog(texts::kLogRule);
    const std::int32_t version = g_versionNumber;
    DebugLog(texts::kLogVersion, version / 100, version % 100);
    DebugLog(texts::kLogVersionBuild, version / 100, version % 100, g_buildInfo[0], g_buildInfo[1]);
    DebugLog(texts::kLogRule);
    DebugLog(texts::kEmpty);
}

}  // namespace

// The game's startup on the main thread: checksums the program, creates the mutex and an event, reads the settings and
// the command line, finds the game folder, logs the version, raises the thread priority, runs the console's own setup
// steps, detaches from the CD if configured, then starts the DirectX application.
void CConsoleThread::OnStart() {
    CreateSynchronization(this);
    tooling::GameConfig_ReadSettingsWithTooling(&g_config.get());
    SetGameFolder();
    ParseCommandLines(this);
    LogVersion();

    SetPriority(kThreadPriority);
    InstallMissionCDGraphics();
    RenameOldMultiplayerMaps();
    RunPatches();

    if (g_config.get().GetDetachFlags() != kDetachNever) {
        const std::uint32_t flag = g_config.get().GetDetachFlags();
        const std::uint32_t all = (flag & 0xffffff00u) | (flag == kDetachAlways ? 1u : 0u);  // sete al
        Win32_CApplication_DetachFromMedium(this, all);
    }
    framework::CGameAppDraw::OnStart();
}

S3RE_METHOD(0x0040b3f0, CConsoleThread::OnStart);

}  // namespace s3re::game
