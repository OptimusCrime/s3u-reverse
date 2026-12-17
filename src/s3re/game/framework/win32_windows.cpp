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
#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "game/call.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game { struct CSiedlerMainWindowFields; }

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CWindow_CreateEx(CSiedlerMainWindowFields* self, void* /*edx*/,
                                                const void* createStruct);  // framework/win32_windows.cpp
std::uint8_t* __cdecl DirectX_GetApplication();                             // framework/directx_gamebase.cpp

namespace {

#pragma pack(push, 1)
// The window object as these members use it.
struct WindowObject {
    void* const* vtable;  // +0x00
    void* handle;         // +0x04 the HWND (set on the first message)
};
// Win32 CREATESTRUCTA (as the framework fills it on the stack).
struct CreateStruct {
    void* param;            // +0x00 lpCreateParams
    void* instance;         // +0x04 hInstance (not read by CreateEx)
    void* menu;             // +0x08
    void* parent;           // +0x0c
    std::int32_t cy;        // +0x10
    std::int32_t cx;        // +0x14
    std::int32_t y;         // +0x18
    std::int32_t x;         // +0x1c
    std::uint32_t style;    // +0x20
    const char* name;       // +0x24
    const char* className;  // +0x28 (not read by CreateEx)
    std::uint32_t exStyle;  // +0x2c
};
// Win32 WNDCLASSA.
struct WindowClass {
    std::uint32_t style;      // +0x00
    std::uintptr_t procedure;  // +0x04
    std::int32_t classExtra;  // +0x08
    std::int32_t windowExtra;  // +0x0c
    void* instance;           // +0x10
    void* icon;               // +0x14
    void* cursor;             // +0x18
    std::uintptr_t background;  // +0x1c
    const char* menuName;     // +0x20
    const char* className;    // +0x24
};
// The application object's start (Win32::CApplication).
struct ApplicationView {
    std::uint8_t unk00[8];
    void* instance;  // +0x08 the module's HINSTANCE
};
#pragma pack(pop)
static_assert(sizeof(CreateStruct) == 0x30);
static_assert(sizeof(WindowClass) == 0x28);
static_assert(offsetof(ApplicationView, instance) == 8);

constexpr std::uintptr_t kWindowDestroy = 0x0060fe90;
constexpr std::uintptr_t kCreateEx = 0x0060ff00;
constexpr std::uintptr_t kWindowWindowProc = 0x00610020;     // CWindow::WindowProc
constexpr std::uintptr_t kMainWindowWindowProc = 0x006100e0;  // CMainWindow::WindowProc
constexpr std::uintptr_t kDirectXWindowProc = 0x005b9020;     // CDirectXMainWindow::WindowProc
S3RE_CODE_CONSTANT std::uintptr_t kStaticWindowProc = S3RE_CODE(0x00610040, Win32_CWindow_StaticWindowProc);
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
constexpr std::uint32_t kAppSlotSetActive = 2;  // the application's primary slot 2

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
constexpr std::int32_t kObjectPointerBytes = 4;         // the extra bytes CreateEx adds for the object

using Arg1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using Arg2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
using Arg3Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c);
using Arg4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                          std::uint32_t d);
using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);

template <typename Fn>
Fn Slot(const void* object, std::uint32_t slot) {
    return reinterpret_cast<Fn>((*static_cast<void* const* const*>(object))[slot]);
}

std::uint32_t Pointer(const void* p) { return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p)); }

// The title's text, or the static empty string's (0x6553a0): c_str().
const char* TitleText(const msvc6::String* title) {
    return msvc6::detail::CStr(title);
}

std::uint32_t CallCreateEx(void* self, const CreateStruct* cs) {
    return S3RE_CALL_AS(kCreateEx, Win32_CWindow_CreateEx, Arg1Fn)(self, nullptr, Pointer(cs));
}

}  // namespace

using WindowCreateFn = std::uint32_t(__fastcall*)(void* self, void* edx, const msvc6::String* title);
using WindowProcFn = std::uint32_t(__fastcall*)(void* self, void* edx, void* window, std::uint32_t message,
                                                std::uint32_t wParam, std::uint32_t lParam);
using WindowDestroyFn = std::uint32_t(__fastcall*)(void* self, void* edx);

std::uint32_t __fastcall Win32_CWindow_Create(void* self, void* edx, const msvc6::String* title);
std::uint32_t __fastcall Win32_CWindow_CreateEx(CSiedlerMainWindowFields* self, void* edx, const void* cs);
void* __fastcall Win32_CWindow_GetWindowClass(CSiedlerMainWindowFields* self, void* edx, void* out);
std::uint32_t __fastcall Win32_CWindow_WindowProc(void* self, void* edx, void* window, std::uint32_t message,
                                                  std::uint32_t wParam, std::uint32_t lParam);
