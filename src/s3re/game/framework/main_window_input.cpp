// More members of CSiedlerMainWindow (Dirk\mainwindow.cpp; console-r10):
// the client-area mouse buttons, the keys, activation, destruction and the
// cursor. Layout: main_window_layout.h; the other members: main_window.cpp.
// All thiscall. The input messages go to the console queue as in
// main_window.cpp (MessageQueue::Push 0x4309c0, 5 dwords, signal +0x25),
// only while the window is active (+0x1c); byte 1 is the modifier keys.
//
// CSiedlerMainWindow::OnDestroy (0x0045c300; slot 4, WM_DESTROY): (hwnd)
//   ret 4: the software cursor is dropped (+0x40 = 0), a hidden Windows
//   cursor shown again (ShowCursor(TRUE), +0x44 = 0), then
//   Win32::CMainWindow::OnDestroy 0x6100d0 (EAX: its). Was vf04.
// CSiedlerMainWindow::OnActivateApp (0x0045c780; slot 5): (hwnd, active,
//   threadId) ret 0xc: DebugLog "WM_ACTIVATEAPP %i"; the modifiers are
//   cleared; while active with the right button held (+0x30, set by the
//   clipping code 0x45cf20) a right-button-up message (0x15) at
//   GetMessagePos() is posted and, in mouse mode 1, 0x45d2a0 releases the
//   clip; the DirectInput mouse (+0x10) is acquired / unacquired by
//   `active`; then DirectX::CDirectXMainWindow::OnActivateApp 0x5b9000
//   (EAX: its). Was vf05.
// CSiedlerMainWindow::OnSetCursor (0x0045c330; slot 9): (hwnd, hit,
//   message, ...) ret 0x10 -> 1: SetCursor(+0x2c). Was vf09.
// CSiedlerMainWindow::OnKey (0x0045b370; slot 11, WM_KEYDOWN / WM_KEYUP):
//   (hwnd, vk, down, repeat, flags) ret 0x14: Shift / Ctrl / Alt (vk 0x10,
//   0x11, 0x12) set or clear the modifier bits 1, 4, 2; then message 1
//   (down) or 2 (up) with byte 4 = vk at GetMessagePos(). EAX not used.
//   Was vf11.
// CSiedlerMainWindow::OnSysKey (0x0045b530; slot 13, WM_SYSKEYDOWN / UP):
//   the same, then DirectX::CGameMainWindow::WindowProc 0x5b5ea0 (hwnd,
//   0x104 / 0x105, vk, flags << 16 | repeat (16 bits each)) (EAX: its).
//   Was vf13.
// CSiedlerMainWindow::OnLButtonDown (0x0045b630; slot 14): (hwnd, double,
//   x, y, keys) ret 0x14; OnLButtonUp (0x0045b850; slot 15): (hwnd, x, y,
//   keys) ret 0x10; OnRButtonDown (0x0045ba50; slot 16) and OnRButtonUp
//   (0x0045bc70; slot 17) likewise: while active, the point is converted
//   with VERIFY(::ClientToScreen (hWnd, &p)) (mainwindow.cpp lines 373,
//   398, 431, 459) and posted as message 0x10 (0x11: a double click, but
//   only in mouse mode 1), 0x12, 0x13 (+1 for a double click), 0x15; in
//   mouse mode 1 the right button also runs the clipping code 0x45cf20 /
//   0x45d2a0. EAX not used. Were vf14..vf17.
// CSiedlerMainWindow::SetSoftwareCursor (0x0045c700; slot 29): (hwnd,
//   surface) ret 8: a surface: +0x40 = it, the Windows cursor hidden once
//   (ShowCursor(FALSE), +0x44 = 1), +0x2c = 0 and SetCursor(0); null: +0x40
//   = 0, a hidden cursor shown again, then slot 28 (hwnd, +0x28). Both
//   signal Dirk::Globals::lpMouseTypeChanged (CEvent::Set; EAX: its). Was
//   vf29.
//
// Known differences: as in main_window.cpp, the message bytes the original
// never writes are its stack leftovers (ours 0); the ClientToScreen
// location's allocator byte is the low byte of an argument in the original,
// 0 in ours (never read). The code after ThrowWin32Error is not reached.

