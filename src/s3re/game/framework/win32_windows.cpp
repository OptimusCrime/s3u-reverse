// The framework's window classes: CWindowBase -> CWindow -> CMainWindow -> CDirectXMainWindow -> CGameMainWindow (->
// CSiedlerMainWindow, the game's window).

#include "game/framework/directx_gamebase.h"
#include "game/framework/thread_layout.h"
#include "game/framework/win32_api_idioms.h"
#include "game/framework/framework_layout.h"
#include "game/framework/directx_game_app_layout.h"
#include "game/framework/main_window_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "system/windowing.h"
#include "game/call.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

namespace {

// Window messages.
constexpr std::uint32_t kWmDestroy = 0x2;
constexpr std::uint32_t kWmPaint = 0xf;
constexpr std::uint32_t kWmClose = 0x10;
constexpr std::uint32_t kWmEraseBackground = 0x14;
constexpr std::uint32_t kWmActivateApp = 0x1c;
constexpr std::uint32_t kWmSetCursor = 0x20;
constexpr std::uint32_t kWmSysCommand = 0x112;

// Window creation values.
constexpr std::int32_t kUseDefault = static_cast<std::int32_t>(0x80000000);  // CW_USEDEFAULT
constexpr std::uint32_t kOverlappedWindow = 0xcf0000;        // WS_OVERLAPPEDWINDOW (raw-ok: a style, not an offset)
constexpr std::uint32_t kFullScreenPopup = 0x90080000;       // WS_POPUP | WS_VISIBLE | WS_SYSMENU
constexpr std::uint32_t kExTopmost = 8;                      // WS_EX_TOPMOST
constexpr std::int32_t kScreenWidth = 0;                     // SM_CXSCREEN
constexpr std::int32_t kScreenHeight = 1;                    // SM_CYSCREEN
constexpr std::uintptr_t kStandardResource = 0x7f00;         // IDI_APPLICATION / IDC_ARROW
constexpr std::uintptr_t kWindowBackground = 6;              // COLOR_WINDOW + 1
constexpr std::int32_t kObjectPointerBytes = sizeof(void*);  // the extra bytes CreateEx adds for the object

void CallCreateEx(framework::CWindow* self, const WindowCreation* cs) { self->CreateEx(cs); }

}  // namespace

std::intptr_t Win32_CWindow_StaticWindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                                             std::intptr_t lParam);

S3RE_METHOD(0x0060fea0, framework::CWindow::Create);
S3RE_METHOD(0x0060ff00, framework::CWindow::CreateEx);
S3RE_METHOD(0x0060ffa0, framework::CWindow::GetWindowClass);
S3RE_METHOD(0x00610020, framework::CWindow::WindowProc);
S3RE_FUNCTION(0x00610040, Win32_CWindow_StaticWindowProc);
S3RE_METHOD(0x006100d0, framework::CMainWindow::OnDestroy);
S3RE_METHOD(0x006100e0, framework::CMainWindow::WindowProc);
S3RE_METHOD(0x005b9000, framework::CDirectXMainWindow::OnActivateApp);
S3RE_METHOD(0x005b9020, framework::CDirectXMainWindow::WindowProc);
S3RE_METHOD(0x005b5d50, framework::CGameMainWindow::Create);
S3RE_METHOD(0x005b5ea0, framework::CGameMainWindow::WindowProc);
S3RE_METHOD(0x0060f9a0, framework::CWindowBase::~CWindowBase);
S3RE_METHOD(0x0060fe90, framework::CWindow::~CWindow);
S3RE_METHOD(0x005b5d30, framework::CGameMainWindow::~CGameMainWindow);

// Creates an ordinary overlapped window with the given title (default position and size).
void framework::CWindow::Create(const std::string* title) {
    WindowCreation cs{};
    cs.height = cs.width = cs.y = cs.x = kUseDefault;
    cs.style = kOverlappedWindow;
    cs.title = title->c_str();
    CallCreateEx(this, &cs);
}

// Registers the window's class (with the framework's window procedure) and creates the window for this object.
SystemWindow* framework::CWindow::CreateEx(const void* createStruct) {
    const auto* cs = static_cast<const WindowCreation*>(createStruct);
    WindowClass result;  // (returned by value in the original)
    WindowClass windowClass;
    std::memcpy(&windowClass, GetWindowClass(&result), sizeof(windowClass));
    g_windowObjectOffset = windowClass.window_extra_bytes;
    windowClass.procedure = &Win32_CWindow_StaticWindowProc;
    windowClass.window_extra_bytes += kObjectPointerBytes;
    AddWindowClass(&windowClass);
    g_windowBeingCreated = this;
    const framework::CApplication* app = g_app.get();
    return static_cast<SystemWindow*>(NewWindow(cs->extended_style, windowClass.name, cs->title, cs->style, cs->x,
                                                cs->y, cs->width, cs->height, cs->parent, cs->menu, app->instance,
                                                cs->parameter));
}