std::uint32_t __stdcall Win32_CWindow_StaticWindowProc(void* window, std::uint32_t message, std::uint32_t wParam,
                                                       std::uint32_t lParam);
std::uint32_t __fastcall Win32_CMainWindow_OnDestroy(void* self, void* edx, void* window);
std::uint32_t __fastcall Win32_CMainWindow_WindowProc(void* self, void* edx, void* window, std::uint32_t message,
                                                      std::uint32_t wParam, std::uint32_t lParam);
std::uint32_t __fastcall DirectX_CDirectXMainWindow_OnActivateApp(void* self, void* edx, void* window,
                                                                  std::uint32_t active, std::uint32_t threadId);
std::uint32_t __fastcall DirectX_CDirectXMainWindow_WindowProc(void* self, void* edx, void* window,
                                                               std::uint32_t message, std::uint32_t wParam,
                                                               std::uint32_t lParam);
std::uint32_t __fastcall DirectX_CGameMainWindow_Create(void* self, void* edx, const msvc6::String* title);
std::uint32_t __fastcall DirectX_CGameMainWindow_WindowProc(void* self, void* edx, void* window,
                                                            std::uint32_t message, std::uint32_t wParam,
                                                            std::uint32_t lParam);
void __fastcall Win32_CWindowBase_Destructor(s3re::game::framework::CWindowBase* self, void* edx);
void __fastcall Win32_CWindow_Destructor(s3re::game::framework::CWindowBase* self, void* edx);
void __fastcall DirectX_CGameMainWindow_Destructor(void* self, void* edx);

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
std::uint32_t __fastcall Win32_CWindow_Create(void* self, void* /*edx*/, const msvc6::String* title) {
    CreateStruct cs{};
    cs.cy = cs.cx = cs.y = cs.x = kUseDefault;
    cs.style = kOverlappedWindow;
    cs.name = TitleText(title);
    return CallCreateEx(self, &cs);
}

// Purpose: registers the window's class (with the framework's window
// procedure) and creates the window for this object.
std::uint32_t __fastcall Win32_CWindow_CreateEx(CSiedlerMainWindowFields* self, void* /*edx*/, const void* createStruct) {
    const auto* cs = static_cast<const CreateStruct*>(createStruct);
    WindowClass windowClass;
    std::memcpy(&windowClass, reinterpret_cast<const void*>(Slot<Arg1Fn>(self, kSlotGetWindowClass)(
                                  self, nullptr, Pointer(&windowClass))),
                sizeof(windowClass));
    g_windowObjectOffset = windowClass.windowExtra;
    windowClass.procedure = kStaticWindowProc;
    windowClass.windowExtra += kObjectPointerBytes;
    g_importRegisterClassA.get()(&windowClass);
    g_windowBeingCreated = self;
    const auto* app = reinterpret_cast<const ApplicationView*>(g_app.get());
    return Pointer(g_importCreateWindowExA.get()(cs->exStyle, windowClass.className, cs->name, cs->style, cs->x,
                                                 cs->y, cs->cx, cs->cy, cs->parent, cs->menu, app->instance,
                                                 cs->param));
}

// Purpose: the window class of a plain framework window ("CWindow": the
// standard icon and arrow cursor, the window colour as background).
void* __fastcall Win32_CWindow_GetWindowClass(CSiedlerMainWindowFields* /*self*/, void* /*edx*/, void* out) {
    WindowClass windowClass{};
    windowClass.procedure = kStaticWindowProc;
    windowClass.instance = reinterpret_cast<const ApplicationView*>(g_app.get())->instance;
    windowClass.icon = g_importLoadIconA.get()(nullptr, kStandardResource);
    windowClass.cursor = g_importLoadCursorA.get()(nullptr, reinterpret_cast<const char*>(kStandardResource));
    windowClass.background = kWindowBackground;
    windowClass.className = texts::kCWindowClassName.c_str();
    std::memcpy(out, &windowClass, sizeof(windowClass));
    return out;
}

// Purpose: a plain window's message handling: Windows' default.
std::uint32_t __fastcall Win32_CWindow_WindowProc(void* /*self*/, void* /*edx*/, void* window, std::uint32_t message,
                                                  std::uint32_t wParam, std::uint32_t lParam) {
    return g_importDefWindowProcA.get()(window, message, wParam, lParam);
}