#include "game/framework/exception_strings.h"
#include "game/framework/main_window_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "msvc6/string.h"
#include "test/callee_stub.h"
#include "test/difftest.h"
#include "test/fake_win32.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using msvc6::String;

constexpr std::uintptr_t kMessageQueuePush = 0x004309c0;          // MessageQueue::Push (verified)
constexpr std::uintptr_t kMainWindowOnDestroy = 0x006100d0;       // Win32::CMainWindow::OnDestroy
constexpr std::uintptr_t kDirectXOnActivateApp = 0x005b9000;      // DirectX::CDirectXMainWindow::OnActivateApp
constexpr std::uintptr_t kGameMainWindowProc = 0x005b5ea0;        // DirectX::CGameMainWindow::WindowProc
constexpr std::uintptr_t kDIAcquire = 0x005b9f90;                 // DirectX::CDirectInputDevice::DIAcquire
constexpr std::uintptr_t kDIUnacquire = 0x005b9fb0;               // DirectX::CDirectInputDevice::DIUnacquire
constexpr std::uintptr_t kClipOnRightDown = 0x0045cf20;           // Window_sub_45cf20 (original)
constexpr std::uintptr_t kClipOnRightUp = 0x0045d2a0;             // Window_sub_45d2a0 (original)
constexpr std::uintptr_t kEventSet = 0x0042cf80;                  // Win32::CEvent::Set (verified)
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;
constexpr std::uintptr_t kDebugLog = 0x00428720;

constexpr std::uint32_t kMessageDwords = sizeof(InputMessage) / 4;
constexpr std::uint32_t kMouseModeClip = 1;
constexpr std::uint32_t kSlotRestoreCursor = 28;  // vf28 (hwnd, +0x28)
constexpr std::uint32_t kWmSysKeyDown = 0x104;
constexpr std::uint32_t kWmSysKeyUp = 0x105;

// The input message types of this file.
namespace input {
constexpr std::uint8_t kKeyDown = 0x01;
constexpr std::uint8_t kKeyUp = 0x02;
constexpr std::uint8_t kLeftDown = 0x10;  // + 1 for a double click (mouse mode 1)
constexpr std::uint8_t kLeftUp = 0x12;
constexpr std::uint8_t kRightDown = 0x13;  // + 1 for a double click
constexpr std::uint8_t kRightUp = 0x15;
}  // namespace input

// Virtual keys of the modifiers and their bits in +0x14.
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

using ThrowWin32ErrorFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                            std::uint32_t error, const String* location);
using DebugLogFn = void(__cdecl*)(const char* format, ...);

