// The main window's constructor and the creation of the window itself.

#include "game/framework/main_window_members.h"
#include "game/framework/win32_throwers.h"
#include "game/strings.h"
#include "game/framework/main_window_layout.h"
#include "game/framework/thread_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "system/drawing.h"
#include "system/program.h"
#include "system/windowing.h"
#include "game/call.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace s3re::game {

namespace {

using Self = CSiedlerMainWindow;

constexpr std::uint32_t kDefaultStyle = 0x90c80000u;  // WS_POPUP | WS_VISIBLE | WS_CAPTION | WS_SYSMENU
constexpr std::uint32_t kDefaultCursorId = 0x73;
constexpr std::uint32_t kArrowCursor = 0x7f00;  // IDC_ARROW
constexpr std::uint32_t kLineWindowClassCursor = 118;
constexpr std::uint32_t kIconId = 142;
constexpr std::int32_t kNullBrush = 5;           // NULL_BRUSH
constexpr std::uint32_t kStyleDoubleClicks = 8;  // CS_DBLCLKS
constexpr std::uint32_t kExStyleTopmost = 8;     // WS_EX_TOPMOST

}  // namespace

// Constructs the game's main window object (before the window itself exists).
CSiedlerMainWindow::CSiedlerMainWindow(CConsoleThread* consoleThread, MessageQueue* consoleQueue) {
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
    mouse_surface = nullptr;
    cursor_hidden = 0;
}

// Gives the window the DirectInput mouse, which it acquires while the game is active.
void CSiedlerMainWindow_SetMouse(CSiedlerMainWindow* self, framework::CDIMouse* mouse) { self->mouse = mouse; }

CSiedlerMainWindow::~CSiedlerMainWindow() noexcept(false) {}

// Creates the game's window: a topmost popup over the whole screen with the given title.
void CSiedlerMainWindow::Create(const std::string* title) {
    WindowCreation create;  // (CreateEx fills in program and class_name)
    create.extended_style = kExStyleTopmost;
    create.title = title->c_str();
    create.style = unk18;
    create.x = 0;
    create.y = 0;
    create.width = SystemMeasure(kScreenWidthMetric);
    create.height = SystemMeasure(kScreenHeightMetric);
    create.parent = nullptr;
    create.menu = nullptr;
    create.parameter = nullptr;
    CreateEx(&create);
    if (g_optionDemo.get() != 0) {
        CountPointerShown(0);
    }
}

// Describes the game's window class (double clicks, no background brush, the arrow cursor, the game's icon).
WindowClass* CSiedlerMainWindow::GetWindowClass(WindowClass* result) {
    cursor = LoadPointerPicture(nullptr, ResourceName(kArrowCursor));
    if (cursor == nullptr) {
        std::string location = texts::kEmpty.c_str();
        const std::uint32_t error = LastSystemError();
        Win32_ThrowWin32Error(texts::kVerifyCursorNotNull.c_str(), texts::kMainWindowFile.c_str(),
                              kLineWindowClassCursor, error, &location);
    }
    WindowClass windowClass;
    const auto* base = CWindow::GetWindowClass(&windowClass);
    std::memcpy(&windowClass, base, sizeof(windowClass));
    windowClass.name = texts::kWindowClassName.c_str();
    windowClass.style |= kStyleDoubleClicks;
    windowClass.background = SystemDrawingObject(kNullBrush);
    windowClass.cursor = cursor;
    windowClass.icon = LoadIconPicture(g_app.get()->instance, kIconId);
    std::memcpy(result, &windowClass, sizeof(windowClass));
    return result;
}

S3RE_METHOD(0x0045aca0, CSiedlerMainWindow::CSiedlerMainWindow);
S3RE_METHOD(0x0045ade0, CSiedlerMainWindow::Create);
S3RE_METHOD(0x0045aeb0, CSiedlerMainWindow::GetWindowClass);

}  // namespace s3re::game