// Purpose: the window procedure of every framework window: finds the C++
// object of the window (attaching the one being created on the first
// message) and passes the message to its WindowProc.
std::uint32_t __stdcall Win32_CWindow_StaticWindowProc(void* window, std::uint32_t message, std::uint32_t wParam,
                                                       std::uint32_t lParam) {
    auto* object = reinterpret_cast<WindowObject*>(
        static_cast<std::uintptr_t>(g_importGetWindowLongA.get()(window, g_windowObjectOffset)));
    if (object == nullptr) {
        object = static_cast<WindowObject*>(g_windowBeingCreated.get());
        g_importSetWindowLongA.get()(window, g_windowObjectOffset, static_cast<std::int32_t>(Pointer(object)));
        object->handle = window;
        g_windowBeingCreated = nullptr;
    }
    return Slot<Arg4Fn>(object, kSlotWindowProc)(object, nullptr, Pointer(window), message, wParam, lParam);
}

// Purpose: WM_DESTROY of the main window: ends the message loop.
std::uint32_t __fastcall Win32_CMainWindow_OnDestroy(void* /*self*/, void* /*edx*/, void* /*window*/) {
    g_importPostQuitMessage.get()(0);
    return 0;  // EAX is PostQuitMessage's leftover; callers ignore it
}

// Purpose: the main window's message handling: WM_DESTROY goes to
// OnDestroy, the rest to Windows' default.
std::uint32_t __fastcall Win32_CMainWindow_WindowProc(void* self, void* /*edx*/, void* window, std::uint32_t message,
                                                      std::uint32_t wParam, std::uint32_t lParam) {
    if (message == kWmDestroy) {
        Slot<Arg1Fn>(self, kSlotOnDestroy)(self, nullptr, Pointer(window));
        return 0;
    }
    return S3RE_CALL(kWindowWindowProc, Win32_CWindow_WindowProc)(self, nullptr, window, message,
                                                                                   wParam, lParam);
}

// Purpose: WM_ACTIVATEAPP: tells the application whether the game is now in
// the foreground.
std::uint32_t __fastcall DirectX_CDirectXMainWindow_OnActivateApp(void* /*self*/, void* /*edx*/, void* /*window*/,
                                                                  std::uint32_t active, std::uint32_t /*threadId*/) {
    void* const app = S3RE_CALL(kGetApplication, DirectX_GetApplication)();
    // (the pushed dword: `active`'s upper bytes, the bool in the low byte)
    const std::uint32_t flag = (active & 0xFFFFFF00u) | (active != 0 ? 1u : 0u);
    return Slot<Arg1Fn>(app, kAppSlotSetActive)(app, nullptr, flag);
}

// Purpose: the DirectX main window's message handling: WM_ACTIVATEAPP goes
// to OnActivateApp, the rest to the main window's handling.
std::uint32_t __fastcall DirectX_CDirectXMainWindow_WindowProc(void* self, void* /*edx*/, void* window,
                                                               std::uint32_t message, std::uint32_t wParam,
                                                               std::uint32_t lParam) {
    if (message == kWmActivateApp) {
        Slot<Arg3Fn>(self, kSlotOnActivateApp)(self, nullptr, Pointer(window), wParam, lParam);
        return 0;
    }
    return S3RE_CALL(kMainWindowWindowProc, Win32_CMainWindow_WindowProc)(self, nullptr, window,
                                                                                           message, wParam, lParam);
}

// Purpose: creates the game's window: a topmost popup covering the screen.
std::uint32_t __fastcall DirectX_CGameMainWindow_Create(void* self, void* /*edx*/, const msvc6::String* title) {
    CreateStruct cs{};
    cs.exStyle = kExTopmost;
    cs.name = TitleText(title);
    cs.style = kFullScreenPopup;
    cs.cx = g_importGetSystemMetrics.get()(kScreenWidth);
    cs.cy = g_importGetSystemMetrics.get()(kScreenHeight);
    return CallCreateEx(self, &cs);
}

// Purpose: the game window's message handling: paint, close, erase
// background, cursor and system commands go to the window's handlers, the
// rest to the DirectX main window's handling.
std::uint32_t __fastcall DirectX_CGameMainWindow_WindowProc(void* self, void* /*edx*/, void* window,
                                                            std::uint32_t message, std::uint32_t wParam,
                                                            std::uint32_t lParam) {
    const std::uint32_t hwnd = Pointer(window);
    switch (message) {
        case kWmPaint:
            Slot<Arg1Fn>(self, kSlotOnPaint)(self, nullptr, hwnd);
            return 0;
        case kWmClose:
            Slot<Arg1Fn>(self, kSlotOnClose)(self, nullptr, hwnd);
            return 0;
        case kWmEraseBackground:
            return Slot<Arg2Fn>(self, kSlotOnEraseBackground)(self, nullptr, hwnd, wParam);
        case kWmSetCursor:
            return Slot<Arg4Fn>(self, kSlotOnSetCursor)(self, nullptr, hwnd, wParam, lParam & 0xFFFF, lParam >> 16);
        case kWmSysCommand: {
            const auto x = static_cast<std::int16_t>(lParam & 0xFFFF);
            const auto y = static_cast<std::int16_t>(lParam >> 16);
            Slot<Arg4Fn>(self, kSlotOnSysCommand)(self, nullptr, hwnd, wParam, static_cast<std::uint32_t>(x),
                                                  static_cast<std::uint32_t>(y));
            return 0;
        }
        default:
            return S3RE_CALL(kDirectXWindowProc, DirectX_CDirectXMainWindow_WindowProc)(
                self, nullptr, window, message, wParam, lParam);
    }
}

