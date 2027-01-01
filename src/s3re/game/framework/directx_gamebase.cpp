// The game threads' requests and main loop (DirectX::CGameThread) and the main window's messages
// (DirectX::CGameMainWindow; the original's DirectX\Gamebase.cpp).

#include "game/framework/directx_gamebase.h"
#include "game/framework/win32_app_members.h"
#include "game/globals.h"
#include "registration.h"
#include "game/call.h"
#include "game/framework/directx_game_app_layout.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include "system/windowing.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

namespace {

using framework::CGameThread;

constexpr std::uint32_t kRequestQuit = 1;
constexpr std::uint32_t kRequestActivation = 2;
constexpr std::uint32_t kRequestStop = 4;
constexpr std::uint32_t kTimeoutKind = 1;
constexpr std::uint32_t kWmClose = 0x10;
constexpr std::uint32_t kWmSetCursor = 0x20;
constexpr std::uint32_t kWmSysCommand = 0x112;
constexpr std::uint32_t kScMask = 0xfff0;
constexpr std::uint32_t kScKeyMenu = 0xf100;
constexpr std::uint32_t kPaintStructBytes = sizeof(WindowPainting);  // 0x40

std::uint32_t Enter(CGameThread* thread) { return thread->section.Enter(); }
std::uint32_t Leave(CGameThread* thread) { return thread->section.Leave(); }

std::uint32_t MakeLong(std::uint32_t low, std::uint32_t high) { return ((high & 0xffff) << 16) | (low & 0xffff); }

}  // namespace

s3re::game::framework::CApplication* DirectX_GetApplication();

S3RE_METHOD(0x005b6490, framework::CGameThread::RequestQuit);

// Asks a game thread to end (its loop returns 0).
void framework::CGameThread::RequestQuit() {
    Enter(this);
    requests |= kRequestQuit;
    Leave(this);
}

S3RE_METHOD(0x005b64b0, framework::CGameThread::SetActive);

// Tells a game thread that the application was (de)activated: the thread's loop passes it on to OnActivate. An inactive
// thread's event is reset so that it waits.
std::uint32_t framework::CGameThread::SetActive(std::uint32_t active) {
    const auto flag = static_cast<std::uint8_t>(active);
    Enter(this);
    requested_active = flag;
    requests |= kRequestActivation;
    Leave(this);
    return flag != 0 ? event.Set() : event.Reset();
}

S3RE_METHOD(0x005b64f0, framework::CGameThread::RequestStop);

// Asks a game thread to stop with a result (its loop returns it).
void framework::CGameThread::RequestStop(std::uint32_t result) {
    Enter(this);
    stop_result = result;
    requests |= kRequestStop;
    Leave(this);
}

std::uint32_t framework::CGameThread::Main() {
    for (;;) {
        Enter(this);
        if ((requests & kRequestQuit) != 0) {
            Leave(this);
            return 0;
        }
        if ((requests & kRequestStop) != 0) {
            requests &= ~kRequestStop;
            Leave(this);
            return stop_result;
        }
        if ((requests & kRequestActivation) != 0) {
            requests &= ~kRequestActivation;
            OnActivate((requests & 0xFFFFFF00u) | requested_active);
            Leave(this);
            continue;
        }
        Leave(this);
        if (active == 0 && wait_inactive != 0) {
            event.Wait(DirectX_GetTimeout(kTimeoutKind), 0);
        } else {
            Step();
        }
    }
}

S3RE_METHOD(0x005b5dc0, framework::CGameMainWindow::OnClose);

// WM_CLOSE of the game window: tells the application, then the default handling.
std::uint32_t framework::CGameMainWindow::OnClose(SystemWindow* hwnd) {
    static_cast<framework::CGameAppDraw*>(g_app.get())->StopThreads();

    return static_cast<std::uint32_t>(AnswerAsUsual(hwnd, kWmClose, 0, 0));
}

S3RE_METHOD(0x005b5df0, framework::CGameMainWindow::OnPaint);

// WM_PAINT of the game window: validates it without drawing (the game draws through DirectDraw).
std::uint32_t framework::CGameMainWindow::OnPaint(SystemWindow* hwnd) {
    std::uint8_t paint[kPaintStructBytes];  // PAINTSTRUCT
    StartPainting(hwnd, paint);
    return StopPainting(hwnd, paint);
}

S3RE_METHOD(0x005b5e20, framework::CGameMainWindow::OnSetCursor);

// WM_SETCURSOR of the game window: the default handling.
std::uint32_t framework::CGameMainWindow::OnSetCursor(SystemWindow* hwnd, std::uint32_t cursorWindow,
                                                      std::uint32_t hitTest, std::uint32_t message) {
    return static_cast<std::uint32_t>(AnswerAsUsual(hwnd, kWmSetCursor, cursorWindow, MakeLong(hitTest, message)));
}

S3RE_METHOD(0x005b5e50, framework::CGameMainWindow::OnSysCommand);

// WM_SYSCOMMAND of the game window: the Alt key's menu (SC_KEYMENU) is swallowed, the rest gets the default handling.
std::uint32_t framework::CGameMainWindow::OnSysCommand(SystemWindow* hwnd, std::uint32_t command, std::uint32_t x,
                                                       std::uint32_t y) {
    if ((command & kScMask) == kScKeyMenu) {
        return command;
    }
    return static_cast<std::uint32_t>(AnswerAsUsual(hwnd, kWmSysCommand, command, MakeLong(x, y)));
}

S3RE_FUNCTION(0x005b8c00, DirectX_GetApplication);

s3re::game::framework::CApplication* DirectX_GetApplication() { return g_app.get(); }

}  // namespace s3re::game