template <typename... Args>
std::uint32_t CallThis(std::uintptr_t address, std::uint32_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uint32_t, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

std::uint32_t AddressOf(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

void Push(const CSiedlerMainWindowFields* self, InputMessage& message) {
    message.modifiers = self->modifiers;
    CallThis(kMessageQueuePush, self->console_queue, AddressOf(&message), kMessageDwords, self->signal_queue);
}

// A message at the position of the message being handled (GetMessagePos).
void PushAtMessagePos(const CSiedlerMainWindowFields* self, InputMessage& message) {
    const std::uint32_t position = g_importGetMessagePos.get()();
    message.x = static_cast<std::int16_t>(position);
    message.y = static_cast<std::int16_t>(position >> 16);
    Push(self, message);
}

// The window's client point (x, y) in screen coordinates, as a message.
void PushScreenPoint(const CSiedlerMainWindowFields* self, std::uint8_t type, std::uint32_t hwnd, std::uint32_t x,
                     std::uint32_t y, std::uint32_t line) {
    InputMessage message{};
    message.type = type;
    POINT point{static_cast<LONG>(x), static_cast<LONG>(y)};
    if (g_importClientToScreen.get()(reinterpret_cast<void*>(static_cast<std::uintptr_t>(hwnd)), &point) == 0) {
        String location;
        framework::MakeEmpty(&location, 0);
        framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(), 0);
        const std::uint32_t error = g_importGetLastError.get()();
        reinterpret_cast<ThrowWin32ErrorFn>(kThrowWin32Error)(texts::kVerifyClientToScreen.c_str(),
                                                              texts::kMainWindowFile.c_str(), line, error, &location);
        framework::EraseAndFree(&location);  // not reached: ThrowWin32Error throws
    }
    message.x = static_cast<std::int16_t>(point.x);
    message.y = static_cast<std::int16_t>(point.y);
    Push(self, message);
}

// OnKey / OnSysKey's common part: the modifier bits, then the key message.
void HandleKey(CSiedlerMainWindowFields* self, std::uint32_t vk, std::uint32_t down) {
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

void ShowWindowsCursor(CSiedlerMainWindowFields* self) {
    if (self->cursor_hidden != 0) {
        g_importShowCursor.get()(TRUE);
        self->cursor_hidden = 0;
    }
}

}  // namespace

using Self = CSiedlerMainWindowFields;

// Purpose: The main window is destroyed: the Windows cursor comes back and
// the application is told to quit.
std::uint32_t __fastcall CSiedlerMainWindow_OnDestroy(Self* self, void*, std::uint32_t hwnd) {
    self->mouse_surface = 0;
    ShowWindowsCursor(self);
    return CallThis(kMainWindowOnDestroy, AddressOf(self), hwnd);
}

// Purpose: The game was switched to or away from: drops the modifier keys
// and a held right button, (un)acquires the DirectInput mouse and lets the
// game threads know.
std::uint32_t __fastcall CSiedlerMainWindow_OnActivateApp(Self* self, void*, std::uint32_t hwnd,
                                                          std::uint32_t active, std::uint32_t threadId) {
    reinterpret_cast<DebugLogFn>(kDebugLog)(texts::kActivateAppLog.c_str(), active);
    self->modifiers = 0;
    if (self->active != 0 && self->unk30 != 0) {
        InputMessage message{};
        message.type = input::kRightUp;
        PushAtMessagePos(self, message);
        if (self->mouse_mode == kMouseModeClip) {
            CallThis(kClipOnRightUp, AddressOf(self));
        }
    }
    if (self->mouse != 0) {
        CallThis(active != 0 ? kDIAcquire : kDIUnacquire, self->mouse);
    }
    return CallThis(kDirectXOnActivateApp, AddressOf(self), hwnd, active, threadId);
}

// Purpose: Windows asks for the cursor: sets the game's.
std::uint32_t __fastcall CSiedlerMainWindow_OnSetCursor(Self* self, void*, std::uint32_t, std::uint32_t,
                                                        std::uint32_t, std::uint32_t) {
    g_importSetCursor.get()(reinterpret_cast<void*>(static_cast<std::uintptr_t>(self->cursor)));
    return 1;
}

// Purpose: A key went down or up: keeps the modifier keys and posts the key.
void __fastcall CSiedlerMainWindow_OnKey(Self* self, void*, std::uint32_t, std::uint32_t vk, std::uint32_t down,
                                         std::uint32_t, std::uint32_t) {
    HandleKey(self, vk, down);
}

// Purpose: A system key (with Alt, or F10) went down or up: as OnKey, then
// the default handling (Alt+F4 and the like).
std::uint32_t __fastcall CSiedlerMainWindow_OnSysKey(Self* self, void*, std::uint32_t hwnd, std::uint32_t vk,
                                                     std::uint32_t down, std::uint32_t repeat, std::uint32_t flags) {
    HandleKey(self, vk, down);
    const std::uint32_t lParam = (flags & 0xffff) << 16 | (repeat & 0xffff);
    return CallThis(kGameMainWindowProc, AddressOf(self), hwnd, down != 0 ? kWmSysKeyDown : kWmSysKeyUp, vk, lParam);
}

// Purpose: The left mouse button went down in the window: posts it (in
// screen coordinates).
void __fastcall CSiedlerMainWindow_OnLButtonDown(Self* self, void*, std::uint32_t hwnd, std::uint32_t doubleClick,
                                                 std::uint32_t x, std::uint32_t y, std::uint32_t) {
    if (self->active == 0) {
        return;
    }
    const bool asDouble = doubleClick != 0 && self->mouse_mode == kMouseModeClip;
    PushScreenPoint(self, asDouble ? input::kLeftDown + 1 : input::kLeftDown, hwnd, x, y, kLineLButtonDown);
}

// Purpose: The left mouse button went up in the window.
void __fastcall CSiedlerMainWindow_OnLButtonUp(Self* self, void*, std::uint32_t hwnd, std::uint32_t x,
                                               std::uint32_t y, std::uint32_t) {
    if (self->active != 0) {
        PushScreenPoint(self, input::kLeftUp, hwnd, x, y, kLineLButtonUp);
    }
}

// Purpose: The right mouse button went down in the window; with the clipped
// mouse also the clipping code.
void __fastcall CSiedlerMainWindow_OnRButtonDown(Self* self, void*, std::uint32_t hwnd, std::uint32_t doubleClick,
                                                 std::uint32_t x, std::uint32_t y, std::uint32_t) {
    if (self->active == 0) {
        return;
    }
    PushScreenPoint(self, static_cast<std::uint8_t>(input::kRightDown + (doubleClick != 0 ? 1 : 0)), hwnd, x, y,
                    kLineRButtonDown);
    if (self->mouse_mode == kMouseModeClip) {
        CallThis(kClipOnRightDown, AddressOf(self));
    }
}

// Purpose: The right mouse button went up in the window; with the clipped
// mouse also the clipping code.
void __fastcall CSiedlerMainWindow_OnRButtonUp(Self* self, void*, std::uint32_t hwnd, std::uint32_t x,
                                               std::uint32_t y, std::uint32_t) {
    if (self->active == 0) {
        return;
    }
    PushScreenPoint(self, input::kRightUp, hwnd, x, y, kLineRButtonUp);
    if (self->mouse_mode == kMouseModeClip) {
        CallThis(kClipOnRightUp, AddressOf(self));
    }
}

// Purpose: Switches between the game's software cursor (a surface) and the
// Windows cursor (null), and signals the change.
std::uint32_t __fastcall CSiedlerMainWindow_SetSoftwareCursor(Self* self, void*, std::uint32_t hwnd,
                                                              std::uint32_t surface) {
    if (surface != 0) {
        self->mouse_surface = surface;
        if (self->cursor_hidden == 0) {
            self->cursor_hidden = 1;
            g_importShowCursor.get()(FALSE);
        }
        self->cursor = 0;
        g_importSetCursor.get()(nullptr);
    } else {
        self->mouse_surface = 0;
        ShowWindowsCursor(self);
        const auto* vtable = *reinterpret_cast<const std::uint32_t* const*>(self);
        CallThis(vtable[kSlotRestoreCursor], AddressOf(self), hwnd, self->unk28);
    }
    return CallThis(kEventSet, AddressOf(g_mouseTypeChanged.get()));
}

using OnDestroyFn = std::uint32_t(__fastcall*)(Self*, void*, std::uint32_t);
using OnActivateAppFn = std::uint32_t(__fastcall*)(Self*, void*, std::uint32_t, std::uint32_t, std::uint32_t);
using OnSetCursorFn = std::uint32_t(__fastcall*)(Self*, void*, std::uint32_t, std::uint32_t, std::uint32_t,
                                                 std::uint32_t);
using OnKeyFn = void(__fastcall*)(Self*, void*, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t,
                                  std::uint32_t);
using OnSysKeyFn = std::uint32_t(__fastcall*)(Self*, void*, std::uint32_t, std::uint32_t, std::uint32_t,
                                              std::uint32_t, std::uint32_t);
using Button5Fn = void(__fastcall*)(Self*, void*, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t,
                                    std::uint32_t);
using Button4Fn = void(__fastcall*)(Self*, void*, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t);
using SetSoftwareCursorFn = std::uint32_t(__fastcall*)(Self*, void*, std::uint32_t, std::uint32_t);

S3RE_HOOK(0x0045c300, CSiedlerMainWindow_OnDestroy, OnDestroyFn, Original_CSiedlerMainWindow_OnDestroy,
          CSiedlerMainWindow_OnDestroy);
S3RE_HOOK(0x0045c780, CSiedlerMainWindow_OnActivateApp, OnActivateAppFn, Original_CSiedlerMainWindow_OnActivateApp,
          CSiedlerMainWindow_OnActivateApp);
S3RE_HOOK(0x0045c330, CSiedlerMainWindow_OnSetCursor, OnSetCursorFn, Original_CSiedlerMainWindow_OnSetCursor,
          CSiedlerMainWindow_OnSetCursor);
S3RE_HOOK(0x0045b370, CSiedlerMainWindow_OnKey, OnKeyFn, Original_CSiedlerMainWindow_OnKey, CSiedlerMainWindow_OnKey);
S3RE_HOOK(0x0045b530, CSiedlerMainWindow_OnSysKey, OnSysKeyFn, Original_CSiedlerMainWindow_OnSysKey,
          CSiedlerMainWindow_OnSysKey);
S3RE_HOOK(0x0045b630, CSiedlerMainWindow_OnLButtonDown, Button5Fn, Original_CSiedlerMainWindow_OnLButtonDown,
          CSiedlerMainWindow_OnLButtonDown);
S3RE_HOOK(0x0045b850, CSiedlerMainWindow_OnLButtonUp, Button4Fn, Original_CSiedlerMainWindow_OnLButtonUp,
          CSiedlerMainWindow_OnLButtonUp);
S3RE_HOOK(0x0045ba50, CSiedlerMainWindow_OnRButtonDown, Button5Fn, Original_CSiedlerMainWindow_OnRButtonDown,
          CSiedlerMainWindow_OnRButtonDown);
S3RE_HOOK(0x0045bc70, CSiedlerMainWindow_OnRButtonUp, Button4Fn, Original_CSiedlerMainWindow_OnRButtonUp,
          CSiedlerMainWindow_OnRButtonUp);
S3RE_HOOK(0x0045c700, CSiedlerMainWindow_SetSoftwareCursor, SetSoftwareCursorFn,
          Original_CSiedlerMainWindow_SetSoftwareCursor, CSiedlerMainWindow_SetSoftwareCursor);

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// On a window buffer: the callees are recording stubs (Push records the
// message bytes the original writes: type, modifiers, byte 4 for keys, x,
// y), the imports scripted fakes (ClientToScreen sometimes fails, so
// ThrowWin32Error throws, caught with CatchGameException), DebugLog and slot
// 28 record. Compared: EAX (where used), the buffer, the log, the stub
// calls, the exception.

namespace {

struct InputScript {
    test::Rng rng{1};
    std::vector<std::uint32_t> log;
};
InputScript* g_input = nullptr;

std::uint32_t __stdcall FakeMessagePos() {
    g_input->log.push_back(0x9050u);
    return g_input->rng.Next32();
}
std::int32_t __stdcall FakeShowCursor(std::int32_t show) {
    g_input->log.insert(g_input->log.end(), {0x5c0u, static_cast<std::uint32_t>(show)});
    return static_cast<std::int32_t>(g_input->rng.Below(5)) - 2;
}
void* __stdcall FakeSetCursor(void* cursor) {
    g_input->log.insert(g_input->log.end(), {0x5e7u, AddressOf(cursor)});
    return nullptr;
}
std::int32_t __stdcall FakeClientToScreen(void* window, void* point) {
    auto* p = static_cast<POINT*>(point);
    g_input->log.insert(g_input->log.end(), {0xc25u, AddressOf(window), static_cast<std::uint32_t>(p->x),
                                             static_cast<std::uint32_t>(p->y)});
    if (g_input->rng.Chance(1, 6)) {
        return 0;
    }
    p->x += static_cast<LONG>(g_input->rng.Below(2000));
    p->y += static_cast<LONG>(g_input->rng.Below(1500));
    return 1;
}
std::uint32_t __stdcall FakeInputLastError() {
    g_input->log.push_back(0x1a5u);
    return 1400;
}
void __cdecl FakeInputLog(const char* format, std::uint32_t value) {
    g_input->log.insert(g_input->log.end(), {0x109u, static_cast<std::uint32_t>(format[3]), value});
}
std::uint32_t __fastcall FakeRestoreCursor(void*, void*, std::uint32_t hwnd, std::uint32_t value) {
    g_input->log.insert(g_input->log.end(), {0x2800u, hwnd, value});
    return 0x28;
}
std::uintptr_t g_inputVtable[29] = {};

struct InputOutcome {
    std::uint32_t eax = 0;
    std::vector<std::uint8_t> image;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
    test::CaughtException caught;
};

struct InputFunctions {
    OnDestroyFn destroy;
    OnActivateAppFn activate;
    OnSetCursorFn setCursor;
    OnKeyFn key;
    OnSysKeyFn sysKey;
    Button5Fn lDown;
    Button4Fn lUp;
    Button5Fn rDown;
    Button4Fn rUp;
    SetSoftwareCursorFn software;
};

std::uint32_t RunInputCase(const InputFunctions& f, std::uint32_t which, Self* self, const std::uint32_t* a) {
    switch (which) {
    case 0:
        return f.destroy(self, nullptr, a[0]);
    case 1:
        return f.activate(self, nullptr, a[0], a[1], a[2]);
    case 2:
        return f.setCursor(self, nullptr, a[0], a[1], a[2], a[3]);
    case 3:
        f.key(self, nullptr, a[0], a[1], a[2], a[3], a[4]);
        return 0;
    case 4:
        return f.sysKey(self, nullptr, a[0], a[1], a[2], a[3], a[4]);
    case 5:
        f.lDown(self, nullptr, a[0], a[1], a[2], a[3], a[4]);
        return 0;
    case 6:
        f.lUp(self, nullptr, a[0], a[2], a[3], a[4]);
        return 0;
    case 7:
        f.rDown(self, nullptr, a[0], a[1], a[2], a[3], a[4]);
        return 0;
    case 8:
        f.rUp(self, nullptr, a[0], a[2], a[3], a[4]);
        return 0;
    default:
        return f.software(self, nullptr, a[0], a[1]);
    }
}

std::uint32_t RunInputGuarded(const InputFunctions& f, std::uint32_t which, Self* self, const std::uint32_t* a,
                              test::CaughtException* caught) {
    __try {
        return RunInputCase(f, which, self, a);
    } __except (test::CatchGameException(GetExceptionInformation(), caught)) {
        return 0xdead;
    }
}

template <typename T>
void PatchSlot(const GameGlobal<T>& slot, T fake) {
    test::PatchBytes(slot.address(), &fake, sizeof(fake));
}

InputOutcome RunInput(const std::vector<std::uint8_t>& start, std::uint32_t which, const std::uint32_t* args,
                      std::uint64_t seed, const InputFunctions& f) {
    InputOutcome out;
    out.image = start;
    InputScript script;
    script.rng = test::Rng(seed);
    g_input = &script;
    auto* self = reinterpret_cast<Self*>(out.image.data());
    g_inputVtable[kSlotRestoreCursor] = reinterpret_cast<std::uintptr_t>(&FakeRestoreCursor);
    self->vtable = AddressOf(g_inputVtable);
    PatchSlot(g_importGetMessagePos, &FakeMessagePos);
    PatchSlot(g_importShowCursor, &FakeShowCursor);
    PatchSlot(g_importSetCursor, &FakeSetCursor);
    PatchSlot(g_importClientToScreen, &FakeClientToScreen);
    PatchSlot(g_importGetLastError, &FakeInputLastError);
    {
        test::ScopedJump log(kDebugLog, reinterpret_cast<const void*>(&FakeInputLog));
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(out.image.data()));
        std::vector<std::uint32_t>* logVector = &script.log;
        stubs.Install<3, kMessageQueuePush>([logVector](CGameData*, std::uint32_t, const std::uint32_t* a) {
            const auto* bytes = reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(a[0]));
            std::uint32_t xy;
            std::memcpy(&xy, bytes + 8, 4);
            logVector->insert(logVector->end(), {0x9054u, bytes[0], bytes[1],
                                                 bytes[0] <= 2 ? bytes[4] : 0u, xy, a[1], a[2] & 0xff});
            return 0x9054u;
        });
        stubs.Install<1, kMainWindowOnDestroy>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0xde5u; });
        stubs.Install<3, kDirectXOnActivateApp>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0xac7u; });
        stubs.Install<4, kGameMainWindowProc>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x3a0cu; });
        stubs.Install<0, kDIAcquire>();
        stubs.Install<0, kDIUnacquire>();
        stubs.Install<0, kClipOnRightDown>();
        stubs.Install<0, kClipOnRightUp>();
        stubs.Install<0, kEventSet>([](CGameData*, std::uint32_t, const std::uint32_t*) { return 0x5e75u; });
        out.eax = RunInputGuarded(f, which, self, args, &out.caught);
        out.calls = stubs.Take();
    }
    const auto base = reinterpret_cast<std::uintptr_t>(out.image.data());
    for (test::StubCall& call : out.calls) {
        if (call.self >= out.image.size()) {
            call.self = static_cast<std::uint32_t>(base + call.self);  // an absolute ECX (outside the buffer)
        }
        if (call.callee == kMessageQueuePush) {
            call.args[0] = 0;  // the message (a stack local; its bytes are in the log)
            call.args[2] &= 0xff;  // the signal byte (the original pushes a whole register)
        }
    }
    for (std::uintptr_t slot : {g_importGetLastError.address(), g_importClientToScreen.address(),
                                g_importSetCursor.address(), g_importShowCursor.address(),
                                g_importGetMessagePos.address()}) {
        test::UnpatchBytes(slot);
    }
    self->vtable = 0;
    out.log = std::move(script.log);
    g_input = nullptr;
    return out;
}

