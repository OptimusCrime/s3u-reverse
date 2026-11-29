// Members of the game's main window (CSiedlerMainWindow, layout in
// main_window_layout.h; Dirk\mainwindow.cpp): the window procedure's outer
// part, closing, and the input handlers that turn non-client mouse
// messages, MCI notifications and DirectInput mouse data into input
// messages on the console queue (MessageQueue::Push 0x4309c0 with 5 dwords
// and the window's signal byte +0x25). All thiscall; each handler posts only
// while the window is active (+0x1c), with the modifier keys +0x14 as the
// message's byte 1. Slots: which window message reaches which slot is
// decided by vf30 0x45c860 (the message switch).
//
// CSiedlerMainWindow::WindowProc (0x0045c820; slot 3): (hwnd, message,
//   wParam, lParam) ret 0x10 -> slot 30's result: g_windowProcMessage
//   (0x7a8dd4) = message and g_windowProcDepth (0x7a8dd0) + 1 around the
//   call of slot 30 with the same arguments. Was CSiedlerMainWindow::vf03.
// CSiedlerMainWindow::OnClose (0x0045c2c0; slot 6, WM_CLOSE): (hwnd) ret
//   4: in mouse mode 1 while inactive only +0x24 = 1 (EAX 1); otherwise
//   slot 3 of the console thread +8, CConsoleThread::ReleaseDirectDraw on
//   it and DirectX::CGameMainWindow::OnClose 0x5b5dc0 (EAX: its). Was
//   CSiedlerMainWindow::vf06.
// CSiedlerMainWindow::OnNcMouseMove (0x0045c200; slot 19, WM_NCMOUSEMOVE):
//   (hwnd, x, y, wParam) ret 0x10: with a software cursor (+0x40), in a try
//   block Dirk::CMouseSurface::SetPosition 0x4691e0 (x, y), whose catch
//   (DirectX::CDirectDrawException*) deletes the exception and calls slot
//   29 (hwnd, 0) (the cursor falls back to Windows'); then message 0x16 (x,
//   y). Its code after the try block is the row 0x45c26a. Was
//   CSiedlerMainWindow::vf19.
// CSiedlerMainWindow::OnNcLButtonDown (0x0045c0a0; slot 20, WM_NCLBUTTONDOWN
//   and WM_NCLBUTTONDBLCLK): (hwnd, doubleClick, x, y, wParam) ret 0x14:
//   message 0x10 (0x11 for a double click) (x, y). Was CSiedlerMainWindow::vf20.
// CSiedlerMainWindow::OnNcLButtonUp (0x0045c0f0; slot 21): (hwnd, x, y,
//   wParam) ret 0x10: message 0x12. Was CSiedlerMainWindow::vf21.
// CSiedlerMainWindow::OnNcRButtonDown (0x0045c140; slot 22, also the double
//   click): (hwnd, doubleClick, x, y, wParam) ret 0x14: message 0x13 (0x14),
//   then in mouse mode 1 ClipCursorToPoint 0x45cf20. Was CSiedlerMainWindow::vf22.
// CSiedlerMainWindow::OnNcRButtonUp (0x0045c1a0; slot 23): (hwnd, x, y,
//   wParam) ret 0x10: message 0x15, then in mouse mode 1 ReleaseCursorClip 0x45d2a0.
//   Was CSiedlerMainWindow::vf23.
// CSiedlerMainWindow::OnMciNotify (0x0045c350; slot 27, MM_MCINOTIFY
//   0x3b9): (hwnd, flags, device) ret 0xc: message 0x20 with byte 2 = the
//   flags (no modifiers, no position). Was CSiedlerMainWindow::vf27.
// CSiedlerMainWindow::PostMouseDelta (0x0045cea0): (dx, dy, post) ret 0xc:
//   while active, adds dx/dy to +0x34/+0x38; with `post` (a byte) and a
//   movement, message 0x17 with the two sums (as words), then both 0. Was
//   Window_sub_45cea0.
// CSiedlerMainWindow::FlushMouseDelta (0x0045ce90): () PostMouseDelta(0, 0,
//   1). Was Window_sub_45ce90.
// CSiedlerMainWindow::OnMouseData (0x0045ce10): (const DIDEVICEOBJECTDATA*
//   data) ret 4: by data->dwOfs: 0 (DIMOFS_X) -> PostMouseDelta(dwData, 0,
//   0), 4 (DIMOFS_Y) -> PostMouseDelta(0, dwData, 0), 8 (the wheel) and
//   12..15 (the buttons) nothing, anything else the mainwindow.cpp assert
//   "Unexpected device data" (line 0x39a). Callers: the console thread's
//   mouse loop (App_sub_404889, with FlushMouseDelta after each batch). Was
//   Window_sub_45ce10.
//
// Known difference: the input message's bytes the original never writes
// (3..7, 0x0c..0x13; byte 2 except for 0x20; for 0x20 all but 0 and 2) are
// its stack leftovers; ours
// are 0. Push copies them into the queue; the readers of these message
// types read type, modifiers, value, x and y.