// Purpose: destructor of the window base class.
void __fastcall Win32_CWindowBase_Destructor(s3re::game::framework::CWindowBase* self, void* /*edx*/) {
    self->vtable = vtables::kCWindowBase;
    reinterpret_cast<framework::CObject*>(self)->Destroy();
}

// Purpose: destructor of a framework window.
void __fastcall Win32_CWindow_Destructor(s3re::game::framework::CWindowBase* self, void* /*edx*/) {
    self->vtable = vtables::kCWindow;
    return self->Destructor();
}

// Purpose: destructor of the game's window (forgets the main window).
void __fastcall DirectX_CGameMainWindow_Destructor(void* self, void* /*edx*/) {
    *static_cast<std::uint32_t*>(self) = vtables::kCGameMainWindow;
    g_gameMainWindow = nullptr;
    S3RE_CALL_AS(kWindowDestroy, Win32_CWindow_Destructor, ThisFn)(self, nullptr);
}

#if S3RE_WITH_TESTS
// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// The window object gets a fake vtable whose slots log their calls
// (slot, `this`, arguments) and return values from the case's Rng; the
// imports these members call (DefWindowProcA, RegisterClassA with the
// WNDCLASSA by contents, CreateWindowExA, LoadIconA, LoadCursorA,
// GetSystemMetrics, PostQuitMessage, GetWindowLongA, SetWindowLongA) are
// patched with fakes that log the same way; g_app points at a fake
// application (hInstance at +8, a fake slot 2). The original and ours run
// on identical objects and globals from identical Rng states; compared: EAX
// (not for OnDestroy and the destructors, whose callers ignore it), the
// logs, the object, the out buffer and the globals 0x7e9170, 0x7e9174 and
// 0x7e8be8.

