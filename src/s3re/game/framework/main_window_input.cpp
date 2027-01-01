// The main window's handlers for the mouse in the window, the keys, activation, destruction and the cursor; the other
// members are in main_window.cpp. Input messages are posted only while the window is active.

#include "game/framework/win32_throwers.h"
#include "game/graphics/mouse_surface_layout.h"
#include "game/framework/directx_input_layout.h"
#include "game/strings.h"
#include "game/framework/main_window_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "msvc6/characters.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "system/program.h"
#include "system/windowing.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "msvc6/virtual_class.h"
#include "tooling/wrapped.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <memory>

namespace s3re::game {

namespace {

constexpr std::uint32_t kMessageDwords = sizeof(InputMessage) / 4;
constexpr std::uint32_t kMouseModeClip = 1;
constexpr std::uint32_t kWmSysKeyDown = 0x104;
constexpr std::uint32_t kWmSysKeyUp = 0x105;

// The input message types of this file.
namespace input {
constexpr std::uint8_t kKeyDown = 0x01;
constexpr std::uint8_t kKeyUp = 0x02;
constexpr std::uint8_t kChar = 0x03;
constexpr std::uint8_t kLeftDown = 0x10;  // + 1 for a double click (mouse mode 1)
constexpr std::uint8_t kLeftUp = 0x12;
constexpr std::uint8_t kRightDown = 0x13;  // + 1 for a double click
constexpr std::uint8_t kRightUp = 0x15;
constexpr std::uint8_t kMouseMove = 0x16;
}  // namespace input

// Virtual keys of the modifiers and their bits in CSiedlerMainWindow::modifiers.
constexpr std::uint32_t kVkShift = 0x10;
constexpr std::uint32_t kVkControl = 0x11;
constexpr std::uint32_t kVkMenu = 0x12;  // Alt
constexpr std::uint8_t kShiftBit = 1;
constexpr std::uint8_t kAltBit = 2;
constexpr std::uint8_t kControlBit = 4;

// mainwindow.cpp lines of the ClientToScreen VERIFYs.
constexpr std::uint32_t kLineLButtonDown = 373;
constexpr std::uint32_t kLineLButtonUp = 398;
constexpr std::uint32_t kLineRButtonDown = 431;
constexpr std::uint32_t kLineRButtonUp = 459;
constexpr std::uint32_t kLineMouseMove = 486;
constexpr std::uint32_t kLineGetCursorPos = 974;
constexpr std::uint32_t kLineClipCursor = 980;
constexpr std::uint32_t kLineUnclipCursor = 994;

void Push(const CSiedlerMainWindow* self, InputMessage& message) {
    message.modifiers = self->modifiers;
    replay::Hooked_MessageQueue_Push(self->console_queue, &message, kMessageDwords,
                                     static_cast<std::int32_t>(self->signal_queue));
}

// A message at the position of the message being handled (GetMessagePos).
void PushAtMessagePos(const CSiedlerMainWindow* self, InputMessage& message) {
    const std::uint32_t position = PointerPlaceOfMessage();
    message.x = static_cast<std::int16_t>(position);
    message.y = static_cast<std::int16_t>(position >> 16);
    Push(self, message);
}

// The window's client point (x, y) in screen coordinates, as a message.
void PushScreenPoint(const CSiedlerMainWindow* self, std::uint8_t type, SystemWindow* hwnd, std::uint32_t x,
                     std::uint32_t y, std::uint32_t line) {
    InputMessage message{};
    message.type = type;
    PixelPoint point{static_cast<std::int32_t>(x), static_cast<std::int32_t>(y)};
    if (PointOnScreen(hwnd, &point) == 0) {
        std::string location = texts::kEmpty.c_str();
        const std::uint32_t error = LastSystemError();
        Win32_ThrowWin32Error(texts::kVerifyClientToScreen.c_str(), texts::kMainWindowFile.c_str(), line, error,
                              &location);
    }
    message.x = static_cast<std::int16_t>(point.x);
    message.y = static_cast<std::int16_t>(point.y);
    Push(self, message);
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

// A failed VERIFY: throws the system's last error.
void ThrowVerify(const GameText& expression, std::uint32_t line, const std::string* location) {
    const std::uint32_t error = LastSystemError();
    Win32_ThrowWin32Error(expression.c_str(), texts::kMainWindowFile.c_str(), line, error, location);
}

// OnKey / OnSysKey's common part: the modifier bits, then the key message.
void HandleKey(CSiedlerMainWindow* self, std::uint32_t vk, std::uint32_t down) {
    std::uint8_t bit = 0;
    if (vk == kVkShift) {
        bit = kShiftBit;
    } else if (vk == kVkControl) {
        bit = kControlBit;
    } else if (vk == kVkMenu) {
        bit = kAltBit;
    }
    if (bit != 0) {
        self->modifiers = static_cast<std::uint8_t>(down != 0 ? (self->modifiers | bit) : (self->modifiers & ~bit));
    }
    if (self->active == 0) {
        return;
    }
    InputMessage message{};
    message.type = down != 0 ? input::kKeyDown : input::kKeyUp;
    message.key = static_cast<std::uint8_t>(vk);
    PushAtMessagePos(self, message);
}

void ShowWindowsCursor(CSiedlerMainWindow* self) {
    if (self->cursor_hidden != 0) {
        CountPointerShown(1);
        self->cursor_hidden = 0;
    }
}

}  // namespace

using Self = CSiedlerMainWindow;

// The main window is destroyed: the Windows cursor comes back and the application is told to quit.
std::uint32_t CSiedlerMainWindow::OnDestroy(SystemWindow* hwnd) {
    mouse_surface = nullptr;
    ShowWindowsCursor(this);
    return CMainWindow::OnDestroy(hwnd);
}

// The game was switched to or away from: drops the modifier keys and a held right button, (un)acquires the DirectInput
// mouse and lets the game threads know.
std::uint32_t CSiedlerMainWindow::OnActivateApp(SystemWindow* hwnd, std::uint32_t activate, std::uint32_t threadId) {
    DebugLog(texts::kActivateAppLog, activate);
    modifiers = 0;
    if (active != 0 && unk30 != 0) {
        InputMessage message{};
        message.type = input::kRightUp;
        PushAtMessagePos(this, message);
        if (mouse_mode == kMouseModeClip) {
            ReleaseCursorClip();
        }
    }
    if (mouse != nullptr) {
        if (activate != 0) {
            mouse->DIAcquire();
        } else {
            mouse->DIUnacquire();
        }
    }
    return CDirectXMainWindow::OnActivateApp(hwnd, activate, threadId);
}

// Windows asks for the cursor: sets the game's.
std::uint32_t CSiedlerMainWindow::OnSetCursor(SystemWindow*, std::uint32_t, std::uint32_t, std::uint32_t) {
    SetPointerPicture(cursor);
    return 1;
}

// A key went down or up: keeps the modifier keys and posts the key.
void CSiedlerMainWindow::OnKey(SystemWindow*, std::uint32_t vk, std::uint32_t down, std::uint32_t, std::uint32_t) {
    HandleKey(this, vk, down);
}

// A typed character (WM_CHAR): posts it.
void CSiedlerMainWindow::OnChar(SystemWindow*, std::uint32_t ch, std::uint32_t) {
    if (active == 0) {
        return;
    }
    InputMessage message{};
    message.type = input::kChar;
    message.key = static_cast<std::uint8_t>(ch);
    const char16_t wide = msvc6::WideCharacter(static_cast<char>(ch));
    std::memcpy(message.unk05 + 1, &wide, 2);  // bytes 6..7
    PushAtMessagePos(this, message);
}

// A system key (with Alt, or F10) went down or up: as OnKey, then the default handling (Alt+F4 and the like).
std::uint32_t CSiedlerMainWindow::OnSysKey(SystemWindow* hwnd, std::uint32_t vk, std::uint32_t down,
                                           std::uint32_t repeat, std::uint32_t flags) {
    HandleKey(this, vk, down);
    const std::uintptr_t lParam = (flags & 0xffff) << 16 | (repeat & 0xffff);
    return static_cast<std::uint32_t>(  // x64-ok: a number, no address
        CGameMainWindow::WindowProc(hwnd, down != 0 ? kWmSysKeyDown : kWmSysKeyUp, vk, lParam));
}

// The left mouse button went down in the window: posts it (in screen coordinates).
void CSiedlerMainWindow::OnLButtonDown(SystemWindow* hwnd, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y,
                                       std::uint32_t) {
    if (active == 0) {
        return;
    }
    const bool asDouble = doubleClick != 0 && mouse_mode == kMouseModeClip;
    PushScreenPoint(this, asDouble ? input::kLeftDown + 1 : input::kLeftDown, hwnd, x, y, kLineLButtonDown);
}

// The left mouse button went up in the window.
void CSiedlerMainWindow::OnLButtonUp(SystemWindow* hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t) {
    if (active != 0) {
        PushScreenPoint(this, input::kLeftUp, hwnd, x, y, kLineLButtonUp);
    }
}

// The right mouse button went down in the window; with the clipped mouse also the clipping code.
void CSiedlerMainWindow::OnRButtonDown(SystemWindow* hwnd, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y,
                                       std::uint32_t) {
    if (active == 0) {
        return;
    }
    PushScreenPoint(this, static_cast<std::uint8_t>(input::kRightDown + (doubleClick != 0 ? 1 : 0)), hwnd, x, y,
                    kLineRButtonDown);
    if (mouse_mode == kMouseModeClip) {
        ClipCursorToPoint();
    }
}

// The right mouse button went up in the window; with the clipped mouse also the clipping code.
void CSiedlerMainWindow::OnRButtonUp(SystemWindow* hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t) {
    if (active == 0) {
        return;
    }
    PushScreenPoint(this, input::kRightUp, hwnd, x, y, kLineRButtonUp);
    if (mouse_mode == kMouseModeClip) {
        ReleaseCursorClip();
    }
}

// Switches between the game's software cursor (a surface) and the Windows cursor (null), and signals the change.
std::uint32_t CSiedlerMainWindow::SetSoftwareCursor(SystemWindow* hwnd, s3re::game::gfx::CMouseSurface* surface) {
    if (surface != nullptr) {
        mouse_surface = surface;
        if (cursor_hidden == 0) {
            cursor_hidden = 1;
            CountPointerShown(0);
        }
        cursor = nullptr;
        SetPointerPicture(nullptr);
    } else {
        mouse_surface = nullptr;
        ShowWindowsCursor(this);
        SetGameCursor(hwnd, unk28);
    }
    return g_mouseTypeChanged.get()->Set();
}

// The mouse moved in the window: moves the software cursor and posts a mouse-move message (in screen coordinates).
void CSiedlerMainWindow::OnMouseMove(SystemWindow* hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t) {
    PixelPoint point{static_cast<std::int32_t>(x), static_cast<std::int32_t>(y)};
    if (PointOnScreen(hwnd, &point) == 0) {
        std::string location = texts::kEmpty.c_str();
        ThrowVerify(texts::kVerifyClientToScreen, kLineMouseMove, &location);
    }
    if (mouse_surface != nullptr) {
        MoveSoftwareCursor(this, hwnd, static_cast<std::uint32_t>(point.x), static_cast<std::uint32_t>(point.y));
    }
    if (active != 0) {
        InputMessage message{};
        message.type = input::kMouseMove;
        message.x = static_cast<std::int16_t>(point.x);
        message.y = static_cast<std::int16_t>(point.y);
        Push(this, message);
    }
}

// The right button went down with the clipped mouse: the cursor is held where it is (clipped to one pixel), the
// movement collected anew.
void CSiedlerMainWindow::ClipCursorToPoint() {
    if (mouse == nullptr || mouse_mode != kMouseModeClip) {
        return;
    }
    unk30 = 1;
    PixelPoint point;
    if (PointerPlace(&point) == 0) {
        std::string location = texts::kEmpty.c_str();
        ThrowVerify(texts::kVerifyGetCursorPos, kLineGetCursorPos, &location);
    }
    const PixelRect rect{point.x, point.y, point.x + 1, point.y + 1};
    if (KeepPointerInside(&rect) == 0) {
        const std::string location;
        ThrowVerify(texts::kVerifyClipCursor, kLineClipCursor, &location);
    }
    mouse_dx = 0;
    mouse_dy = 0;
}

// The right button went up (or the game was left): the cursor is free again.
void CSiedlerMainWindow::ReleaseCursorClip() {
    if (mouse == nullptr || mouse_mode != kMouseModeClip || unk30 == 0) {
        return;
    }
    if (KeepPointerInside(nullptr) == 0) {
        std::string location = texts::kEmpty.c_str();
        ThrowVerify(texts::kVerifyUnclipCursor, kLineUnclipCursor, &location);
    }
    unk30 = 0;
}

S3RE_METHOD(0x0045c300, CSiedlerMainWindow::OnDestroy);
S3RE_METHOD(0x0045c780, CSiedlerMainWindow::OnActivateApp);
S3RE_METHOD(0x0045c330, CSiedlerMainWindow::OnSetCursor);
S3RE_METHOD(0x0045b370, CSiedlerMainWindow::OnKey);
S3RE_METHOD(0x0045b420, CSiedlerMainWindow::OnChar);
S3RE_METHOD(0x0045b530, CSiedlerMainWindow::OnSysKey);
S3RE_METHOD(0x0045b630, CSiedlerMainWindow::OnLButtonDown);
S3RE_METHOD(0x0045b850, CSiedlerMainWindow::OnLButtonUp);
S3RE_METHOD(0x0045ba50, CSiedlerMainWindow::OnRButtonDown);
S3RE_METHOD(0x0045bc70, CSiedlerMainWindow::OnRButtonUp);
S3RE_METHOD(0x0045be80, CSiedlerMainWindow::OnMouseMove);
S3RE_METHOD(0x0045cf20, CSiedlerMainWindow::ClipCursorToPoint);
S3RE_METHOD(0x0045d2a0, CSiedlerMainWindow::ReleaseCursorClip);
S3RE_METHOD(0x0045c700, CSiedlerMainWindow::SetSoftwareCursor);
S3RE_METHOD(0x0045ae60, CSiedlerMainWindow::SetActiveMode);

// The main window's activation: releases the cursor clip, stores the mode and the active flag, closes the window when
// asked to on activation, and marks it inactive unless the mode is 1.
std::uint32_t CSiedlerMainWindow::SetActiveMode(std::uint32_t mode, std::uint32_t active) {
    ReleaseCursorClip();
    const auto activeByte = static_cast<std::uint8_t>(active);
    this->active = activeByte;
    mouse_mode = mode;
    std::uint32_t eax = mode;
    if (mode == 1 && activeByte != 0) {
        eax = (eax & 0xffffff00u) | close_pending;
        if (close_pending != 0) {
            close_pending = 0;
            eax = CGameMainWindow::OnClose(window);
        }
    }
    signal_queue = mouse_mode == 1 ? 0 : 1;
    return eax;
}

}  // namespace s3re::game
