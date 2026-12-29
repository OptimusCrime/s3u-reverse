// The framework's window classes (Win32\Classes.cpp, DirectX\Gamebase.cpp
// and the code between Gamebase.cpp and Dxbase.cpp; RTTI names):
// Win32::CWindowBase -> CWindow -> CMainWindow -> DirectX::CDirectXMainWindow
// -> DirectX::CGameMainWindow (-> CSiedlerMainWindow, the game's window).
// All thiscall; `this` is the window object (+0 vtable, +4 its HWND).
//
// Window vtable slots (re/directx_framework.md): 1 Create(title), 2
// GetWindowClass(WNDCLASSA*), 3 WindowProc(hwnd, msg, wParam, lParam), 4
// OnDestroy(hwnd), 5 OnActivateApp(hwnd, active, threadId), 6 OnClose(hwnd),
// 7 OnEraseBackground(hwnd, dc), 8 OnPaint(hwnd), 9 OnSetCursor(hwnd,
// window, hitTest, message), 10 OnSysCommand(hwnd, command, x, y).
//
// Win32::CWindow::Create (0x0060fea0, slot 1): (const string* title) ret 4:
//   a CREATESTRUCT on the stack (no parameter, menu or parent, position and
//   size CW_USEDEFAULT, style WS_OVERLAPPEDWINDOW 0xcf0000, no extended
//   style, the title's text or "" (0x6553a0); its hInstance and class name
//   are left uninitialized, CreateEx reads neither), then CreateEx. EAX =
//   CreateEx's.
// Win32::CWindow::CreateEx (0x0060ff00): (const CREATESTRUCT* cs) ret 4:
//   copies the WNDCLASSA that slot 2 returns, keeps its cbWndExtra in
//   0x7e9170 (where the window procedure keeps the object pointer) and
//   grows it by 4, puts in the window procedure 0x610040, RegisterClassA
//   (result ignored: the class exists after the first window), remembers
//   `this` in 0x7e9174, then CreateWindowExA(cs's extended style, the
//   class's name, cs's name, style, x, y, cx, cy, parent, menu, g_app's
//   hInstance (+8), cs's parameter). EAX = the window handle.
// Win32::CWindow::GetWindowClass (0x0060ffa0, slot 2): (WNDCLASSA* out) ret
//   4: style 0, the procedure 0x610040, no extra bytes, g_app's hInstance,
//   LoadIconA(0, IDI_APPLICATION), LoadCursorA(0, IDC_ARROW) (in this
//   order), COLOR_WINDOW + 1, no menu, "CWindow" (0x7a4598). EAX = out.
// Win32::CWindow::WindowProc (0x00610020, slot 3): DefWindowProcA. ret 10h.
// Win32::CWindow::StaticWindowProc (0x00610040, our name; a function start
//   Ghidra merged into 0x610020): the window class's procedure (stdcall hwnd,
//   msg, wParam, lParam): the object = GetWindowLongA(hwnd, 0x7e9170); the
//   first message (none yet) attaches the window being created (0x7e9174):
//   SetWindowLongA(hwnd, 0x7e9170, it), its +4 = hwnd, 0x7e9174 = 0. Then
//   the object's slot 3. EAX = slot 3's.
// Win32::CMainWindow::OnDestroy (0x006100d0, slot 4): PostQuitMessage(0).
//   ret 4 (EAX is what PostQuitMessage leaves; callers ignore it).
// Win32::CMainWindow::WindowProc (0x006100e0, slot 3): WM_DESTROY (2) ->
//   slot 4 (hwnd), EAX = 0; others: CWindow::WindowProc (called directly).
// DirectX::CDirectXMainWindow::OnActivateApp (0x005b9000, slot 5): (hwnd,
//   active, threadId) ret 0Ch: GetApplication() (0x5b8c00) slot 2
//   (SetActive) with active != 0 (the pushed dword's upper bytes are those
//   of `active`). EAX = SetActive's.
// DirectX::CDirectXMainWindow::WindowProc (0x005b9020, slot 3):
//   WM_ACTIVATEAPP (0x1c) -> slot 5 (hwnd, wParam, lParam), EAX = 0;
//   others: CMainWindow::WindowProc (called directly).
// DirectX::CGameMainWindow::Create (0x005b5d50, slot 1): (const string*
//   title) ret 4: a CREATESTRUCT for a full-screen popup: extended style
//   WS_EX_TOPMOST (8), style WS_POPUP | WS_VISIBLE | WS_SYSMENU (0x90080000),
//   position 0,0, size GetSystemMetrics(SM_CXSCREEN) x (SM_CYSCREEN) (in this
//   order), no parent, menu or parameter, the title's text or ""; then
//   CWindow::CreateEx. EAX = CreateEx's.
// DirectX::CGameMainWindow::WindowProc (0x005b5ea0, slot 3): WM_PAINT (0xf)
//   -> slot 8 (hwnd), WM_CLOSE (0x10) -> slot 6 (hwnd), both EAX = 0;
//   WM_ERASEBKGND (0x14) -> slot 7 (hwnd, wParam), EAX = its; WM_SETCURSOR
//   (0x20) -> slot 9 (hwnd, wParam, LOWORD, HIWORD of lParam), EAX = its;
//   WM_SYSCOMMAND (0x112) -> slot 10 (hwnd, wParam, the sign-extended
//   LOWORD and HIWORD), EAX = 0; others: CDirectXMainWindow::WindowProc.
// Destructors (EAX: ~CObject's, unchanged): Win32::CWindowBase (0x0060f9a0)
//   vtable 0x65d854, then ~CObject (0x610330); Win32::CWindow (0x0060fe90)
//   vtable 0x65d85c, then ~CWindowBase; DirectX::CGameMainWindow
//   (0x005b5d30) vtable 0x65c9c8, the game's main window pointer 0x7e8be8 =
//   0, then ~CWindow.

