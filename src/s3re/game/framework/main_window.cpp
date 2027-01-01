// The game's main window (CSiedlerMainWindow): the window procedure, closing, and the handlers that turn mouse messages
// over the window's frame, MCI notifications and DirectInput mouse data into input messages on the console queue. They
// post only while the window is active.

#include "game/framework/directx_input_layout.h"
#include "game/framework/direct_input.h"
#include "game/graphics/mouse_surface_layout.h"
#include "game/framework/main_window_layout.h"
#include "game/framework/win32_api_idioms.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "game/replacements.h"
#include "game/framework/console_thread_layout.h"
#include "game/framework/exceptions.h"
#include "msvc6/virtual_class.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <iterator>
#include <vector>
#include <memory>

namespace s3re::game {

namespace {

constexpr std::uint32_t kMessageDwords = sizeof(InputMessage) / 4;
constexpr std::uint32_t kMouseModeClip = 1;
constexpr std::int32_t kUnexpectedDataLine = 0x39a;

// The input message types.
namespace input {
constexpr std::uint8_t kLeftDown = 0x10;  // + 1 for a double click
constexpr std::uint8_t kLeftUp = 0x12;
constexpr std::uint8_t kRightDown = 0x13;  // + 1 for a double click
constexpr std::uint8_t kRightUp = 0x15;
constexpr std::uint8_t kMouseMove = 0x16;
constexpr std::uint8_t kMouseDelta = 0x17;
constexpr std::uint8_t kMciNotify = 0x20;
}  // namespace input

// DIDEVICEOBJECTDATA's dwOfs values of the mouse (DIMOFS_*).
constexpr std::uint32_t kOffsetX = 0;
constexpr std::uint32_t kOffsetY = 4;
constexpr std::uint32_t kOffsetWheel = 8;
constexpr std::uint32_t kOffsetButton0 = 12;
constexpr std::uint32_t kOffsetButton3 = 15;

// Posts an input message to the console queue (when the window is active).
void Post(const CSiedlerMainWindow* self, InputMessage& message) {
    message.modifiers = self->modifiers;
    replay::Hooked_MessageQueue_Push(self->console_queue, &message, kMessageDwords,
                                     static_cast<std::int32_t>(self->signal_queue));
}

void PostAt(const CSiedlerMainWindow* self, std::uint8_t type, std::uint32_t x, std::uint32_t y) {
    InputMessage message{};
    message.type = type;
    message.x = static_cast<std::int16_t>(x);
    message.y = static_cast<std::int16_t>(y);
    Post(self, message);
}

// Moves the software cursor; if that fails, the cursor falls back to Windows'.
void MoveSoftwareCursor(CSiedlerMainWindow* self, SystemWindow* hwnd, std::uint32_t x, std::uint32_t y) {
    try {
        self->mouse_surface->SetPosition(x, y);
    } catch (framework::CDirectDrawException* caught) {
        const std::unique_ptr<framework::CDirectDrawException> owned(caught);
        self->SetSoftwareCursor(hwnd, nullptr);
    }
}

}  // namespace

// The main window's window procedure: notes the message and the nesting depth for the time the message switch handles
// it.
std::uintptr_t CSiedlerMainWindow::WindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                                              std::uintptr_t lParam) {
    const std::uint32_t depth = g_windowProcDepth.get() + 1;
    g_windowProcMessage.get() = message;
    g_windowProcDepth.get() = depth;
    const std::uintptr_t result = OnMessage(hwnd, message, wParam, lParam);
    --g_windowProcDepth.get();
    return result;
}

namespace {

// The window messages OnMessage handles.
namespace wm {
constexpr std::uint32_t kActivateApp = 0x1c;
constexpr std::uint32_t kSetCursor = 0x20;
constexpr std::uint32_t kDisplayChange = 0x7e;
constexpr std::uint32_t kNcPaint = 0x85;
constexpr std::uint32_t kNcActivate = 0x86;
constexpr std::uint32_t kNcMouseMove = 0xa0;
constexpr std::uint32_t kNcLButtonDown = 0xa1;
constexpr std::uint32_t kNcLButtonUp = 0xa2;
constexpr std::uint32_t kNcLButtonDblClk = 0xa3;
constexpr std::uint32_t kNcRButtonDown = 0xa4;
constexpr std::uint32_t kNcRButtonUp = 0xa5;
constexpr std::uint32_t kNcRButtonDblClk = 0xa6;
constexpr std::uint32_t kKeyDown = 0x100;
constexpr std::uint32_t kKeyUp = 0x101;
constexpr std::uint32_t kChar = 0x102;
constexpr std::uint32_t kSysKeyDown = 0x104;
constexpr std::uint32_t kSysKeyUp = 0x105;
constexpr std::uint32_t kMouseMove = 0x200;
constexpr std::uint32_t kLButtonDown = 0x201;
constexpr std::uint32_t kLButtonUp = 0x202;
constexpr std::uint32_t kLButtonDblClk = 0x203;
constexpr std::uint32_t kRButtonDown = 0x204;
constexpr std::uint32_t kRButtonUp = 0x205;
constexpr std::uint32_t kRButtonDblClk = 0x206;
constexpr std::uint32_t kMciNotify = 0x3b9;   // MM_MCINOTIFY
constexpr std::uint32_t kGameCursor = 0x802;  // WM_USER + 2: the console thread's cursor request
constexpr std::uint32_t kMessage803 = 0x803;
constexpr std::uint32_t kDisplayMode = 0x804;
}  // namespace wm

std::uint32_t SignedWord(std::uint32_t value) {
    return static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(value)));
}

}  // namespace

