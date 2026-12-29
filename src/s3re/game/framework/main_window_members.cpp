// CSiedlerMainWindow's constructor, destructor and window creation
// (Dirk\mainwindow.cpp; lobbydialogs-r15; layout: main_window_layout.h).
//
// Constructor (0x0045aca0): thiscall (console thread, console queue) ret 8.
//   DirectX::CGameMainWindow::CGameMainWindow 0x5b5cf0, then the fields:
//   +8 / +0xc the arguments, +0x10 0, +0x14 0, +0x18 0x90c80000 (the window
//   style), +0x1c 0, +0x20 0, +0x24 0, +0x25 1, +0x28 0x73, +0x2c 0, +0x30
//   0, +0x3c 0, +0x40 0, +0x44 0 (bytes where the layout has bytes); the
//   cursor cache at +0x48 (WCSkipNonTempBase(3, 8, 0) 0x60b9f0, then vtable
//   0x6572b8 WCValSkipListDict<int, HICON>); vtable 0x657238. EAX = this.
// Destructor (0x0045ad60): the cache's vtable 0x6572d4 (WCSkipListBase),
//   clear 0x60bd80 (the library's empty error hook before it is left out),
//   vtable 0x655438 (WCExcept), then ~CGameMainWindow 0x5b5d30 (its EAX).
// Create (0x0045ade0; slot 1): thiscall (const string* title) ret 4.
//   Win32::CWindow::CreateEx 0x60ff00 with a CREATESTRUCT on the stack:
//   lpCreateParams, hMenu, hwndParent, x, y 0; cx, cy the screen
//   (GetSystemMetrics 0 and 1); style +0x18; the title's characters (or
//   ""); dwExStyle WS_EX_TOPMOST. hInstance and lpszClass are left to
//   CreateEx (uninitialized here). With -demo (g_optionDemo) the system
//   cursor is hidden (ShowCursor(0)). EAX: CreateEx's with AL replaced
//   by the -demo flag, or ShowCursor's.
// GetWindowClass (0x0045aeb0; slot 2): thiscall (WNDCLASS* result) ret 4.
//   +0x2c = LoadCursorA(0, IDC_ARROW), VERIFY("hCursor != NULL", line 118:
//   the location built through _Tidy + assign, its allocator byte the low
//   byte of `result`); then the base class's (Win32::CWindow::GetWindowClass
//   0x60ffa0) into a local copy: style | CS_DBLCLKS, class name "Siedler3
//   Window Class", the brush GetStockObject(NULL_BRUSH), the cursor +0x2c,
//   the icon LoadIconA(the application's instance, 142); copied to
//   *result. EAX = result.

#include "game/framework/exception_strings.h"
#include "game/framework/main_window_layout.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/allocator_byte.h"
#include "msvc6/string.h"
#include "system/drawing.h"
#include "system/program.h"
#include "system/windowing.h"
#include "game/call.h"
#include "msvc6/virtual_class.h"
#include "watcom/skip_list.h"
#include "watcom/dictionary_lifetime.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

// Our replacements called here (S3RE_CALL, game/call.h).
namespace s3re::watcom {
}  // namespace s3re::watcom

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall CColumn_SetTooltipTextId(ListColumn* self, void*, std::uint32_t textId);  // ui/ui_dialog_setters.cpp
SystemWindow* __fastcall Win32_CWindow_CreateEx(s3re::game::framework::CWindow* self, void* /*edx*/,
                                                const void* createStruct);                // framework/win32_windows.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp

namespace {

using msvc6::String;
using Self = CSiedlerMainWindow;

constexpr std::uint32_t kSkipListClear = 0x0060bd80;      // WCSkipNonTempBase::clear
constexpr std::uint32_t kCreateEx = 0x0060ff00;           // Win32::CWindow::CreateEx
constexpr std::uint32_t kBaseWindowClass = 0x0060ffa0;    // Win32::CWindow::GetWindowClass
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;

constexpr std::uint32_t kCacheProbability = 3;  // the skip list's (3, 8, 0)
constexpr std::uint32_t kCacheMaxLevel = 8;
constexpr std::uint32_t kDefaultStyle = 0x90c80000u;  // WS_POPUP | WS_VISIBLE | WS_CAPTION | WS_SYSMENU
constexpr std::uint32_t kDefaultCursorId = 0x73;
constexpr std::uint32_t kArrowCursor = 0x7f00;  // IDC_ARROW
constexpr std::uint32_t kLineWindowClassCursor = 118;
constexpr std::uint32_t kIconId = 142;
constexpr std::int32_t kNullBrush = 5;     // NULL_BRUSH
constexpr std::uint32_t kStyleDoubleClicks = 8;  // CS_DBLCLKS
constexpr std::uint32_t kExStyleTopmost = 8;     // WS_EX_TOPMOST

}  // namespace

// Purpose: Constructs the game's main window object (before the window
// itself exists).
Self* __fastcall CSiedlerMainWindow_Construct(Self* self, void*, s3re::game::CConsoleThread* consoleThread,
                                              s3re::game::MessageQueue* consoleQueue) {
    return ::new (self) Self(consoleThread, consoleQueue);
}