#include "game/framework/thread_layout.h"
#include "game/framework/win32_api_idioms.h"
#include "game/framework/framework_layout.h"
#include "game/framework/directx_game_app_layout.h"
#include "game/framework/main_window_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "system/windowing.h"
#include "game/call.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
SystemWindow* __fastcall Win32_CWindow_CreateEx(s3re::game::framework::CWindow* self, void* /*edx*/,
                                                const void* createStruct);  // framework/win32_windows.cpp
s3re::game::framework::CApplication* __cdecl DirectX_GetApplication();                             // framework/directx_gamebase.cpp

namespace {

constexpr std::uintptr_t kCreateEx = 0x0060ff00;
constexpr std::uintptr_t kStaticWindowProc = 0x00610040;
constexpr std::uintptr_t kGetApplication = 0x005b8c00;  // DirectX::GetApplication

// Window vtable slots.
constexpr std::uint32_t kSlotGetWindowClass = 2;
constexpr std::uint32_t kSlotWindowProc = 3;
constexpr std::uint32_t kSlotOnDestroy = 4;
constexpr std::uint32_t kSlotOnActivateApp = 5;
constexpr std::uint32_t kSlotOnClose = 6;
constexpr std::uint32_t kSlotOnEraseBackground = 7;
constexpr std::uint32_t kSlotOnPaint = 8;
constexpr std::uint32_t kSlotOnSetCursor = 9;
constexpr std::uint32_t kSlotOnSysCommand = 10;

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
constexpr std::uint32_t kOverlappedWindow = 0xcf0000;  // WS_OVERLAPPEDWINDOW (raw-ok: a style, not an offset)
constexpr std::uint32_t kFullScreenPopup = 0x90080000;  // WS_POPUP | WS_VISIBLE | WS_SYSMENU
constexpr std::uint32_t kExTopmost = 8;                 // WS_EX_TOPMOST
constexpr std::int32_t kScreenWidth = 0;                // SM_CXSCREEN
constexpr std::int32_t kScreenHeight = 1;               // SM_CYSCREEN
constexpr std::uintptr_t kStandardResource = 0x7f00;    // IDI_APPLICATION / IDC_ARROW
constexpr std::uintptr_t kWindowBackground = 6;         // COLOR_WINDOW + 1
constexpr std::int32_t kObjectPointerBytes = sizeof(void*);         // the extra bytes CreateEx adds for the object

using Arg1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Arg2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using Arg3Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);
using Arg4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                          std::uint32_t d);