#include "game/framework/main_window_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "test/callee_stub.h"
#include "test/difftest.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uintptr_t kMessageQueuePush = 0x004309c0;       // MessageQueue::Push (verified)
constexpr std::uintptr_t kReleaseDirectDraw = 0x00405b40;      // CConsoleThread::ReleaseDirectDraw (ours)
constexpr std::uintptr_t kGameMainWindowOnClose = 0x005b5dc0;  // DirectX::CGameMainWindow::OnClose
constexpr std::uintptr_t kMouseSurfaceSetPosition = 0x004691e0;  // Dirk::CMouseSurface::SetPosition
constexpr std::uintptr_t kClipOnRightDown = 0x0045cf20;        // CSiedlerMainWindow::ClipCursorToPoint (ours)
constexpr std::uintptr_t kClipOnRightUp = 0x0045d2a0;          // CSiedlerMainWindow::ReleaseCursorClip (ours)
constexpr std::uintptr_t kPostMouseDelta = 0x0045cea0;         // CSiedlerMainWindow::PostMouseDelta (ours)
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // Win32::ThrowAssertmentFailed (verified)

constexpr std::uint32_t kMessageDwords = sizeof(InputMessage) / 4;
constexpr std::uint32_t kSlotDispatch = 30;          // vf30: the message switch
constexpr std::uint32_t kSlotSoftwareCursorOff = 29; // vf29 (hwnd, 0)
constexpr std::uint32_t kThreadSlot3 = 3;            // the console thread's slot 3 (OnClose calls it first)
constexpr std::uint32_t kMouseModeClip = 1;
constexpr std::int32_t kUnexpectedDataLine = 0x39a;
constexpr char kDirectDrawExceptionName[] = ".PAVCDirectDrawException@DirectX@@";

// The input message types.
namespace input {
constexpr std::uint8_t kLeftDown = 0x10;   // + 1 for a double click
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

template <typename... Args>
std::uint32_t CallThis(std::uintptr_t address, std::uint32_t self, Args... args) {
    using Fn = std::uint32_t(__fastcall*)(std::uint32_t, void*, decltype(static_cast<std::uint32_t>(args))...);
    return reinterpret_cast<Fn>(address)(self, nullptr, static_cast<std::uint32_t>(args)...);
}

std::uint32_t AddressOf(const void* p) {
    return static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(p));
}

template <typename... Args>
std::uint32_t CallVirtual(std::uint32_t object, std::uint32_t slot, Args... args) {
    const auto* vtable = *reinterpret_cast<const std::uint32_t* const*>(static_cast<std::uintptr_t>(object));
    return CallThis(vtable[slot], object, args...);
}

// Posts an input message to the console queue (when the window is active).
void Post(const CSiedlerMainWindowFields* self, InputMessage& message) {
    message.modifiers = self->modifiers;
    CallThis(kMessageQueuePush, self->console_queue, AddressOf(&message), kMessageDwords, self->signal_queue);
}

void PostAt(const CSiedlerMainWindowFields* self, std::uint8_t type, std::uint32_t x, std::uint32_t y) {
    InputMessage message{};
    message.type = type;
    message.x = static_cast<std::int16_t>(x);
    message.y = static_cast<std::int16_t>(y);
    Post(self, message);
}

int DirectDrawExceptionFilter(const EXCEPTION_RECORD* record, void** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCDirectDrawExceptionPointer, kDirectDrawExceptionName);
    if (!match.matched) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    *caught = match.object;
    return EXCEPTION_EXECUTE_HANDLER;
}