CSiedlerMainWindow::CSiedlerMainWindow(CConsoleThread* consoleThread, MessageQueue* consoleQueue) {
    S3RE_ORIGINAL_VTABLE(this, kCSiedlerMainWindow);
    console_thread = consoleThread;
    console_queue = consoleQueue;
    mouse = nullptr;
    modifiers = 0;
    unk18 = kDefaultStyle;
    active = 0;
    mouse_mode = 0;
    close_pending = 0;
    signal_queue = 1;
    unk28 = kDefaultCursorId;
    cursor = nullptr;
    unk30 = 0;
    lead_byte_waits = 0;
    mouse_surface = 0;
    cursor_hidden = 0;
    watcom::ConstructDictionaryOf<int, SystemIcon*>(&cursor_cache, kCacheProbability, kCacheMaxLevel);
}

// Purpose: Gives the window the DirectInput mouse, which it acquires while
// the game is active.
void __fastcall CSiedlerMainWindow_SetMouse(CSiedlerMainWindow* self, void*, framework::CDIMouse* mouse) {
    self->mouse = mouse;
}
S3RE_FOLDED(0x004276a0, CColumn_SetTooltipTextId, CSiedlerMainWindow_SetMouse);

// Purpose: Destroys the main window object: its cursor cache, then the
// base window.
void __fastcall CSiedlerMainWindow_Destroy(Self* self, void*) {
    self->CSiedlerMainWindow::~CSiedlerMainWindow();
}

CSiedlerMainWindow::~CSiedlerMainWindow() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCSiedlerMainWindow);
    watcom::DestroyDictionaryOf<int, SystemIcon*>(&cursor_cache);
}

// Purpose: Creates the game's window: a topmost popup over the whole
// screen with the given title.
void __fastcall CSiedlerMainWindow_Create(CSiedlerMainWindow* self, void*, const String* title) {
    WindowCreation create;  // program, class_name: left to CreateEx (uninitialized in the original)
    create.extended_style = kExStyleTopmost;
    create.title = msvc6::detail::CStr(title);  // "" (0x6553a0) without a buffer
    create.style = self->unk18;
    create.x = 0;
    create.y = 0;
    create.width = SystemMeasure(kScreenWidthMetric);
    create.height = SystemMeasure(kScreenHeightMetric);
    create.parent = nullptr;
    create.menu = nullptr;
    create.parameter = nullptr;
    S3RE_CALL(kCreateEx, Win32_CWindow_CreateEx)(self, nullptr, &create);
    if (g_optionDemo.get() != 0) {
        CountPointerShown(0);
    }
}

// Purpose: Describes the game's window class (double clicks, no
// background brush, the arrow cursor, the game's icon).
WindowClass* __fastcall CSiedlerMainWindow_GetWindowClass(CSiedlerMainWindow* self, void*, WindowClass* result) {
    self->cursor = LoadPointerPicture(nullptr, ResourceName(kArrowCursor));
    if (self->cursor == nullptr) {
        String location;
        framework::MakeEmpty(&location, msvc6::AllocatorByteFrom(result));
        framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(),
                                        msvc6::AllocatorByteFrom(result));
        const std::uint32_t error = LastSystemError();
        framework::DestroyedOnUnwind(&location, [&] {  // (the location's EH state, b2-part4)
            S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(
                texts::kVerifyCursorNotNull.c_str(), texts::kMainWindowFile.c_str(), kLineWindowClassCursor, error,
                &location);
        });
    }
    WindowClass windowClass;
    const auto* base =
        self->CWindow::GetWindowClass(&windowClass);
    std::memcpy(&windowClass, base, sizeof(windowClass));
    windowClass.name = texts::kWindowClassName.c_str();
    windowClass.style |= kStyleDoubleClicks;
    windowClass.background = SystemDrawingObject(kNullBrush);
    windowClass.cursor = self->cursor;
    windowClass.icon = LoadIconPicture(g_app.get()->instance, kIconId);
    std::memcpy(result, &windowClass, sizeof(windowClass));
    return result;
}

using ConstructFn = decltype(&CSiedlerMainWindow_Construct);
S3RE_HOOK(0x0045aca0, CSiedlerMainWindow_Construct, ConstructFn, Original_CSiedlerMainWindow_Construct,
          CSiedlerMainWindow_Construct);
S3RE_HOOK(0x0045ad60, CSiedlerMainWindow_Destroy, decltype(&CSiedlerMainWindow_Destroy), Original_CSiedlerMainWindow_Destroy,
          CSiedlerMainWindow_Destroy);
using CreateFn = decltype(&CSiedlerMainWindow_Create);
S3RE_HOOK(0x0045ade0, CSiedlerMainWindow_Create, CreateFn, Original_CSiedlerMainWindow_Create,
          CSiedlerMainWindow_Create);
using WindowClassFn = decltype(&CSiedlerMainWindow_GetWindowClass);
S3RE_HOOK(0x0045aeb0, CSiedlerMainWindow_GetWindowClass, WindowClassFn, Original_CSiedlerMainWindow_GetWindowClass,
          CSiedlerMainWindow_GetWindowClass);

}  // namespace s3re::game