// The title's text, or the static empty string's (0x6553a0): c_str().
const char* TitleText(const msvc6::String* title) {
    return msvc6::detail::CStr(title);
}

void CallCreateEx(framework::CWindow* self, const WindowCreation* cs) {
    S3RE_CALL(kCreateEx, Win32_CWindow_CreateEx)(self, nullptr, cs);
}

}  // namespace

using WindowDestroyFn = std::uint32_t(__fastcall*)(framework::CGameMainWindow* self, void* edx);

void __fastcall Win32_CWindow_Create(s3re::game::framework::CWindow* self, void* edx, const msvc6::String* title);
SystemWindow* __fastcall Win32_CWindow_CreateEx(s3re::game::framework::CWindow* self, void* edx, const void* cs);
WindowClass* __fastcall Win32_CWindow_GetWindowClass(s3re::game::framework::CWindow* self, void* edx, WindowClass* out);
std::uintptr_t __fastcall Win32_CWindow_WindowProc(s3re::game::framework::CWindow* self, void* edx, SystemWindow* hwnd, std::uint32_t message,
                                                  std::uintptr_t wParam, std::uintptr_t lParam);
std::intptr_t __stdcall Win32_CWindow_StaticWindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                                                      std::intptr_t lParam);
std::uint32_t __fastcall Win32_CMainWindow_OnDestroy(s3re::game::framework::CMainWindow* self, void* edx, SystemWindow* hwnd);
std::uintptr_t __fastcall Win32_CMainWindow_WindowProc(s3re::game::framework::CMainWindow* self, void* edx, SystemWindow* hwnd, std::uint32_t message,
                                                      std::uintptr_t wParam, std::uintptr_t lParam);
std::uint32_t __fastcall DirectX_CDirectXMainWindow_OnActivateApp(s3re::game::framework::CDirectXMainWindow* self, void* edx, SystemWindow* hwnd,
                                                                  std::uint32_t active, std::uint32_t threadId);
std::uintptr_t __fastcall DirectX_CDirectXMainWindow_WindowProc(s3re::game::framework::CDirectXMainWindow* self, void* edx, SystemWindow* hwnd,
                                                               std::uint32_t message, std::uintptr_t wParam,
                                                               std::uintptr_t lParam);
void __fastcall DirectX_CGameMainWindow_Create(s3re::game::framework::CGameMainWindow* self, void* edx, const msvc6::String* title);
std::uintptr_t __fastcall DirectX_CGameMainWindow_WindowProc(s3re::game::framework::CGameMainWindow* self, void* edx, SystemWindow* hwnd,
                                                            std::uint32_t message, std::uintptr_t wParam,
                                                            std::uintptr_t lParam);
void __fastcall Win32_CWindowBase_Destructor(s3re::game::framework::CWindowBase* self, void* edx);
void __fastcall Win32_CWindow_Destructor(s3re::game::framework::CWindow* self, void* edx);
void __fastcall DirectX_CGameMainWindow_Destructor(s3re::game::framework::CGameMainWindow* self, void* edx);

S3RE_HOOK(0x0060fea0, Win32_CWindow_Create, decltype(&Win32_CWindow_Create), Original_Win32_CWindow_Create, Win32_CWindow_Create);
using WindowCreateExFn = decltype(&Win32_CWindow_CreateEx);
S3RE_HOOK(0x0060ff00, Win32_CWindow_CreateEx, WindowCreateExFn, Original_Win32_CWindow_CreateEx,
          Win32_CWindow_CreateEx);
using WindowClassFn = decltype(&Win32_CWindow_GetWindowClass);
S3RE_HOOK(0x0060ffa0, Win32_CWindow_GetWindowClass, WindowClassFn, Original_Win32_CWindow_GetWindowClass,
          Win32_CWindow_GetWindowClass);