// The main window's message switch: hands each window message the game handles to its handler with the arguments
// unpacked (positions sign-extended, flags zero-extended), the others to the framework's window procedure.
std::uintptr_t CSiedlerMainWindow::OnMessage(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                                             std::uintptr_t lParam) {
    // The numbers a message carries are 32 bits (also a window or device
    // context handle's); only 0x803 passes a pointer.
    const auto value = static_cast<std::uint32_t>(wParam);   // x64-ok: a number, no address
    const auto packed = static_cast<std::uint32_t>(lParam);  // x64-ok: a number, no address
    const std::uint32_t lo = packed & 0xffff;
    const std::uint32_t hi = packed >> 16;
    const std::uint32_t x = SignedWord(packed);
    const std::uint32_t y = SignedWord(hi);
    switch (message) {
    case wm::kActivateApp: OnActivateApp(hwnd, value, packed); return 0;
    case wm::kSetCursor: return OnSetCursor(hwnd, value, lo, hi);
    case wm::kDisplayChange: OnDisplayChange(hwnd, value, lo, hi); return 0;
    case wm::kNcPaint: OnNcPaint(hwnd, value); return 0;
    case wm::kNcActivate: return OnNcActivate(hwnd, value, 0, 0);
    case wm::kNcMouseMove: OnNcMouseMove(hwnd, x, y, value); return 0;
    case wm::kNcLButtonDown: OnNcLButtonDown(hwnd, 0, x, y, value); return 0;
    case wm::kNcLButtonDblClk: OnNcLButtonDown(hwnd, 1, x, y, value); return 0;
    case wm::kNcLButtonUp: OnNcLButtonUp(hwnd, x, y, value); return 0;
    case wm::kNcRButtonDown: OnNcRButtonDown(hwnd, 0, x, y, value); return 0;
    case wm::kNcRButtonDblClk: OnNcRButtonDown(hwnd, 1, x, y, value); return 0;
    case wm::kNcRButtonUp: OnNcRButtonUp(hwnd, x, y, value); return 0;
    case wm::kKeyDown: OnKey(hwnd, value, 1, x, hi); return 0;
    case wm::kKeyUp: OnKey(hwnd, value, 0, x, hi); return 0;
    case wm::kChar: OnChar(hwnd, value, x); return 0;
    case wm::kSysKeyDown: OnSysKey(hwnd, value, 1, x, hi); return 0;
    case wm::kSysKeyUp: OnSysKey(hwnd, value, 0, x, hi); return 0;
    case wm::kMouseMove: OnMouseMove(hwnd, x, y, value); return 0;
    case wm::kLButtonDown: OnLButtonDown(hwnd, 0, x, y, value); return 0;
    case wm::kLButtonDblClk: OnLButtonDown(hwnd, 1, x, y, value); return 0;
    case wm::kLButtonUp: OnLButtonUp(hwnd, x, y, value); return 0;
    case wm::kRButtonDown: OnRButtonDown(hwnd, 0, x, y, value); return 0;
    case wm::kRButtonDblClk: OnRButtonDown(hwnd, 1, x, y, value); return 0;
    case wm::kRButtonUp: OnRButtonUp(hwnd, x, y, value); return 0;
    case wm::kMciNotify: OnMciNotify(hwnd, value, packed); return 0;
    case wm::kGameCursor: SetGameCursor(hwnd, value); return 0;
    case wm::kMessage803: SetSoftwareCursor(hwnd, framework::MessagePointer<gfx::CMouseSurface>(lParam)); return 0;
    case wm::kDisplayMode: return console_thread->SetDisplayMode(value) ? 1 : 0;
    default: return CGameMainWindow::WindowProc(hwnd, message, wParam, lParam);
    }
}

// Closing the main window: shuts the game's display down and closes, unless the window is inactive with the clipped
// mouse (then it only notes the request).
std::uint32_t CSiedlerMainWindow::OnClose(SystemWindow* hwnd) {
    if (mouse_mode == kMouseModeClip && active == 0) {
        close_pending = 1;
        return 1;
    }
    console_thread->StopThreads();
    console_thread->ReleaseDirectDraw();
    return CGameMainWindow::OnClose(hwnd);
}

// The mouse moved over the window's frame: moves the software cursor and posts a mouse-move input message.
void CSiedlerMainWindow::OnNcMouseMove(SystemWindow* hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t) {
    if (mouse_surface != nullptr) {
        MoveSoftwareCursor(this, hwnd, x, y);
    }
    if (active != 0) {
        PostAt(this, input::kMouseMove, x, y);
    }
}