int CompareInput(test::Context& ctx, const InputFunctions& f, int cases) {
    const InputFunctions original{Original_CSiedlerMainWindow_OnDestroy,     Original_CSiedlerMainWindow_OnActivateApp,
                                  Original_CSiedlerMainWindow_OnSetCursor,   Original_CSiedlerMainWindow_OnKey,
                                  Original_CSiedlerMainWindow_OnSysKey,      Original_CSiedlerMainWindow_OnLButtonDown,
                                  Original_CSiedlerMainWindow_OnLButtonUp,   Original_CSiedlerMainWindow_OnRButtonDown,
                                  Original_CSiedlerMainWindow_OnRButtonUp,
                                  Original_CSiedlerMainWindow_SetSoftwareCursor};
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        std::vector<std::uint8_t> start(sizeof(CSiedlerMainWindowFields));
        rng.Fill(start.data(), start.size());
        auto* window = reinterpret_cast<Self*>(start.data());
        window->active = static_cast<std::uint8_t>(rng.Chance(3, 4) ? 1 + rng.Below(2) * 0x7f : 0);
        window->mouse_mode = rng.Chance(1, 2) ? 1 : rng.Below(3);
        window->unk30 = static_cast<std::uint8_t>(rng.Chance(1, 2) ? 0 : 1);
        window->cursor_hidden = static_cast<std::uint8_t>(rng.Below(2));
        if (rng.Chance(1, 3)) {
            window->mouse = 0;
        }
        const std::uint32_t which = rng.Below(10);
        std::uint32_t args[5];
        for (std::uint32_t& a : args) {
            a = rng.Next32();
        }
        if (rng.Chance(1, 2)) {
            args[1] = 0x10 + rng.Below(4);  // a modifier key (or the next one)
        }
        if (rng.Chance(1, 2)) {
            args[which == 9 ? 1 : 2] = rng.Below(2);
        }
        if (which == 5 || which == 7) {
            args[1] = rng.Chance(1, 2) ? 0 : rng.Next32();
        }
        const std::uint64_t seed = rng.Next64();
        const InputOutcome expected = RunInput(start, which, args, seed, original);
        const InputOutcome actual = RunInput(start, which, args, seed, f);
        const bool eaxUsed = which <= 2 || which == 4 || which == 9;
        bool same = !eaxUsed || S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same = S3RE_EXPECT(expected.image == actual.image) && same;
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        same = S3RE_EXPECT(expected.calls == actual.calls) && same;
        same = S3RE_EXPECT(expected.caught == actual.caught) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: function %u", i, which);
            for (const auto* calls : {&expected.calls, &actual.calls}) {
                for (const test::StubCall& call : *calls) {
                    ctx.Fail(__FILE__, __LINE__, "    call %08x self %08x args %08x %08x %08x", call.callee,
                             call.self, call.args[0], call.args[1], call.args[2]);
                }
                ctx.Fail(__FILE__, __LINE__, "    --");
            }
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: a double click counts in every mouse mode.
void __fastcall WrongLButtonDown(Self* self, void*, std::uint32_t hwnd, std::uint32_t doubleClick, std::uint32_t x,
                                 std::uint32_t y, std::uint32_t) {
    if (self->active != 0) {
        PushScreenPoint(self, doubleClick != 0 ? input::kLeftDown + 1 : input::kLeftDown, hwnd, x, y,
                        kLineLButtonDown);
    }
}

// Wrong: Ctrl and Alt swapped.
void __fastcall WrongKey(Self* self, void* edx, std::uint32_t hwnd, std::uint32_t vk, std::uint32_t down,
                         std::uint32_t a, std::uint32_t b) {
    const std::uint32_t swapped = vk == kVkControl ? kVkMenu : (vk == kVkMenu ? kVkControl : vk);
    CSiedlerMainWindow_OnKey(self, edx, hwnd, swapped, down, a, b);
}

}  // namespace