S3RE_HOOK(0x00610020, Win32_CWindow_WindowProc, decltype(&Win32_CWindow_WindowProc), Original_Win32_CWindow_WindowProc,
          Win32_CWindow_WindowProc);
using StaticWindowProcFn = decltype(&Win32_CWindow_StaticWindowProc);
S3RE_HOOK(0x00610040, Win32_CWindow_StaticWindowProc, StaticWindowProcFn, Original_Win32_CWindow_StaticWindowProc,
          Win32_CWindow_StaticWindowProc);
using WindowHandlerFn = decltype(&Win32_CMainWindow_OnDestroy);
S3RE_HOOK(0x006100d0, Win32_CMainWindow_OnDestroy, WindowHandlerFn, Original_Win32_CMainWindow_OnDestroy,
          Win32_CMainWindow_OnDestroy);
S3RE_HOOK(0x006100e0, Win32_CMainWindow_WindowProc, decltype(&Win32_CMainWindow_WindowProc), Original_Win32_CMainWindow_WindowProc,
          Win32_CMainWindow_WindowProc);
using ActivateAppFn = decltype(&DirectX_CDirectXMainWindow_OnActivateApp);
S3RE_HOOK(0x005b9000, DirectX_CDirectXMainWindow_OnActivateApp, ActivateAppFn,
          Original_DirectX_CDirectXMainWindow_OnActivateApp, DirectX_CDirectXMainWindow_OnActivateApp);
S3RE_HOOK(0x005b9020, DirectX_CDirectXMainWindow_WindowProc, decltype(&DirectX_CDirectXMainWindow_WindowProc),
          Original_DirectX_CDirectXMainWindow_WindowProc, DirectX_CDirectXMainWindow_WindowProc);
S3RE_HOOK(0x005b5d50, DirectX_CGameMainWindow_Create, decltype(&DirectX_CGameMainWindow_Create), Original_DirectX_CGameMainWindow_Create,
          DirectX_CGameMainWindow_Create);
S3RE_HOOK(0x005b5ea0, DirectX_CGameMainWindow_WindowProc, decltype(&DirectX_CGameMainWindow_WindowProc), Original_DirectX_CGameMainWindow_WindowProc,
          DirectX_CGameMainWindow_WindowProc);
S3RE_HOOK(0x0060f9a0, Win32_CWindowBase_Destructor, decltype(&Win32_CWindowBase_Destructor), Original_Win32_CWindowBase_Destructor,
          Win32_CWindowBase_Destructor);
S3RE_HOOK(0x0060fe90, Win32_CWindow_Destructor, decltype(&Win32_CWindow_Destructor), Original_Win32_CWindow_Destructor, Win32_CWindow_Destructor);
S3RE_HOOK(0x005b5d30, DirectX_CGameMainWindow_Destructor, decltype(&DirectX_CGameMainWindow_Destructor), Original_DirectX_CGameMainWindow_Destructor,
          DirectX_CGameMainWindow_Destructor);

// Purpose: creates an ordinary overlapped window with the given title
// (default position and size).
void __fastcall Win32_CWindow_Create(s3re::game::framework::CWindow* self, void* /*edx*/, const msvc6::String* title) {
    WindowCreation cs{};
    cs.height = cs.width = cs.y = cs.x = kUseDefault;
    cs.style = kOverlappedWindow;
    cs.title = TitleText(title);
    CallCreateEx(self, &cs);
}

// Purpose: registers the window's class (with the framework's window
// procedure) and creates the window for this object.
SystemWindow* __fastcall Win32_CWindow_CreateEx(s3re::game::framework::CWindow* self, void* /*edx*/, const void* createStruct) {
    const auto* cs = static_cast<const WindowCreation*>(createStruct);
    WindowClass result;  // (returned by value in the original)
    WindowClass windowClass;
    std::memcpy(&windowClass, self->GetWindowClass(&result), sizeof(windowClass));
    g_windowObjectOffset = windowClass.window_extra_bytes;
    windowClass.procedure = S3RE_CALL(kStaticWindowProc, Win32_CWindow_StaticWindowProc);
    windowClass.window_extra_bytes += kObjectPointerBytes;
    AddWindowClass(&windowClass);
    g_windowBeingCreated = self;
    const framework::CApplication* app = g_app.get();
    return static_cast<SystemWindow*>(NewWindow(cs->extended_style, windowClass.name, cs->title, cs->style,
                                                                    cs->x, cs->y, cs->width, cs->height, cs->parent, cs->menu,
                                                                    app->instance, cs->parameter));
}