namespace {

struct Fakes {
    std::vector<std::uint32_t> log;
    test::Rng rng{1};
    WindowClass slotClass{};  // what the fake slot 2 returns (by pointer)
};
Fakes* g_fakes = nullptr;

std::uint32_t Answer() { return g_fakes->rng.Next32(); }

void Log(std::uint32_t id, std::initializer_list<std::uint32_t> values) {
    g_fakes->log.push_back(id);
    g_fakes->log.insert(g_fakes->log.end(), values);
}

constexpr std::uint32_t kLogSlot = 0x100;  // + slot number
constexpr std::uint32_t kLogImport = 0x200;  // + import number

template <std::uint32_t N>
std::uint32_t __fastcall FakeSlot1(void* self, void*, std::uint32_t a) {
    if constexpr (N == kSlotGetWindowClass) {
        Log(kLogSlot + N, {Pointer(self), a != 0});  // a stack buffer (its address differs)
        return Pointer(&g_fakes->slotClass);
    }
    Log(kLogSlot + N, {Pointer(self), a});
    return Answer();
}
template <std::uint32_t N>
std::uint32_t __fastcall FakeSlot2(void* self, void*, std::uint32_t a, std::uint32_t b) {
    Log(kLogSlot + N, {Pointer(self), a, b});
    return Answer();
}
template <std::uint32_t N>
std::uint32_t __fastcall FakeSlot3(void* self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c) {
    Log(kLogSlot + N, {Pointer(self), a, b, c});
    return Answer();
}
template <std::uint32_t N>
std::uint32_t __fastcall FakeSlot4(void* self, void*, std::uint32_t a, std::uint32_t b, std::uint32_t c,
                                   std::uint32_t d) {
    Log(kLogSlot + N, {Pointer(self), a, b, c, d});
    return Answer();
}
std::uint32_t __fastcall FakeAppSetActive(void* self, void*, std::uint32_t a) {
    Log(kLogSlot + 0x40, {Pointer(self), a});
    return Answer();
}

void* const kFakeWindowVtable[] = {
    nullptr,
    nullptr,
    reinterpret_cast<void*>(&FakeSlot1<kSlotGetWindowClass>),
    reinterpret_cast<void*>(&FakeSlot4<kSlotWindowProc>),
    reinterpret_cast<void*>(&FakeSlot1<kSlotOnDestroy>),
    reinterpret_cast<void*>(&FakeSlot3<kSlotOnActivateApp>),
    reinterpret_cast<void*>(&FakeSlot1<kSlotOnClose>),
    reinterpret_cast<void*>(&FakeSlot2<kSlotOnEraseBackground>),
    reinterpret_cast<void*>(&FakeSlot1<kSlotOnPaint>),
    reinterpret_cast<void*>(&FakeSlot4<kSlotOnSetCursor>),
    reinterpret_cast<void*>(&FakeSlot4<kSlotOnSysCommand>),
};
void* const kFakeAppVtable[] = {nullptr, nullptr, reinterpret_cast<void*>(&FakeAppSetActive)};

std::uint32_t TextHash(const char* text) {
    if (text == nullptr) {
        return 0xFFFFFFFFu;
    }
    std::uint32_t h = 2166136261u;
    for (; *text != 0; ++text) {
        h = (h ^ static_cast<std::uint8_t>(*text)) * 16777619u;
    }
    return h;
}

std::uint32_t __stdcall FakeDefWindowProc(void* w, std::uint32_t m, std::uint32_t a, std::uint32_t b) {
    Log(kLogImport + 1, {Pointer(w), m, a, b});
    return Answer();
}
std::uint16_t __stdcall FakeRegisterClass(const WindowClass* wc) {
    const auto* c = wc;
    Log(kLogImport + 2, {c->style, static_cast<std::uint32_t>(c->procedure), static_cast<std::uint32_t>(c->classExtra),
                         static_cast<std::uint32_t>(c->windowExtra), Pointer(c->instance), Pointer(c->icon),
                         Pointer(c->cursor), static_cast<std::uint32_t>(c->background), Pointer(c->menuName),
                         TextHash(c->className)});
    return static_cast<std::uint16_t>(Answer());
}
void* __stdcall FakeCreateWindowEx(std::uint32_t exStyle, const char* className, const char* title,
                                   std::uint32_t style, std::int32_t x, std::int32_t y, std::int32_t w, std::int32_t h,
                                   void* parent, void* menu, void* instance, void* param) {
    Log(kLogImport + 3, {exStyle, TextHash(className), TextHash(title), style, static_cast<std::uint32_t>(x),
                         static_cast<std::uint32_t>(y), static_cast<std::uint32_t>(w), static_cast<std::uint32_t>(h),
                         Pointer(parent), Pointer(menu), Pointer(instance), Pointer(param)});
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(Answer()));
}
void* __stdcall FakeLoadIcon(void* instance, std::uintptr_t name) {
    Log(kLogImport + 4, {Pointer(instance), static_cast<std::uint32_t>(name)});
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(Answer()));
}
void* __stdcall FakeLoadCursor(void* instance, std::uintptr_t name) {
    Log(kLogImport + 5, {Pointer(instance), static_cast<std::uint32_t>(name)});
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(Answer()));
}
std::int32_t __stdcall FakeGetSystemMetrics(std::int32_t index) {
    Log(kLogImport + 6, {static_cast<std::uint32_t>(index)});
    return static_cast<std::int32_t>(Answer());
}
void __stdcall FakePostQuitMessage(std::int32_t code) {
    Log(kLogImport + 7, {static_cast<std::uint32_t>(code)});
}
std::int32_t __stdcall FakeGetWindowLong(void* w, std::int32_t index) {
    Log(kLogImport + 8, {Pointer(w), static_cast<std::uint32_t>(index)});
    return 0;  // set by the case (see Case::attached)
}
std::int32_t __stdcall FakeSetWindowLong(void* w, std::int32_t index, std::int32_t value) {
    Log(kLogImport + 9, {Pointer(w), static_cast<std::uint32_t>(index), static_cast<std::uint32_t>(value)});
    return static_cast<std::int32_t>(Answer());
}

// GetWindowLongA's answer: the attached object (or none).
std::int32_t g_attachedObject = 0;
std::int32_t __stdcall FakeGetWindowLongAttached(void* w, std::int32_t index) {
    FakeGetWindowLong(w, index);
    return g_attachedObject;
}

struct ImportSlot {
    std::uintptr_t address;
    const void* fake;
};
const ImportSlot kImports[] = {
    {g_importDefWindowProcA.address(), reinterpret_cast<const void*>(&FakeDefWindowProc)},
    {g_importRegisterClassA.address(), reinterpret_cast<const void*>(&FakeRegisterClass)},
    {g_importCreateWindowExA.address(), reinterpret_cast<const void*>(&FakeCreateWindowEx)},
    {g_importLoadIconA.address(), reinterpret_cast<const void*>(&FakeLoadIcon)},
    {g_importLoadCursorA.address(), reinterpret_cast<const void*>(&FakeLoadCursor)},
    {g_importGetSystemMetrics.address(), reinterpret_cast<const void*>(&FakeGetSystemMetrics)},
    {g_importPostQuitMessage.address(), reinterpret_cast<const void*>(&FakePostQuitMessage)},
    {g_importGetWindowLongA.address(), reinterpret_cast<const void*>(&FakeGetWindowLongAttached)},
    {g_importSetWindowLongA.address(), reinterpret_cast<const void*>(&FakeSetWindowLong)},
};