// 0x45c22d..0x45c267: try { SetPosition(x, y) } catch (CDirectDrawException* e) { delete e; slot 29 (hwnd, 0) }
void MoveSoftwareCursor(CSiedlerMainWindowFields* self, std::uint32_t hwnd, std::uint32_t x, std::uint32_t y) {
    void* caught = nullptr;
    __try {
        CallThis(kMouseSurfaceSetPosition, self->mouse_surface, x, y);
    } __except (DirectDrawExceptionFilter(GetExceptionInformation()->ExceptionRecord, &caught)) {
        msvc6::DeleteCaughtException(caught);
        CallVirtual(AddressOf(self), kSlotSoftwareCursorOff, hwnd, 0);
    }
}

}  // namespace

// Purpose: The main window's window procedure: notes the message and the
// nesting depth for the time the message switch handles it.
std::uint32_t __fastcall CSiedlerMainWindow_WindowProc(CSiedlerMainWindowFields* self, void*, std::uint32_t hwnd,
                                                       std::uint32_t message, std::uint32_t wParam,
                                                       std::uint32_t lParam) {
    const std::uint32_t depth = g_windowProcDepth.get() + 1;
    g_windowProcMessage.get() = message;
    g_windowProcDepth.get() = depth;
    const std::uint32_t result = CallVirtual(AddressOf(self), kSlotDispatch, hwnd, message, wParam, lParam);
    --g_windowProcDepth.get();
    return result;
}

// Purpose: Closing the main window: shuts the game's display down and
// closes, unless the window is inactive with the clipped mouse (then it
// only notes the request).
std::uint32_t __fastcall CSiedlerMainWindow_OnClose(CSiedlerMainWindowFields* self, void*, std::uint32_t hwnd) {
    if (self->mouse_mode == kMouseModeClip && self->active == 0) {
        self->close_pending = 1;
        return 1;
    }
    CallVirtual(self->console_thread, kThreadSlot3);
    CallThis(kReleaseDirectDraw, self->console_thread);
    return CallThis(kGameMainWindowOnClose, AddressOf(self), hwnd);
}

// Purpose: The mouse moved over the window's frame: moves the software
// cursor and posts a mouse-move input message.
void __fastcall CSiedlerMainWindow_OnNcMouseMove(CSiedlerMainWindowFields* self, void*, std::uint32_t hwnd,
                                                 std::uint32_t x, std::uint32_t y, std::uint32_t) {
    if (self->mouse_surface != 0) {
        MoveSoftwareCursor(self, hwnd, x, y);
    }
    if (self->active != 0) {
        PostAt(self, input::kMouseMove, x, y);
    }
}

// Purpose: The left mouse button went down (or double-clicked) over the
// window's frame: posts the input message.
void __fastcall CSiedlerMainWindow_OnNcLButtonDown(CSiedlerMainWindowFields* self, void*, std::uint32_t,
                                                   std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y,
                                                   std::uint32_t) {
    if (self->active != 0) {
        PostAt(self, static_cast<std::uint8_t>(input::kLeftDown + (doubleClick != 0 ? 1 : 0)), x, y);
    }
}

// Purpose: The left mouse button went up over the window's frame.
void __fastcall CSiedlerMainWindow_OnNcLButtonUp(CSiedlerMainWindowFields* self, void*, std::uint32_t, std::uint32_t x,
                                                 std::uint32_t y, std::uint32_t) {
    if (self->active != 0) {
        PostAt(self, input::kLeftUp, x, y);
    }
}

// Purpose: The right mouse button went down (or double-clicked) over the
// window's frame; with the clipped mouse also the clipping code.
void __fastcall CSiedlerMainWindow_OnNcRButtonDown(CSiedlerMainWindowFields* self, void*, std::uint32_t,
                                                   std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y,
                                                   std::uint32_t) {
    if (self->active == 0) {
        return;
    }
    PostAt(self, static_cast<std::uint8_t>(input::kRightDown + (doubleClick != 0 ? 1 : 0)), x, y);
    if (self->mouse_mode == kMouseModeClip) {
        CallThis(kClipOnRightDown, AddressOf(self));
    }
}

// Purpose: The right mouse button went up over the window's frame; with the
// clipped mouse also the clipping code.
void __fastcall CSiedlerMainWindow_OnNcRButtonUp(CSiedlerMainWindowFields* self, void*, std::uint32_t, std::uint32_t x,
                                                 std::uint32_t y, std::uint32_t) {
    if (self->active == 0) {
        return;
    }
    PostAt(self, input::kRightUp, x, y);
    if (self->mouse_mode == kMouseModeClip) {
        CallThis(kClipOnRightUp, AddressOf(self));
    }
}

