// The game's application classes DirectX::CGameApp and DirectX::CGameAppDraw (the original's DirectX\Gamebase.cpp;
// re/directx_framework.md): the list of the game's threads, their activation and their end.

#include "game/framework/directx_com_start.h"
#include "game/framework/directx_game_app.h"
#include "game/framework/win32_app_members.h"
#include "game/framework/win32_errors.h"
#include "system/program.h"
#include "game/framework/directx_game_app_layout.h"
#include "game/debug_log.h"
#include "game/strings.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "game/call.h"
#include "game/framework/exceptions.h"
#include "game/framework/thread_layout.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <memory>

namespace s3re::game {

namespace {

constexpr std::int32_t kLineMainWindow = 193;
constexpr std::int32_t kLineDrawThread = 197;
constexpr std::uint32_t kStopTimeoutKind = 0;  // GetTimeout(0): 25 s (for ever with -debug)
constexpr std::uint8_t kThreadRunning = 4;     // of a thread's state

std::uint32_t IsActive(framework::CGameApp* app) { return DirectX_CApplication_IsActive(app); }
std::uint32_t SetThreadActive(framework::CGameThread* thread, std::uint32_t active) {
    return thread->SetActive(active);
}

}  // namespace

std::uint32_t DirectX_CGameApp_AddThread(framework::CGameApp* self, s3re::game::framework::CGameThread* thread);

S3RE_METHOD(0x005b5510, framework::CGameApp::OnStart);
S3RE_METHOD(0x005b5530, framework::CGameApp::OnExit);
S3RE_METHOD(0x005b5550, framework::CGameApp::Initialize);
S3RE_METHOD(0x005b5610, framework::CGameApp::Shutdown);
S3RE_METHOD(0x005b5620, framework::CGameApp::SetActive);
S3RE_FUNCTION(0x005b56e0, DirectX_CGameApp_AddThread);
S3RE_METHOD(0x005b5a30, framework::CGameAppDraw::OnStart);
S3RE_METHOD(0x005b5cb0, framework::CGameAppDraw::Shutdown);
S3RE_METHOD(0x005b5730, framework::CGameApp::StopThreads);
S3RE_METHOD(0x005b5a40, framework::CGameAppDraw::Initialize);

// End of the application's (main) thread: COM is released.
void framework::CDirectXApplication::OnExit() { StopComponents(); }

// start-up of the game application's own thread (the UI thread): the message queue and COM, then the application's
// Initialize.
void framework::CGameApp::OnStart() {
    framework::CDirectXApplication::OnStart();
    Initialize();
}

// End of the game application's thread: the application's Shutdown, then COM is released.
void framework::CGameApp::OnExit() {
    Shutdown();
    framework::CDirectXApplication::OnExit();
}

// Tells every game thread whether the application is active (at start-up).
std::uint32_t framework::CGameApp::Initialize() {
    for (framework::CGameThread* const thread : threads) {
        SetThreadActive(thread, IsActive(this));
    }
    return 0;
}

// Shuts the game application down: stops its threads.
std::uint32_t framework::CGameApp::Shutdown() { return StopThreads(); }

// The game was (de)activated (WM_ACTIVATEAPP): every game thread and the application's own flag learn it.
std::uint32_t framework::CGameApp::SetActive(std::uint32_t active) {
    for (framework::CGameThread* const thread : threads) {
        SetThreadActive(thread, active);
    }
    return framework::CDirectXApplication::SetActive(active);
}

// Adds a started game thread (logic, drawing, network) to the application's list, so that activation and shutdown reach
// it.
std::uint32_t DirectX_CGameApp_AddThread(framework::CGameApp* self, s3re::game::framework::CGameThread* thread) {
    self->threads.Append(thread);
    return SetThreadActive(thread, IsActive(self));
}

// start-up of the drawing application's thread.
void framework::CGameAppDraw::OnStart() { framework::CGameApp::OnStart(); }

// Shuts the drawing application down: stops the threads (the main window is CConsoleThread's).
std::uint32_t framework::CGameAppDraw::Shutdown() { return framework::CGameApp::Shutdown(); }

// Stops every game thread (asks each to quit, waits for each, a wait that times out is logged and ignored) and deletes
// them; used when the game window closes and at shutdown.
std::uint32_t framework::CGameApp::StopThreads() {
    if (g_stoppingThreads != 0) {
        return 0;
    }
    g_stoppingThreads = 1;
    if (!threads.empty()) {
        for (framework::CGameThread* const thread : threads) {
            thread->RequestQuit();
        }
        for (framework::CGameThread* const thread : threads) {
            try {
                thread->Wait(DirectX_GetTimeout(kStopTimeoutKind), 1);
            } catch (framework::CTimeout* timeout) {
                DebugLog(texts::kSuppressingTimeout);
                const std::unique_ptr<framework::CTimeout> owned(timeout);
            }
        }
        while (!threads.empty()) {
            framework::CGameThread* const thread = threads.front();
            threads.RemoveAt(0);
            if ((thread->state & kThreadRunning) != 0) {
                DebugLog(texts::kLeavingDanglingThread);
            } else {
                delete thread;
            }
        }
    }
    g_stoppingThreads = 0;
    return 0;
}

// start-up of the drawing application: gets the main window, shows it, starts the draw thread on it, and adds the
// thread to the application's threads.
std::uint32_t framework::CGameAppDraw::Initialize() {
    if (mainWindow == nullptr) {
        mainWindow = CreateMainWindow();
        if (mainWindow == nullptr) {
            Win32_ThrowOutOfMemory(texts::kLpMainWindow.c_str(), texts::kGamebaseFile.c_str(), kLineMainWindow);
        }
    }
    framework::CGameDrawThread* const drawThread = GetDrawThread();
    if (drawThread == nullptr) {
        Win32_ThrowOutOfMemory(texts::kLpDrawThread.c_str(), texts::kGamebaseFile.c_str(), kLineDrawThread);
    }
    mainWindow->Show();
    drawThread->StartWithWindow(mainWindow->GetHandle());
    DirectX_CGameApp_AddThread(this, drawThread);
    return framework::CGameApp::Initialize();
}

}  // namespace s3re::game