struct InstalledFakes {
    explicit InstalledFakes(Fakes* fakes) {
        g_fakes = fakes;
        for (const ImportSlot& slot : kImports) {
            test::PatchBytes(slot.address, &slot.fake, sizeof(slot.fake));
        }
    }
    ~InstalledFakes() {
        for (const ImportSlot& slot : kImports) {
            test::UnpatchBytes(slot.address);
        }
        g_fakes = nullptr;
    }
};

struct Functions {
    WindowCreateFn windowCreate;
    WindowCreateExFn createEx;
    WindowClassFn getWindowClass;
    WindowProcFn windowProc;
    StaticWindowProcFn staticWindowProc;
    WindowHandlerFn onDestroy;
    WindowProcFn mainWindowProc;
    ActivateAppFn onActivateApp;
    WindowProcFn directXWindowProc;
    WindowCreateFn gameCreate;
    WindowProcFn gameWindowProc;
    WindowDestroyFn windowBaseDestroy;
    WindowDestroyFn windowDestroy;
    WindowDestroyFn gameDestroy;
};

Functions Originals() {
    return {Original_Win32_CWindow_Create,
            Original_Win32_CWindow_CreateEx,
            Original_Win32_CWindow_GetWindowClass,
            Original_Win32_CWindow_WindowProc,
            Original_Win32_CWindow_StaticWindowProc,
            Original_Win32_CMainWindow_OnDestroy,
            Original_Win32_CMainWindow_WindowProc,
            Original_DirectX_CDirectXMainWindow_OnActivateApp,
            Original_DirectX_CDirectXMainWindow_WindowProc,
            Original_DirectX_CGameMainWindow_Create,
            Original_DirectX_CGameMainWindow_WindowProc,
            test::AnyFunction(Original_Win32_CWindowBase_Destructor),
            test::AnyFunction(Original_Win32_CWindow_Destructor),
            test::AnyFunction(Original_DirectX_CGameMainWindow_Destructor)};
}

Functions Ours() {
    return {&Win32_CWindow_Create,
            &Win32_CWindow_CreateEx,
            &Win32_CWindow_GetWindowClass,
            &Win32_CWindow_WindowProc,
            &Win32_CWindow_StaticWindowProc,
            &Win32_CMainWindow_OnDestroy,
            &Win32_CMainWindow_WindowProc,
            &DirectX_CDirectXMainWindow_OnActivateApp,
            &DirectX_CDirectXMainWindow_WindowProc,
            &DirectX_CGameMainWindow_Create,
            &DirectX_CGameMainWindow_WindowProc,
            test::AnyFunction(&Win32_CWindowBase_Destructor),
            test::AnyFunction(&Win32_CWindow_Destructor),
            test::AnyFunction(&DirectX_CGameMainWindow_Destructor)};
}

constexpr std::uint32_t kOpCount = 14;

std::uint32_t RandomMessage(test::Rng& rng) {
    static constexpr std::uint32_t kMessages[] = {kWmDestroy, kWmPaint, kWmClose, kWmEraseBackground, kWmActivateApp,
                                                  kWmSetCursor, kWmSysCommand, 0, 1, 0xe, 0x13, 0x15, 0x1b, 0x1d,
                                                  0x1f, 0x21, 0x111, 0x113, 0x200};
    return rng.Chance(1, 8) ? rng.Next32() : kMessages[rng.Below(sizeof(kMessages) / 4)];
}

struct Outcome {
    std::uint32_t eax;
    std::vector<std::uint32_t> log;
    std::uint8_t object[16];
    std::uint8_t out[sizeof(WindowClass) + 8];
    std::int32_t objectOffset;
    void* beingCreated;
    void* mainWindow;
};

struct CaseInput {
    std::uint32_t op;
    std::uint64_t answers;
    std::uint32_t args[4];
    char title[24];
    bool titleNone;
    WindowClass slotClass;
    std::int32_t objectOffset;
    bool attached;
    bool appNull;
    std::uint8_t objectBytes[16];
};

