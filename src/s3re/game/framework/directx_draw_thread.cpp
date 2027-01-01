// DirectX::CGameThread and CGameDrawThread: the draw thread's start, its frames and the drawer it owns (the original's
// DirectX\Gamebase.cpp; re/ui_classes.md, "CDrawThread").

#include "game/framework/win32_errors.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "game/call.h"
#include "game/framework/exceptions.h"
#include "game/framework/thread_layout.h"
#include "msvc6/virtual_class.h"
#include "system/compiler.h"

#include <cstddef>
#include <type_traits>
#include <cstdint>
#include <cstring>
#include <vector>
#include <memory>

namespace s3re::game {

namespace {

constexpr std::uint32_t kDrawerCheckLine = 506;  // Gamebase.cpp, the lpDrawer check

using framework::CGameDrawThread;

struct S3RE_NO_VTABLE GameDrawThreadPart : CGameDrawThread {
    framework::CGameDrawer* CreateDrawer() override { return nullptr; }
    std::uint32_t Draw(std::uint32_t) override { return 0; }
};

void CleanUpFailedStart(CGameDrawThread* thread) {
    thread->drawer.reset();
    thread->framework::CGameThread::OnExit();
}

std::uint32_t CreateAndInitializeDrawer(CGameDrawThread* thread) {
    try {
        thread->CreateDrawer();
        if (thread->drawer == nullptr) {
            Win32_ThrowOutOfMemory(texts::kDrawerNotNull, texts::kGamebaseFile, kDrawerCheckLine);
        }
        return thread->drawer->Initialize(thread->window);
    } catch (...) {
        CleanUpFailedStart(thread);
        throw;
    }
}

}  // namespace

S3RE_METHOD(0x005b6130, framework::CGameThread::Start);
S3RE_METHOD(0x005b6520, framework::CGameThread::OnActivate);
S3RE_METHOD(0x005b6530, framework::CGameDrawThread::CGameDrawThread);
S3RE_METHOD(0x005b65c0, framework::CGameDrawThread::StartWithWindow);
S3RE_METHOD(0x005b65d0, framework::CGameDrawThread::OnStart);
S3RE_METHOD(0x005b6670, framework::CGameDrawThread::OnExit);

// Starts a game thread, with the application as its parent.
std::uint32_t framework::CGameThread::Start() {
    framework::CApplication* const app = g_app;
    framework::CThread* parent = nullptr;
    if (app != nullptr) {
        parent = app;
    }

    return CThread::Start(parent);
}

// Records whether the application is active (the game threads pause while it is not).
void framework::CGameThread::OnActivate(std::uint32_t active_) { active = static_cast<std::uint8_t>(active_); }

// Constructor of the draw thread's framework part; registers it as the game's draw thread.
framework::CGameDrawThread::CGameDrawThread() : window(nullptr), frames(0), full_redraw(1) { g_drawThread = this; }

framework::CGameDrawThread::~CGameDrawThread() noexcept(false) { g_drawThread = nullptr; }

// Starts the draw thread for the game window.
std::uint32_t framework::CGameDrawThread::StartWithWindow(void* window_) {
    window = window_;
    return Start();
}

// The draw thread's start-up: creates its drawer and initializes it for the game window (on failure, cleans up and
// passes the error on).
void framework::CGameDrawThread::OnStart() {
    framework::CGameThread::OnStart();
    CreateAndInitializeDrawer(this);
}

// The draw thread's shutdown: shuts the drawer down and deletes it.
void framework::CGameDrawThread::OnExit() {
    if (drawer == nullptr) {
        return;
    }
    drawer->Shutdown();
    drawer.reset();
    framework::CGameThread::OnExit();
}

void framework::CGameDrawThread::Step() {
    ++frames;
    try {
        Draw(full_redraw);
        full_redraw = 0;
    } catch (framework::CAppNotActiveException* exception) {
        const std::unique_ptr<framework::CAppNotActiveException> owned(exception);
    }
}

void framework::CGameDrawThread::OnActivate(std::uint32_t active_) {
    full_redraw = 1;
    framework::CGameThread::OnActivate(active_);
}

}  // namespace s3re::game