// The left mouse button went down (or double-clicked) over the window's frame: posts the input message.
void CSiedlerMainWindow::OnNcLButtonDown(SystemWindow*, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y,
                                         std::uint32_t) {
    if (active != 0) {
        PostAt(this, static_cast<std::uint8_t>(input::kLeftDown + (doubleClick != 0 ? 1 : 0)), x, y);
    }
}

// The left mouse button went up over the window's frame.
void CSiedlerMainWindow::OnNcLButtonUp(SystemWindow*, std::uint32_t x, std::uint32_t y, std::uint32_t) {
    if (active != 0) {
        PostAt(this, input::kLeftUp, x, y);
    }
}

// The right mouse button went down (or double-clicked) over the window's frame; with the clipped mouse also the
// clipping code.
void CSiedlerMainWindow::OnNcRButtonDown(SystemWindow*, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y,
                                         std::uint32_t) {
    if (active == 0) {
        return;
    }
    PostAt(this, static_cast<std::uint8_t>(input::kRightDown + (doubleClick != 0 ? 1 : 0)), x, y);
    if (mouse_mode == kMouseModeClip) {
        ClipCursorToPoint();
    }
}

// The right mouse button went up over the window's frame; with the clipped mouse also the clipping code.
void CSiedlerMainWindow::OnNcRButtonUp(SystemWindow*, std::uint32_t x, std::uint32_t y, std::uint32_t) {
    if (active == 0) {
        return;
    }
    PostAt(this, input::kRightUp, x, y);
    if (mouse_mode == kMouseModeClip) {
        ReleaseCursorClip();
    }
}

// An MCI notification (probably the CD music track ended): posts it as an input message.
void CSiedlerMainWindow::OnMciNotify(SystemWindow*, std::uint32_t flags, std::uint32_t) {
    if (active == 0) {
        return;
    }
    InputMessage message{};  // (only type and value: no modifiers, no position)
    message.type = input::kMciNotify;
    message.value = static_cast<std::uint8_t>(flags);
    replay::Hooked_MessageQueue_Push(console_queue, &message, kMessageDwords, static_cast<std::int32_t>(signal_queue));
}

// Collects the DirectInput mouse movement and, when asked, posts what was collected as one input message.
void CSiedlerMainWindow::PostMouseDelta(std::int32_t dx, std::int32_t dy, std::uint32_t post) {
    if (active == 0) {
        return;
    }
    mouse_dx += dx;
    mouse_dy += dy;
    if ((post & 0xff) == 0 || (mouse_dy == 0 && mouse_dx == 0)) {
        return;
    }
    PostAt(this, input::kMouseDelta, static_cast<std::uint32_t>(mouse_dx), static_cast<std::uint32_t>(mouse_dy));
    mouse_dx = 0;
    mouse_dy = 0;
}

// Posts the mouse movement collected so far.
void CSiedlerMainWindow::FlushMouseDelta() { PostMouseDelta(0, 0, 1); }

// One record of the DirectInput mouse's buffered data: the X and Y movements are collected, the wheel and the buttons
// ignored.
void CSiedlerMainWindow::OnMouseData(const framework::DirectInputEvent* data) {
    const std::uint32_t offset = data->offset;
    const std::uint32_t value = data->value;
    if (offset == kOffsetX) {
        PostMouseDelta(value, 0, 0);
    } else if (offset == kOffsetY) {
        PostMouseDelta(0, value, 0);
    } else if (offset == kOffsetWheel || (offset >= kOffsetButton0 && offset <= kOffsetButton3)) {
        // (nothing)
    } else {
        Win32_ThrowAssertmentFailed(texts::kUnexpectedDeviceData, texts::kMainWindowFile, kUnexpectedDataLine);
    }
}

S3RE_METHOD(0x0045c820, CSiedlerMainWindow::WindowProc);
S3RE_METHOD(0x0045c860, CSiedlerMainWindow::OnMessage);
S3RE_METHOD(0x0045c2c0, CSiedlerMainWindow::OnClose);
S3RE_METHOD(0x0045c200, CSiedlerMainWindow::OnNcMouseMove);
S3RE_METHOD(0x0045c0a0, CSiedlerMainWindow::OnNcLButtonDown);
S3RE_METHOD(0x0045c0f0, CSiedlerMainWindow::OnNcLButtonUp);
S3RE_METHOD(0x0045c140, CSiedlerMainWindow::OnNcRButtonDown);
S3RE_METHOD(0x0045c1a0, CSiedlerMainWindow::OnNcRButtonUp);
S3RE_METHOD(0x0045c350, CSiedlerMainWindow::OnMciNotify);
S3RE_METHOD(0x0045cea0, CSiedlerMainWindow::PostMouseDelta);
S3RE_METHOD(0x0045ce90, CSiedlerMainWindow::FlushMouseDelta);
S3RE_METHOD(0x0045ce10, CSiedlerMainWindow::OnMouseData);

}  // namespace s3re::game