Outcome RunCase(const Functions& f, const CaseInput& in) {
    Outcome out{};
    Fakes fakes;
    fakes.rng = test::Rng(in.answers);
    fakes.slotClass = in.slotClass;
    alignas(4) std::uint8_t object[16];
    std::memcpy(object, in.objectBytes, sizeof(object));
    *reinterpret_cast<void* const**>(object) = kFakeWindowVtable;
    struct {
        void* const* vtable;
        std::uint32_t unk04;
        void* instance;
    } app{kFakeAppVtable, 0x11223344, reinterpret_cast<void*>(static_cast<std::uintptr_t>(in.args[3] | 1))};
    std::uint8_t* const savedApp = g_app.get();
    const std::int32_t savedOffset = g_windowObjectOffset;
    void* const savedCreated = g_windowBeingCreated.get();
    void* const savedMain = g_gameMainWindow.get();
    g_app = reinterpret_cast<std::uint8_t*>(&app);
    g_windowObjectOffset = in.objectOffset;
    g_windowBeingCreated = object;
    g_gameMainWindow = reinterpret_cast<std::uint8_t*>(object);
    g_attachedObject = in.attached ? static_cast<std::int32_t>(Pointer(object)) : 0;
    msvc6::String title{};
    char titleText[sizeof(in.title)];
    std::memcpy(titleText, in.title, sizeof(titleText));
    if (!in.titleNone) {
        title.ptr = titleText;
        title.len = static_cast<std::uint32_t>(std::strlen(titleText));
        title.res = title.len;
    }
    CreateStruct cs{};
    std::memcpy(&cs, in.objectBytes, sizeof(in.objectBytes));  // random fields
    cs.style = in.args[1];
    cs.name = in.titleNone ? nullptr : titleText;
    std::memset(out.out, 0xcc, sizeof(out.out));
    void* const window = reinterpret_cast<void*>(static_cast<std::uintptr_t>(in.args[0]));
    {
        InstalledFakes installed(&fakes);
        switch (in.op) {
            case 0: out.eax = f.windowCreate(reinterpret_cast<CSiedlerMainWindowFields*>(object), nullptr, &title); break;
            case 1: out.eax = f.createEx(reinterpret_cast<CSiedlerMainWindowFields*>(object), nullptr, &cs); break;
            case 2: out.eax = Pointer(f.getWindowClass(reinterpret_cast<CSiedlerMainWindowFields*>(object), nullptr, out.out + 4)) - Pointer(out.out); break;
            case 3: out.eax = f.windowProc(reinterpret_cast<CSiedlerMainWindowFields*>(object), nullptr, window, in.args[1], in.args[2], in.args[3]); break;
            case 4: out.eax = f.staticWindowProc(window, in.args[1], in.args[2], in.args[3]); break;
            case 5: f.onDestroy(reinterpret_cast<CSiedlerMainWindowFields*>(object), nullptr, window); break;
            case 6: out.eax = f.mainWindowProc(reinterpret_cast<CSiedlerMainWindowFields*>(object), nullptr, window, in.args[1], in.args[2], in.args[3]); break;
            case 7: out.eax = f.onActivateApp(reinterpret_cast<CSiedlerMainWindowFields*>(object), nullptr, window, in.args[1], in.args[2]); break;
            case 8: out.eax = f.directXWindowProc(reinterpret_cast<CSiedlerMainWindowFields*>(object), nullptr, window, in.args[1], in.args[2], in.args[3]); break;
            case 9: out.eax = f.gameCreate(reinterpret_cast<CSiedlerMainWindowFields*>(object), nullptr, &title); break;
            case 10: out.eax = f.gameWindowProc(reinterpret_cast<CSiedlerMainWindowFields*>(object), nullptr, window, in.args[1], in.args[2], in.args[3]); break;
            case 11: f.windowBaseDestroy(reinterpret_cast<CSiedlerMainWindowFields*>(object), nullptr); break;
            case 12: f.windowDestroy(reinterpret_cast<CSiedlerMainWindowFields*>(object), nullptr); break;
            default: f.gameDestroy(reinterpret_cast<CSiedlerMainWindowFields*>(object), nullptr); break;
        }
    }
    out.log = fakes.log;
    // Pointers to the case's own object as offsets (the two runs use the
    // same stack slot, but normalize anyway).
    for (std::uint32_t& value : out.log) {
        if (value == Pointer(object)) {
            value = 0x0B1EC700u;
        } else if (value == Pointer(&app)) {
            value = 0x0A990000u;
        }
    }
    std::memcpy(out.object, object, sizeof(object));
    out.objectOffset = g_windowObjectOffset;
    out.beingCreated = g_windowBeingCreated.get() == object ? reinterpret_cast<void*>(1) : g_windowBeingCreated.get();
    out.mainWindow = g_gameMainWindow.get() == reinterpret_cast<std::uint8_t*>(object)
                         ? reinterpret_cast<void*>(1)
                         : g_gameMainWindow.get();
    g_app = savedApp;
    g_windowObjectOffset = savedOffset;
    g_windowBeingCreated = savedCreated;
    g_gameMainWindow = reinterpret_cast<std::uint8_t*>(savedMain);
    return out;
}