// The window class of a plain framework window ("CWindow": the standard icon and arrow cursor, the window colour as
// background).
WindowClass* framework::CWindow::GetWindowClass(WindowClass* out) {
    WindowClass windowClass{};
    windowClass.procedure = &Win32_CWindow_StaticWindowProc;
    windowClass.program = g_app.get()->instance;
    windowClass.icon = LoadIconPicture(nullptr, kStandardResource);
    windowClass.cursor = LoadPointerPicture(nullptr, ResourceName(kStandardResource));
    windowClass.background = framework::NumberInPlaceOf<void>(kWindowBackground);
    windowClass.name = texts::kCWindowClassName.c_str();
    std::memcpy(out, &windowClass, sizeof(windowClass));
    return out;
}

// A plain window's message handling: Windows' default.
std::uintptr_t framework::CWindow::WindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                                              std::uintptr_t lParam) {
    return AnswerAsUsual(hwnd, message, wParam, lParam);
}

// The window procedure of every framework window: finds the C++ object of the window (attaching the one being created
// on the first message) and passes the message to its WindowProc.
std::intptr_t Win32_CWindow_StaticWindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                                             std::intptr_t lParam) {
    auto* object = framework::WindowLongObject<framework::CWindow>(WindowValue(hwnd, g_windowObjectOffset));
    if (object == nullptr) {
        object = g_windowBeingCreated.get();
        SetWindowValue(hwnd, g_windowObjectOffset, framework::WindowLongOf(object));
        object->window = hwnd;
        g_windowBeingCreated = nullptr;
    }
    return static_cast<std::intptr_t>(object->WindowProc(hwnd, message, wParam, static_cast<std::uintptr_t>(lParam)));
}

// WM_DESTROY of the main window: ends the message loop.
std::uint32_t framework::CMainWindow::OnDestroy(SystemWindow* /*hwnd*/) {
    PostQuit(0);
    return 0;
}

// The main window's message handling: WM_DESTROY goes to OnDestroy, the rest to Windows' default.
std::uintptr_t framework::CMainWindow::WindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                                                  std::uintptr_t lParam) {
    if (message == kWmDestroy) {
        OnDestroy(hwnd);
        return 0;
    }
    return CWindow::WindowProc(hwnd, message, wParam, lParam);
}

// WM_ACTIVATEAPP: tells the application whether the game is now in the foreground.
std::uint32_t framework::CDirectXMainWindow::OnActivateApp(SystemWindow* /*hwnd*/, std::uint32_t active,
                                                           std::uint32_t /*threadId*/) {
    auto* const app = static_cast<framework::CGameAppDraw*>(DirectX_GetApplication());
    const std::uint32_t flag = (active & 0xFFFFFF00u) | (active != 0 ? 1u : 0u);
    return app->SetActive(flag);
}

// The DirectX main window's message handling: WM_ACTIVATEAPP goes to OnActivateApp, the rest to the main window's
// handling.
std::uintptr_t framework::CDirectXMainWindow::WindowProc(SystemWindow* hwnd, std::uint32_t message,
                                                         std::uintptr_t wParam, std::uintptr_t lParam) {
    if (message == kWmActivateApp) {
        // x64-ok: a number, no address
        OnActivateApp(hwnd, static_cast<std::uint32_t>(wParam), static_cast<std::uint32_t>(lParam));
        return 0;
    }
    return CMainWindow::WindowProc(hwnd, message, wParam, lParam);
}

// Creates the game's window: a topmost popup covering the screen.
void framework::CGameMainWindow::Create(const std::string* title) {
    WindowCreation cs{};
    cs.extended_style = kExTopmost;
    cs.title = title->c_str();
    cs.style = kFullScreenPopup;
    cs.width = SystemMeasure(kScreenWidth);
    cs.height = SystemMeasure(kScreenHeight);
    CallCreateEx(this, &cs);
}

// The game window's message handling: paint, close, erase background, cursor and system commands go to the window's
// handlers, the rest to the DirectX main window's handling.
std::uintptr_t framework::CGameMainWindow::WindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                                                      std::uintptr_t lParam) {
    switch (message) {
    case kWmPaint: OnPaint(hwnd); return 0;
    case kWmClose: OnClose(hwnd); return 0;
    case kWmEraseBackground:
        return OnEraseBackground(hwnd, static_cast<std::uint32_t>(wParam));  // x64-ok: a number, no address
    case kWmSetCursor:
        // x64-ok: a number, no address
        return OnSetCursor(hwnd, static_cast<std::uint32_t>(wParam), lParam & 0xFFFF,
                           static_cast<std::uint32_t>(lParam) >> 16);  // x64-ok: a number, no address
    case kWmSysCommand: {
        const auto x = static_cast<std::int16_t>(lParam & 0xFFFF);
        const auto y = static_cast<std::int16_t>(lParam >> 16);
        // x64-ok: a number, no address
        OnSysCommand(hwnd, static_cast<std::uint32_t>(wParam), static_cast<std::uint32_t>(x),
                     static_cast<std::uint32_t>(y));
        return 0;
    }
    default: return CDirectXMainWindow::WindowProc(hwnd, message, wParam, lParam);
    }
}

// Destructor of the window base class.
framework::CWindowBase::~CWindowBase() noexcept(false) = default;

// Destructor of a framework window.
framework::CWindow::~CWindow() noexcept(false) = default;

// Destructor of the game's window (forgets the main window).
framework::CGameMainWindow::~CGameMainWindow() noexcept(false) { g_gameMainWindow = nullptr; }

}  // namespace s3re::game