// Purpose: the window class of a plain framework window ("CWindow": the
// standard icon and arrow cursor, the window colour as background).
WindowClass* __fastcall Win32_CWindow_GetWindowClass(s3re::game::framework::CWindow* /*self*/, void* /*edx*/, WindowClass* out) {
    WindowClass windowClass{};
    windowClass.procedure = S3RE_CALL(kStaticWindowProc, Win32_CWindow_StaticWindowProc);
    windowClass.program = g_app.get()->instance;
    windowClass.icon = LoadIconPicture(nullptr, kStandardResource);
    windowClass.cursor = LoadPointerPicture(nullptr, ResourceName(kStandardResource));
    windowClass.background = framework::NumberInPlaceOf<void>(kWindowBackground);
    windowClass.name = texts::kCWindowClassName.c_str();
    std::memcpy(out, &windowClass, sizeof(windowClass));
    return out;
}

// Purpose: a plain window's message handling: Windows' default.
std::uintptr_t __fastcall Win32_CWindow_WindowProc(s3re::game::framework::CWindow* /*self*/, void* /*edx*/, SystemWindow* hwnd, std::uint32_t message,
                                                  std::uintptr_t wParam, std::uintptr_t lParam) {
    return AnswerAsUsual(hwnd, message, wParam, lParam);
}

// Purpose: the window procedure of every framework window: finds the C++
// object of the window (attaching the one being created on the first
// message) and passes the message to its WindowProc.
std::intptr_t __stdcall Win32_CWindow_StaticWindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                                                      std::intptr_t lParam) {
    auto* object = framework::WindowLongObject<framework::CWindow>(
        WindowValue(hwnd, g_windowObjectOffset));
    if (object == nullptr) {
        object = g_windowBeingCreated.get();
        SetWindowValue(hwnd, g_windowObjectOffset, framework::WindowLongOf(object));
        object->window = hwnd;
        g_windowBeingCreated = nullptr;
    }
    return static_cast<std::intptr_t>(object->WindowProc(hwnd, message, wParam, static_cast<std::uintptr_t>(lParam)));
}

// Purpose: WM_DESTROY of the main window: ends the message loop.
std::uint32_t __fastcall Win32_CMainWindow_OnDestroy(s3re::game::framework::CMainWindow* /*self*/, void* /*edx*/, SystemWindow* /*hwnd*/) {
    PostQuit(0);
    return 0;  // EAX is PostQuitMessage's leftover; callers ignore it
}

// Purpose: the main window's message handling: WM_DESTROY goes to
// OnDestroy, the rest to Windows' default.
std::uintptr_t __fastcall Win32_CMainWindow_WindowProc(s3re::game::framework::CMainWindow* self, void* /*edx*/, SystemWindow* hwnd, std::uint32_t message,
                                                      std::uintptr_t wParam, std::uintptr_t lParam) {
    if (message == kWmDestroy) {
        self->OnDestroy(hwnd);
        return 0;
    }
    return self->CWindow::WindowProc(hwnd, message, wParam, lParam);
}

// Purpose: WM_ACTIVATEAPP: tells the application whether the game is now in
// the foreground.
std::uint32_t __fastcall DirectX_CDirectXMainWindow_OnActivateApp(s3re::game::framework::CDirectXMainWindow* /*self*/, void* /*edx*/, SystemWindow* /*hwnd*/,
                                                                  std::uint32_t active, std::uint32_t /*threadId*/) {
    auto* const app = static_cast<framework::CGameAppDraw*>(S3RE_CALL(kGetApplication, DirectX_GetApplication)());
    // (the pushed dword: `active`'s upper bytes, the bool in the low byte)
    const std::uint32_t flag = (active & 0xFFFFFF00u) | (active != 0 ? 1u : 0u);
    return app->SetActive(flag);
}