// Purpose: An MCI notification (probably the CD music track ended): posts
// it as an input message.
void __fastcall CSiedlerMainWindow_OnMciNotify(CSiedlerMainWindowFields* self, void*, std::uint32_t,
                                               std::uint32_t flags, std::uint32_t) {
    if (self->active == 0) {
        return;
    }
    InputMessage message{};  // (only type and value: no modifiers, no position)
    message.type = input::kMciNotify;
    message.value = static_cast<std::uint8_t>(flags);
    CallThis(kMessageQueuePush, self->console_queue, AddressOf(&message), kMessageDwords, self->signal_queue);
}

// Purpose: Collects the DirectInput mouse movement and, when asked, posts
// what was collected as one input message.
void __fastcall CSiedlerMainWindow_PostMouseDelta(CSiedlerMainWindowFields* self, void*, std::int32_t dx,
                                                  std::int32_t dy, std::uint32_t post) {
    if (self->active == 0) {
        return;
    }
    self->mouse_dx += dx;
    self->mouse_dy += dy;
    if ((post & 0xff) == 0 || (self->mouse_dy == 0 && self->mouse_dx == 0)) {
        return;
    }
    PostAt(self, input::kMouseDelta, static_cast<std::uint32_t>(self->mouse_dx),
           static_cast<std::uint32_t>(self->mouse_dy));
    self->mouse_dx = 0;
    self->mouse_dy = 0;
}

// Purpose: Posts the mouse movement collected so far.
void __fastcall CSiedlerMainWindow_FlushMouseDelta(CSiedlerMainWindowFields* self, void*) {
    CallThis(kPostMouseDelta, AddressOf(self), 0, 0, 1);
}

// Purpose: One record of the DirectInput mouse's buffered data: the X and
// Y movements are collected, the wheel and the buttons ignored.
void __fastcall CSiedlerMainWindow_OnMouseData(CSiedlerMainWindowFields* self, void*, const std::uint32_t* data) {
    const std::uint32_t offset = data[0];
    const std::uint32_t value = data[1];
    if (offset == kOffsetX) {
        CallThis(kPostMouseDelta, AddressOf(self), value, 0, 0);
    } else if (offset == kOffsetY) {
        CallThis(kPostMouseDelta, AddressOf(self), 0, value, 0);
    } else if (offset == kOffsetWheel || (offset >= kOffsetButton0 && offset <= kOffsetButton3)) {
        // nothing
    } else {
        using ThrowFn = void(__fastcall*)(const char* expression, const char* file, std::int32_t line);
        reinterpret_cast<ThrowFn>(kThrowAssertmentFailed)(texts::kUnexpectedDeviceData, texts::kMainWindowFile,
                                                          kUnexpectedDataLine);
    }
}

using WindowProcFn = std::uint32_t(__fastcall*)(CSiedlerMainWindowFields*, void*, std::uint32_t, std::uint32_t,
                                                std::uint32_t, std::uint32_t);
using OnCloseFn = std::uint32_t(__fastcall*)(CSiedlerMainWindowFields*, void*, std::uint32_t);
using Handler4Fn = void(__fastcall*)(CSiedlerMainWindowFields*, void*, std::uint32_t, std::uint32_t, std::uint32_t,
                                     std::uint32_t);
using Handler5Fn = void(__fastcall*)(CSiedlerMainWindowFields*, void*, std::uint32_t, std::uint32_t, std::uint32_t,
                                     std::uint32_t, std::uint32_t);
using Handler3Fn = void(__fastcall*)(CSiedlerMainWindowFields*, void*, std::uint32_t, std::uint32_t, std::uint32_t);
using DeltaFn = void(__fastcall*)(CSiedlerMainWindowFields*, void*, std::int32_t, std::int32_t, std::uint32_t);
using FlushFn = void(__fastcall*)(CSiedlerMainWindowFields*, void*);
using MouseDataFn = void(__fastcall*)(CSiedlerMainWindowFields*, void*, const std::uint32_t*);

S3RE_HOOK(0x0045c820, CSiedlerMainWindow_WindowProc, WindowProcFn, Original_CSiedlerMainWindow_WindowProc,
          CSiedlerMainWindow_WindowProc);
S3RE_HOOK(0x0045c2c0, CSiedlerMainWindow_OnClose, OnCloseFn, Original_CSiedlerMainWindow_OnClose,
          CSiedlerMainWindow_OnClose);
S3RE_HOOK(0x0045c200, CSiedlerMainWindow_OnNcMouseMove, Handler4Fn, Original_CSiedlerMainWindow_OnNcMouseMove,
          CSiedlerMainWindow_OnNcMouseMove);