bool CompareOnce(test::Context& ctx, const Functions& ours, int index) {
    test::Rng& rng = ctx.rng();
    CaseInput in{};
    in.op = rng.Below(kOpCount);
    in.answers = rng.Next64();
    in.args[0] = rng.Next32();
    in.args[1] = RandomMessage(rng);
    in.args[2] = rng.Chance(1, 3) ? rng.Below(3) : rng.Next32();
    in.args[3] = rng.Next32();
    in.titleNone = rng.Chance(1, 6);
    const std::uint32_t titleLength = rng.Below(sizeof(in.title) - 1);
    for (std::uint32_t k = 0; k < titleLength; ++k) {
        in.title[k] = static_cast<char>(1 + rng.Below(255));
    }
    rng.Fill(&in.slotClass, sizeof(in.slotClass));
    in.slotClass.className = rng.Chance(1, 4) ? nullptr : texts::kCWindowClassName.c_str();
    in.slotClass.menuName = nullptr;
    in.objectOffset = rng.Chance(1, 2) ? static_cast<std::int32_t>(rng.Below(64)) : static_cast<std::int32_t>(rng.Next32());
    in.attached = rng.Chance(1, 2);
    rng.Fill(in.objectBytes, sizeof(in.objectBytes));
    const Outcome a = RunCase(Originals(), in);
    const Outcome b = RunCase(ours, in);
    bool same = true;
    const bool eaxIgnored = in.op == 5 || in.op >= 11;
    if (!eaxIgnored) {
        same &= S3RE_EXPECT_EQ(a.eax, b.eax);
    }
    same &= S3RE_EXPECT(a.log == b.log);
    same &= S3RE_EXPECT_MEM_EQ(a.object, b.object, sizeof(a.object));
    same &= S3RE_EXPECT_MEM_EQ(a.out, b.out, sizeof(a.out));
    same &= S3RE_EXPECT_EQ(a.objectOffset, b.objectOffset);
    same &= S3RE_EXPECT(a.beingCreated == b.beingCreated);
    same &= S3RE_EXPECT(a.mainWindow == b.mainWindow);
    if (!same) {
        for (std::size_t k = 0; k < a.log.size() || k < b.log.size(); ++k) {
            ctx.Fail(__FILE__, __LINE__, "  log[%u] 0x%x 0x%x", static_cast<unsigned>(k),
                     k < a.log.size() ? a.log[k] : 0xdeadu, k < b.log.size() ? b.log[k] : 0xdeadu);
        }
        ctx.Fail(__FILE__, __LINE__, "  case %d, op %u, message 0x%x", index, in.op, in.args[1]);
    }
    return same;
}

void Compare(test::Context& ctx, const Functions& ours, int cases) {
    for (int i = 0; i < cases; ++i) {
        if (!CompareOnce(ctx, ours, i)) {
            return;
        }
    }
}

std::uint32_t __fastcall WrongGameWindowProc(void* self, void* edx, void* window, std::uint32_t message,
                                             std::uint32_t wParam, std::uint32_t lParam) {
    if (message == kWmSysCommand) {  // wrong: the coordinates zero-extended
        Slot<Arg4Fn>(self, kSlotOnSysCommand)(self, nullptr, Pointer(window), wParam, lParam & 0xFFFF, lParam >> 16);
        return 0;
    }
    return DirectX_CGameMainWindow_WindowProc(self, edx, window, message, wParam, lParam);
}

std::uint32_t __fastcall WrongActivateApp(void* self, void* edx, void* window, std::uint32_t active,
                                          std::uint32_t threadId) {
    return DirectX_CDirectXMainWindow_OnActivateApp(self, edx, window, active != 0 ? 1 : 0, threadId);  // wrong
}

}  // namespace

S3RE_TEST(Win32Windows_MatchOriginal) {
    Compare(ctx, Ours(), 20000);
}

S3RE_TEST(Win32Windows_ComparisonDetectsWrongImplementation) {
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Functions wrong = Ours();
        wrong.gameWindowProc = &WrongGameWindowProc;
        Compare(probe, wrong, 3000);
        S3RE_EXPECT(probe.failures() > 0);
    }
    {
        test::Context probe(ctx.name(), 1, /*quiet=*/true);
        Functions wrong = Ours();
        wrong.onActivateApp = &WrongActivateApp;
        Compare(probe, wrong, 3000);
        S3RE_EXPECT(probe.failures() > 0);
    }
}
#endif  // S3RE_WITH_TESTS

}  // namespace s3re::game