// Purpose: the DirectX main window's message handling: WM_ACTIVATEAPP goes
// to OnActivateApp, the rest to the main window's handling.
std::uintptr_t __fastcall DirectX_CDirectXMainWindow_WindowProc(s3re::game::framework::CDirectXMainWindow* self, void* /*edx*/, SystemWindow* hwnd,
                                                               std::uint32_t message, std::uintptr_t wParam,
                                                               std::uintptr_t lParam) {
    if (message == kWmActivateApp) {
        self->OnActivateApp(hwnd, static_cast<std::uint32_t>(wParam), static_cast<std::uint32_t>(lParam));  // x64-ok: a number, no address
        return 0;
    }
    return self->CMainWindow::WindowProc(hwnd, message, wParam, lParam);
}

// Purpose: creates the game's window: a topmost popup covering the screen.
void __fastcall DirectX_CGameMainWindow_Create(s3re::game::framework::CGameMainWindow* self, void* /*edx*/, const msvc6::String* title) {
    WindowCreation cs{};
    cs.extended_style = kExTopmost;
    cs.title = TitleText(title);
    cs.style = kFullScreenPopup;
    cs.width = SystemMeasure(kScreenWidth);
    cs.height = SystemMeasure(kScreenHeight);
    CallCreateEx(self, &cs);
}

// Purpose: the game window's message handling: paint, close, erase
// background, cursor and system commands go to the window's handlers, the
// rest to the DirectX main window's handling.
std::uintptr_t __fastcall DirectX_CGameMainWindow_WindowProc(s3re::game::framework::CGameMainWindow* self, void* /*edx*/, SystemWindow* hwnd,
                                                            std::uint32_t message, std::uintptr_t wParam,
                                                            std::uintptr_t lParam) {
    switch (message) {
        case kWmPaint:
            self->OnPaint(hwnd);
            return 0;
        case kWmClose:
            self->OnClose(hwnd);
            return 0;
        case kWmEraseBackground:
            return self->OnEraseBackground(hwnd, static_cast<std::uint32_t>(wParam));  // x64-ok: a number, no address
        case kWmSetCursor:
            return self->OnSetCursor(hwnd, static_cast<std::uint32_t>(wParam), lParam & 0xFFFF,  // x64-ok: a number, no address
                                     static_cast<std::uint32_t>(lParam) >> 16);  // x64-ok: a number, no address
        case kWmSysCommand: {
            const auto x = static_cast<std::int16_t>(lParam & 0xFFFF);
            const auto y = static_cast<std::int16_t>(lParam >> 16);
            self->OnSysCommand(hwnd, static_cast<std::uint32_t>(wParam), static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y));  // x64-ok: a number, no address
            return 0;
        }
        default:
            return self->CDirectXMainWindow::WindowProc(hwnd, message, wParam, lParam);
    }
}

// Purpose: destructor of the window base class.
void __fastcall Win32_CWindowBase_Destructor(s3re::game::framework::CWindowBase* self, void* /*edx*/) {
    self->CWindowBase::~CWindowBase();
}

framework::CWindowBase::~CWindowBase() noexcept(false) { S3RE_ORIGINAL_VTABLE(this, kCWindowBase); }

// Purpose: destructor of a framework window.
void __fastcall Win32_CWindow_Destructor(s3re::game::framework::CWindow* self, void* /*edx*/) {
    self->CWindow::~CWindow();
}

framework::CWindow::~CWindow() noexcept(false) { S3RE_ORIGINAL_VTABLE(this, kCWindow); }

// Purpose: destructor of the game's window (forgets the main window).
void __fastcall DirectX_CGameMainWindow_Destructor(s3re::game::framework::CGameMainWindow* self, void* /*edx*/) {
    self->CGameMainWindow::~CGameMainWindow();
}

framework::CGameMainWindow::~CGameMainWindow() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCGameMainWindow);
    g_gameMainWindow = nullptr;
}

}  // namespace s3re::game