S3RE_HOOK(0x0045c0a0, CSiedlerMainWindow_OnNcLButtonDown, Handler5Fn, Original_CSiedlerMainWindow_OnNcLButtonDown,
          CSiedlerMainWindow_OnNcLButtonDown);
S3RE_HOOK(0x0045c0f0, CSiedlerMainWindow_OnNcLButtonUp, Handler4Fn, Original_CSiedlerMainWindow_OnNcLButtonUp,
          CSiedlerMainWindow_OnNcLButtonUp);
S3RE_HOOK(0x0045c140, CSiedlerMainWindow_OnNcRButtonDown, Handler5Fn, Original_CSiedlerMainWindow_OnNcRButtonDown,
          CSiedlerMainWindow_OnNcRButtonDown);
S3RE_HOOK(0x0045c1a0, CSiedlerMainWindow_OnNcRButtonUp, Handler4Fn, Original_CSiedlerMainWindow_OnNcRButtonUp,
          CSiedlerMainWindow_OnNcRButtonUp);
S3RE_HOOK(0x0045c350, CSiedlerMainWindow_OnMciNotify, Handler3Fn, Original_CSiedlerMainWindow_OnMciNotify,
          CSiedlerMainWindow_OnMciNotify);
S3RE_HOOK(0x0045cea0, CSiedlerMainWindow_PostMouseDelta, DeltaFn, Original_CSiedlerMainWindow_PostMouseDelta,
          CSiedlerMainWindow_PostMouseDelta);
S3RE_HOOK(0x0045ce90, CSiedlerMainWindow_FlushMouseDelta, FlushFn, Original_CSiedlerMainWindow_FlushMouseDelta,
          CSiedlerMainWindow_FlushMouseDelta);
S3RE_HOOK(0x0045ce10, CSiedlerMainWindow_OnMouseData, MouseDataFn, Original_CSiedlerMainWindow_OnMouseData,
          CSiedlerMainWindow_OnMouseData);

// ---------------------------------------------------------------------------
// Tests
// ---------------------------------------------------------------------------
//
// Every member on a fake window: a buffer with a recording fake vtable
// (slots 29 and 30), a fake console thread (slot 3), random fields; the
// callees are recording stubs: MessageQueue::Push records the message
// bytes the original writes (see the file comment) and the signal byte,
// SetPosition sometimes throws a real CDirectDrawException (both catch it),
// PostMouseDelta is stubbed for OnMouseData and FlushMouseDelta. Compared:
// the buffer, the globals, EAX, the stub calls and the fake calls in order.

