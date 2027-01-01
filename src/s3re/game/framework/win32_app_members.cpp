// Small members of the framework's application, window and waitable classes, and its wait times.

#include "game/framework/win32_app_members.h"
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "game/call.h"
#include "game/replacements.h"
#include "game/framework/thread_layout.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kLineMessageQueueOnIdle = 550;  // Win32\synchronize.ipp
constexpr std::uint32_t kLineApplicationStart = 274;    // Win32\Classes.cpp
constexpr std::uint32_t kLineWindowedAppStart = 432;

// The wait time of a kind (0 or 1) from a table of {normal, with -debug} pairs.
std::uint32_t Timeout(const std::uint32_t (&table)[2][2], std::uint32_t kind) {
    const std::uint32_t column = g_debugSwitch != 0 ? 1 : 0;
    return table[kind][column];
}

void Assert(const GameText& expression, const GameText& file, std::uint32_t line) {
    Win32_ThrowAssertmentFailed(expression, file, static_cast<std::int32_t>(line));
}

}  // namespace

std::uint32_t Win32_GetTimeout(std::uint32_t kind);
std::uint32_t DirectX_GetTimeout(std::uint32_t kind);

S3RE_METHOD(0x0060fe50, framework::CWindow::CWindow);
S3RE_METHOD(0x006100a0, framework::CMainWindow::CMainWindow);
S3RE_METHOD(0x005b8fc0, framework::CDirectXMainWindow::CDirectXMainWindow);
S3RE_METHOD(0x005b5cf0, framework::CGameMainWindow::CGameMainWindow);
S3RE_METHOD(0x0060c770, framework::CSemaphore::CSemaphore);
S3RE_FUNCTION(0x0060df50, Win32_GetTimeout);
S3RE_FUNCTION(0x005b8c10, DirectX_GetTimeout);
S3RE_METHOD(0x0060d720, framework::CMessageQueue::OnIdle);

// Constructor of a framework window (no window handle yet).
framework::CWindow::CWindow() = default;

// Constructor of the framework's main window class.
framework::CMainWindow::CMainWindow() = default;

// Constructor of the DirectX layer's main window class.
framework::CDirectXMainWindow::CDirectXMainWindow() = default;

// Constructor of the game's main window; remembers it globally.
framework::CGameMainWindow::CGameMainWindow() { g_gameMainWindow = this; }

// Constructor of a semaphore wrapper (no Windows object yet).
framework::CSemaphore::CSemaphore() : CWin32Waitable(nullptr, 0) {}

framework::CMutex::CMutex() : CWin32Waitable(nullptr, 0) {}

// The framework's wait times (ms) for its thread waits.
std::uint32_t Win32_GetTimeout(std::uint32_t kind) { return Timeout(g_win32Timeouts.get(), kind); }

// The DirectX layer's wait times (ms) for its thread waits.
std::uint32_t DirectX_GetTimeout(std::uint32_t kind) { return Timeout(g_directXTimeouts.get(), kind); }

// The application's end: nobody finds it any more.
framework::CApplication::~CApplication() noexcept(false) { g_app = nullptr; }

// A message queue's idle handler that derived classes must replace (asserts).
void framework::CMessageQueue::OnIdle() {
    Assert(texts::kNearlyPureVirtual, texts::kSynchronizeFile, kLineMessageQueueOnIdle);
}

void framework::CApplication::Start() {
    Assert(texts::kApplicationsAreRun, texts::kClassesFile, kLineApplicationStart);
}

void framework::CWindowedApp::Start() {
    Assert(texts::kApplicationsAreRun, texts::kClassesFile, kLineWindowedAppStart);
}

}  // namespace s3re::game