S3RE_TEST(MainWindowInput_MatchOriginal) {
    CompareInput(ctx,
                 {CSiedlerMainWindow_OnDestroy, CSiedlerMainWindow_OnActivateApp, CSiedlerMainWindow_OnSetCursor,
                  CSiedlerMainWindow_OnKey, CSiedlerMainWindow_OnSysKey, CSiedlerMainWindow_OnLButtonDown,
                  CSiedlerMainWindow_OnLButtonUp, CSiedlerMainWindow_OnRButtonDown, CSiedlerMainWindow_OnRButtonUp,
                  CSiedlerMainWindow_SetSoftwareCursor},
                 4000);
}

S3RE_TEST(MainWindowInput_ComparisonDetectsWrongImplementation) {
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareInput(probe,
                             {CSiedlerMainWindow_OnDestroy, CSiedlerMainWindow_OnActivateApp,
                              CSiedlerMainWindow_OnSetCursor, WrongKey, CSiedlerMainWindow_OnSysKey, WrongLButtonDown,
                              CSiedlerMainWindow_OnLButtonUp, CSiedlerMainWindow_OnRButtonDown,
                              CSiedlerMainWindow_OnRButtonUp, CSiedlerMainWindow_SetSoftwareCursor},
                             800) > 0);
}

}  // namespace s3re::game