namespace {

constexpr std::size_t kWindowBytes = 0x100;
constexpr std::uint32_t kThreadObject = 0xc0;  // the fake console thread inside the buffer
constexpr std::uintptr_t kTestPostMouseDelta = 0x0045cea0;

std::vector<std::uint32_t>* g_windowLog = nullptr;
std::uintptr_t g_windowBase = 0;

std::uint32_t RelWindow(std::uintptr_t p) {
    return static_cast<std::uint32_t>(p - g_windowBase);
}

std::uint32_t __fastcall FakeThreadSlot3(std::uintptr_t self, void*) {
    g_windowLog->insert(g_windowLog->end(), {0x7303u, RelWindow(self)});
    return 0x7303;
}
std::uint32_t __fastcall FakeCursorOff(std::uintptr_t self, void*, std::uint32_t hwnd, std::uint32_t flag) {
    g_windowLog->insert(g_windowLog->end(), {0x2900u, RelWindow(self), hwnd, flag});
    return 0x2900;
}
std::uint32_t __fastcall FakeDispatch(std::uintptr_t self, void*, std::uint32_t hwnd, std::uint32_t message,
                                      std::uint32_t wParam, std::uint32_t lParam) {
    g_windowLog->insert(g_windowLog->end(), {0x3000u, RelWindow(self), hwnd, message, wParam, lParam,
                                             g_windowProcDepth.get(), g_windowProcMessage.get()});
    return 0x30000000u ^ message;
}

std::uintptr_t g_fakeWindowVtable[31] = {};
std::uintptr_t g_fakeThreadVtable[4] = {};

void ThrowFromSetPosition() {
    void* block = msvc6::GameOperatorNew(0x20);
    using ConstructFn = void*(__fastcall*)(void* self, void* edx, std::int32_t hr, const char* where,
                                           std::uint32_t flag);
    void* exception = reinterpret_cast<ConstructFn>(0x005be180)(block, nullptr, static_cast<std::int32_t>(0x80004005),
                                                                 texts::kUnexpectedDeviceData.c_str(), 1);
    using ThrowFn = void(__stdcall*)(void* object, const void* info);
    constexpr std::uintptr_t kCxxThrowException = 0x0061f027;
    reinterpret_cast<ThrowFn>(kCxxThrowException)(&exception,
                                                  reinterpret_cast<const void*>(throw_info::kDirectDrawException));
}

struct WindowOutcome {
    std::uint32_t eax = 0;
    std::vector<std::uint8_t> image;
    std::vector<std::uint32_t> log;
    std::vector<test::StubCall> calls;
    std::uint32_t depth = 0;
    std::uint32_t message = 0;
};

using WindowCall = std::function<std::uint32_t(CSiedlerMainWindowFields* window)>;

WindowOutcome RunWindow(const std::vector<std::uint8_t>& start, bool throwInSetPosition, bool stubDelta,
                        const WindowCall& call) {
    WindowOutcome out;
    out.image = start;
    std::uint8_t* image = out.image.data();
    g_windowBase = reinterpret_cast<std::uintptr_t>(image);
    g_windowLog = &out.log;
    g_fakeWindowVtable[kSlotSoftwareCursorOff] = reinterpret_cast<std::uintptr_t>(&FakeCursorOff);
    g_fakeWindowVtable[kSlotDispatch] = reinterpret_cast<std::uintptr_t>(&FakeDispatch);
    g_fakeThreadVtable[kThreadSlot3] = reinterpret_cast<std::uintptr_t>(&FakeThreadSlot3);
    auto* window = reinterpret_cast<CSiedlerMainWindowFields*>(image);
    window->vtable = AddressOf(g_fakeWindowVtable);
    window->console_thread = static_cast<std::uint32_t>(g_windowBase + kThreadObject);
    const std::uint32_t threadVtable = AddressOf(g_fakeThreadVtable);
    std::memcpy(image + kThreadObject, &threadVtable, 4);
    const std::uint32_t savedDepth = g_windowProcDepth.get();
    const std::uint32_t savedMessage = g_windowProcMessage.get();
    std::memcpy(&g_windowProcDepth.get(), image + 0xf8, 4);
    std::memcpy(&g_windowProcMessage.get(), image + 0xfc, 4);
    {
        test::CalleeStubs stubs;
        stubs.SetWorld(reinterpret_cast<CGameData*>(image));
        std::vector<std::uint32_t>* log = &out.log;
        stubs.Install<3, kMessageQueuePush>([log](CGameData*, std::uint32_t, const std::uint32_t* args) {
            const auto* message = reinterpret_cast<const std::uint8_t*>(static_cast<std::uintptr_t>(args[0]));
            std::uint32_t xy = 0;
            std::memcpy(&xy, message + 8, 4);
            if (message[0] == input::kMciNotify) {  // only type and value are written
                log->insert(log->end(), {0x9005u, message[0], message[2]});
            } else {
                log->insert(log->end(), {0x9005u, message[0], message[1], xy});
            }
            return 0u;
        });
        stubs.Install<0, kReleaseDirectDraw>();
        stubs.Install<1, kGameMainWindowOnClose>([](CGameData*, std::uint32_t, const std::uint32_t* args) {
            return args[0] ^ 0x5b5dc0u;
        });
        stubs.Install<2, kMouseSurfaceSetPosition>([throwInSetPosition](CGameData*, std::uint32_t,
                                                                        const std::uint32_t*) {
            if (throwInSetPosition) {
                ThrowFromSetPosition();
            }
            return 0u;
        });
        stubs.Install<0, kClipOnRightDown>();
        stubs.Install<0, kClipOnRightUp>();
        stubs.Install<1, kThrowAssertmentFailed>();
        if (stubDelta) {
            stubs.Install<3, kTestPostMouseDelta>();
        }
        out.eax = call(window);
        out.calls = stubs.Take();
    }
    for (test::StubCall& c : out.calls) {
        if (c.callee == kMessageQueuePush) {
            c.args[0] = 0;        // the message on each function's stack (its bytes are in the log)
            c.args[2] &= 0xffu;   // the signal byte (the original pushes the register it was loaded into)
        }
        const std::uintptr_t self = g_windowBase + c.self;
        if (self < g_windowBase || self >= g_windowBase + kWindowBytes) {
            c.self = static_cast<std::uint32_t>(self);  // outside the buffer (the queue, the cursor): absolute
        }
        if (c.callee == kThrowAssertmentFailed) {
            c.self = 0;  // ECX is a text in S3.EXE
        }
    }
    out.depth = g_windowProcDepth.get();
    out.message = g_windowProcMessage.get();
    g_windowProcDepth.get() = savedDepth;
    g_windowProcMessage.get() = savedMessage;
    // Pointers into the buffer relative to it.
    for (std::size_t at = 0; at + 4 <= kWindowBytes; at += 4) {
        std::uint32_t v = 0;
        std::memcpy(&v, image + at, 4);
        if (v >= g_windowBase && v < g_windowBase + kWindowBytes) {
            v = RelWindow(v);
            std::memcpy(image + at, &v, 4);
        }
    }
    g_windowLog = nullptr;
    return out;
}

struct WindowFunctions {
    WindowProcFn windowProc;
    OnCloseFn onClose;
    Handler4Fn ncMouseMove;
    Handler5Fn ncLButtonDown;
    Handler4Fn ncLButtonUp;
    Handler5Fn ncRButtonDown;
    Handler4Fn ncRButtonUp;
    Handler3Fn mciNotify;
    DeltaFn postMouseDelta;
    FlushFn flushMouseDelta;
    MouseDataFn onMouseData;
};

const WindowFunctions kOurWindowFunctions{
    &CSiedlerMainWindow_WindowProc,     &CSiedlerMainWindow_OnClose,         &CSiedlerMainWindow_OnNcMouseMove,
    &CSiedlerMainWindow_OnNcLButtonDown, &CSiedlerMainWindow_OnNcLButtonUp,   &CSiedlerMainWindow_OnNcRButtonDown,
    &CSiedlerMainWindow_OnNcRButtonUp,  &CSiedlerMainWindow_OnMciNotify,     &CSiedlerMainWindow_PostMouseDelta,
    &CSiedlerMainWindow_FlushMouseDelta, &CSiedlerMainWindow_OnMouseData};

int CompareWindow(test::Context& ctx, const WindowFunctions& candidate, int cases) {
    const WindowFunctions original{
        Original_CSiedlerMainWindow_WindowProc,     Original_CSiedlerMainWindow_OnClose,
        Original_CSiedlerMainWindow_OnNcMouseMove,  Original_CSiedlerMainWindow_OnNcLButtonDown,
        Original_CSiedlerMainWindow_OnNcLButtonUp,  Original_CSiedlerMainWindow_OnNcRButtonDown,
        Original_CSiedlerMainWindow_OnNcRButtonUp,  Original_CSiedlerMainWindow_OnMciNotify,
        Original_CSiedlerMainWindow_PostMouseDelta, Original_CSiedlerMainWindow_FlushMouseDelta,
        Original_CSiedlerMainWindow_OnMouseData};
    int failures = 0;
    for (int i = 0; i < cases; ++i) {
        test::Rng& rng = ctx.rng();
        std::vector<std::uint8_t> start(kWindowBytes);
        rng.Fill(start.data(), start.size());
        for (std::size_t at = 3; at < kWindowBytes; at += 4) {
            start[at] |= 0x80;  // no random dword looks like a pointer into either buffer
        }
        auto* fields = reinterpret_cast<CSiedlerMainWindowFields*>(start.data());
        fields->active = static_cast<std::uint8_t>(rng.Chance(1, 4) ? 0 : rng.Chance(1, 8) ? 0x80 : 1);
        fields->mouse_mode = rng.Chance(1, 2) ? 1 : rng.Below(3);
        fields->mouse_surface = rng.Chance(1, 2) ? 0 : 0x1234560;
        fields->mouse_dx = rng.Chance(1, 3) ? 0 : static_cast<std::int32_t>(rng.Below(5)) - 2;
        fields->mouse_dy = rng.Chance(1, 3) ? 0 : static_cast<std::int32_t>(rng.Below(5)) - 2;
        const std::uint32_t data[2] = {rng.Chance(3, 4) ? rng.Below(17) : rng.Next32(), rng.Next32()};
        const std::uint32_t a[5] = {rng.Next32(), rng.Chance(1, 2) ? rng.Below(2) : rng.Next32(), rng.Next32(),
                                    rng.Next32(), rng.Next32()};
        const std::int32_t dx = rng.Chance(1, 3) ? 0 : static_cast<std::int32_t>(rng.Below(7)) - 3;
        const std::int32_t dy = rng.Chance(1, 3) ? 0 : static_cast<std::int32_t>(rng.Below(7)) - 3;
        const std::uint32_t which = rng.Below(11);
        const bool throwInSetPosition = rng.Chance(1, 3);
        auto run = [&](const WindowFunctions& f) {
            return RunWindow(start, throwInSetPosition, which >= 9,
                             [&](CSiedlerMainWindowFields* w) -> std::uint32_t {
                                 switch (which) {
                                 case 0:
                                     return f.windowProc(w, nullptr, a[0], a[1], a[2], a[3]);
                                 case 1:
                                     return f.onClose(w, nullptr, a[0]);
                                 case 2:
                                     f.ncMouseMove(w, nullptr, a[0], a[2], a[3], a[4]);
                                     return 0;
                                 case 3:
                                     f.ncLButtonDown(w, nullptr, a[0], a[1], a[2], a[3], a[4]);
                                     return 0;
                                 case 4:
                                     f.ncLButtonUp(w, nullptr, a[0], a[2], a[3], a[4]);
                                     return 0;
                                 case 5:
                                     f.ncRButtonDown(w, nullptr, a[0], a[1], a[2], a[3], a[4]);
                                     return 0;
                                 case 6:
                                     f.ncRButtonUp(w, nullptr, a[0], a[2], a[3], a[4]);
                                     return 0;
                                 case 7:
                                     f.mciNotify(w, nullptr, a[0], a[2], a[3]);
                                     return 0;
                                 case 8:
                                     f.postMouseDelta(w, nullptr, dx, dy, a[1]);
                                     return 0;
                                 case 9:
                                     f.flushMouseDelta(w, nullptr);
                                     return 0;
                                 default:
                                     f.onMouseData(w, nullptr, data);
                                     return 0;
                                 }
                             });
        };
        const WindowOutcome expected = run(original);
        const WindowOutcome actual = run(candidate);
        bool same = S3RE_EXPECT_EQ(expected.eax, actual.eax);
        same = S3RE_EXPECT_MEM_EQ(expected.image.data(), actual.image.data(), kWindowBytes) && same;
        same = S3RE_EXPECT(expected.log == actual.log) && same;
        same = S3RE_EXPECT(expected.calls == actual.calls) && same;
        same = S3RE_EXPECT_EQ(expected.depth, actual.depth) && same;
        same = S3RE_EXPECT_EQ(expected.message, actual.message) && same;
        if (!same) {
            ctx.Fail(__FILE__, __LINE__, "  case %d: function %u, throw %d", i, which, throwInSetPosition ? 1 : 0);
            if (++failures > 3) {
                return failures;
            }
        }
    }
    return failures;
}

// Wrong: the right button's double click posts 0x13 too.
void __fastcall WrongNcRButtonDown(CSiedlerMainWindowFields* self, void* edx, std::uint32_t hwnd, std::uint32_t,
                                   std::uint32_t x, std::uint32_t y, std::uint32_t wParam) {
    CSiedlerMainWindow_OnNcRButtonDown(self, edx, hwnd, 0, x, y, wParam);
}

// Wrong: keeps the collected movement after posting it.
void __fastcall WrongPostMouseDelta(CSiedlerMainWindowFields* self, void* edx, std::int32_t dx, std::int32_t dy,
                                    std::uint32_t post) {
    const std::int32_t keepX = self->mouse_dx + dx;
    CSiedlerMainWindow_PostMouseDelta(self, edx, dx, dy, post);
    if (self->active != 0) {
        self->mouse_dx = keepX;
    }
}

}  // namespace

S3RE_TEST(MainWindow_MatchOriginal) {
    CompareWindow(ctx, kOurWindowFunctions, 3000);
}

S3RE_TEST(MainWindow_ComparisonDetectsWrongImplementation) {
    WindowFunctions wrong = kOurWindowFunctions;
    wrong.ncRButtonDown = &WrongNcRButtonDown;
    test::Context probe(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareWindow(probe, wrong, 600) > 0);
    WindowFunctions wrong2 = kOurWindowFunctions;
    wrong2.postMouseDelta = &WrongPostMouseDelta;
    test::Context probe2(ctx.name(), 1, /*quiet=*/true);
    S3RE_EXPECT(CompareWindow(probe2, wrong2, 600) > 0);
}

}  // namespace s3re::game
