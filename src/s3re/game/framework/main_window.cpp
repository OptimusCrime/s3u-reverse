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
// CSiedlerMainWindow::OnMessage (0x0045c860; slot 30, the message switch
//   that WindowProc calls; round 13, was vf30): (hwnd, message, wParam,
//   lParam) ret 0x10. Hands each message to its slot, with lParam split
//   into words: "x, y" are both words sign-extended, "lo, hi" both
//   zero-extended, "x, hi" the low word sign-extended and the high word
//   zero-extended. EAX 0 unless noted.
//     WM_ACTIVATEAPP 0x1c   slot 5 (hwnd, wParam, lParam)
//     WM_SETCURSOR 0x20     slot 9 (hwnd, wParam, lo, hi), EAX = its
//     WM_DISPLAYCHANGE 0x7e slot 26 (hwnd, wParam, lo, hi)
//     WM_NCPAINT 0x85       slot 24 (hwnd, wParam)
//     WM_NCACTIVATE 0x86    slot 25 (hwnd, wParam, 0, 0), EAX = its
//     WM_NCMOUSEMOVE 0xa0   slot 19 (hwnd, x, y, wParam)
//     WM_NCLBUTTONDOWN 0xa1 / DBLCLK 0xa3   slot 20 (hwnd, 0 / 1, x, y, wParam)
//     WM_NCLBUTTONUP 0xa2   slot 21 (hwnd, x, y, wParam)
//     WM_NCRBUTTONDOWN 0xa4 / DBLCLK 0xa6   slot 22 (hwnd, 0 / 1, x, y, wParam)
//     WM_NCRBUTTONUP 0xa5   slot 23 (hwnd, x, y, wParam)
//     WM_KEYDOWN 0x100 / UP 0x101           slot 11 (hwnd, wParam, 1 / 0, x, hi)
//     WM_CHAR 0x102         slot 12 (hwnd, wParam, the low word sign-extended)
//     WM_SYSKEYDOWN 0x104 / UP 0x105        slot 13 (hwnd, wParam, 1 / 0, x, hi)
//     WM_MOUSEMOVE 0x200    slot 18 (hwnd, x, y, wParam)
//     WM_LBUTTONDOWN 0x201 / DBLCLK 0x203   slot 14 (hwnd, 0 / 1, x, y, wParam)
//     WM_LBUTTONUP 0x202    slot 15 (hwnd, x, y, wParam)
//     WM_RBUTTONDOWN 0x204 / DBLCLK 0x206   slot 16 (hwnd, 0 / 1, x, y, wParam)
//     WM_RBUTTONUP 0x205    slot 17 (hwnd, x, y, wParam)
//     MM_MCINOTIFY 0x3b9    slot 27 (hwnd, wParam, lParam)
//     0x802 (WM_USER + 2)   slot 28 SetGameCursor (hwnd, wParam)
//     0x803                 slot 29 (hwnd, lParam)
//     0x804                 CConsoleThread::SetDisplayMode 0x405c80 on the
//                           console thread (+8) with wParam; EAX = its low byte
//     others                DirectX::CGameMainWindow::WindowProc 0x5b5ea0
//                           (called directly), EAX = its.
//
// Known difference: the input message's bytes the original never writes
// (3..7, 0x0c..0x13; byte 2 except for 0x20; for 0x20 all but 0 and 2) are
// its stack leftovers; ours
// are 0. Push copies them into the queue; the readers of these message
// types read type, modifiers, value, x and y.

#include "game/framework/direct_input.h"
#include "game/graphics/mouse_surface_layout.h"
#include "game/framework/main_window_layout.h"
#include "game/framework/win32_api_idioms.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "game/replacements.h"
#include "game/framework/console_thread_layout.h"
#include "game/framework/exceptions.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <functional>
#include <iterator>
#include <vector>

// Our replacements called here (S3RE_CALL, game/call.h).
// The functions called here.
namespace s3re::game {
struct MessageQueue;
}  // namespace s3re::game
namespace s3re::replay {
void __fastcall Hooked_MessageQueue_Push(s3re::game::MessageQueue* self, void* edx, const void* dwords, int count, int signal);  // 0x4309c0
}  // namespace s3re::replay

namespace s3re::msvc6 {
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall CSiedlerMainWindow_ClipCursorToPoint(CSiedlerMainWindow* self,
                                                     void*);  // framework/main_window_input.cpp
void __fastcall CSiedlerMainWindow_ReleaseCursorClip(CSiedlerMainWindow* self,
                                                     void*);  // framework/main_window_input.cpp
s3re::game::framework::CDirectDrawException* __fastcall DirectX_CDirectDrawException_Construct(s3re::game::framework::CDirectDrawException* self, void* /*edx*/, std::int32_t hr, const char* where,
                                                        std::uint32_t mostDerived);  // framework/directx_input.cpp

namespace {

S3RE_CODE_CONSTANT std::uintptr_t kMessageQueuePush = S3RE_CODE(0x004309c0, Hooked_MessageQueue_Push);       // MessageQueue::Push (verified)
constexpr std::uintptr_t kReleaseDirectDraw = 0x00405b40;      // CConsoleThread::ReleaseDirectDraw (ours)
constexpr std::uintptr_t kGameMainWindowOnClose = 0x005b5dc0;  // DirectX::CGameMainWindow::OnClose
constexpr std::uintptr_t kClipOnRightDown = 0x0045cf20;        // CSiedlerMainWindow::ClipCursorToPoint (ours)
constexpr std::uintptr_t kClipOnRightUp = 0x0045d2a0;          // CSiedlerMainWindow::ReleaseCursorClip (ours)
constexpr std::uintptr_t kThrowAssertmentFailed = 0x006119b0;  // Win32::ThrowAssertmentFailed (verified)
constexpr std::uintptr_t kGameMainWindowProc = 0x005b5ea0;     // DirectX::CGameMainWindow::WindowProc (ours)
constexpr std::uintptr_t kSetDisplayMode = 0x00405c80;         // CConsoleThread::SetDisplayMode (ours)

constexpr std::uint32_t kMessageDwords = sizeof(InputMessage) / 4;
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

// Posts an input message to the console queue (when the window is active).
void Post(const CSiedlerMainWindow* self, InputMessage& message) {
    message.modifiers = self->modifiers;
    S3RE_CALL(kMessageQueuePush, replay::Hooked_MessageQueue_Push)(
        self->console_queue, nullptr, &message, kMessageDwords,
        static_cast<std::int32_t>(self->signal_queue));
}

void PostAt(const CSiedlerMainWindow* self, std::uint8_t type, std::uint32_t x, std::uint32_t y) {
    InputMessage message{};
    message.type = type;
    message.x = static_cast<std::int16_t>(x);
    message.y = static_cast<std::int16_t>(y);
    Post(self, message);
}

int DirectDrawExceptionFilter(msvc6::Thrown record, framework::CException** caught) {
    const msvc6::CatchMatch match =
        msvc6::MatchPointerCatch(record, type_descriptor::kCDirectDrawExceptionPointer, kDirectDrawExceptionName);
    if (!match.matched) {
        return msvc6::kNotCaught;
    }
    *caught = match.object;
    return msvc6::kCaught;
}

// 0x45c22d..0x45c267: try { SetPosition(x, y) } catch (CDirectDrawException* e) { delete e; SetSoftwareCursor(hwnd, null) }
void MoveSoftwareCursor(CSiedlerMainWindow* self, SystemWindow* hwnd, std::uint32_t x, std::uint32_t y) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        self->mouse_surface->SetPosition(x, y);
    } S3RE_CATCH(DirectDrawExceptionFilter(S3RE_THROWN, &caught)) {
        msvc6::DeleteCaughtException(caught);
        self->SetSoftwareCursor(hwnd, nullptr);
    } S3RE_CATCH_END
}

}  // namespace

// Purpose: The main window's window procedure: notes the message and the
// nesting depth for the time the message switch handles it.
std::uintptr_t __fastcall CSiedlerMainWindow_WindowProc(CSiedlerMainWindow* self, void*, SystemWindow* hwnd,
                                                       std::uint32_t message, std::uintptr_t wParam,
                                                       std::uintptr_t lParam) {
    const std::uint32_t depth = g_windowProcDepth.get() + 1;
    g_windowProcMessage.get() = message;
    g_windowProcDepth.get() = depth;
    const std::uintptr_t result = self->OnMessage(hwnd, message, wParam, lParam);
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

// Purpose: The main window's message switch: hands each window message the
// game handles to its handler with the arguments unpacked, the others to the
// framework's window procedure.
std::uintptr_t __fastcall CSiedlerMainWindow_OnMessage(CSiedlerMainWindow* self, void*, SystemWindow* hwnd,
                                                      std::uint32_t message, std::uintptr_t wParam,
                                                      std::uintptr_t lParam) {
    // The numbers a message carries are 32 bits (also a window or device
    // context handle's); only 0x803 passes a pointer.
    const auto value = static_cast<std::uint32_t>(wParam);  // x64-ok: a number, no address
    const auto packed = static_cast<std::uint32_t>(lParam);  // x64-ok: a number, no address
    const std::uint32_t lo = packed & 0xffff;
    const std::uint32_t hi = packed >> 16;
    const std::uint32_t x = SignedWord(packed);
    const std::uint32_t y = SignedWord(hi);
    switch (message) {
    case wm::kActivateApp: self->OnActivateApp(hwnd, value, packed); return 0;
    case wm::kSetCursor: return self->OnSetCursor(hwnd, value, lo, hi);
    case wm::kDisplayChange: self->OnDisplayChange(hwnd, value, lo, hi); return 0;
    case wm::kNcPaint: self->OnNcPaint(hwnd, value); return 0;
    case wm::kNcActivate: return self->OnNcActivate(hwnd, value, 0, 0);
    case wm::kNcMouseMove: self->OnNcMouseMove(hwnd, x, y, value); return 0;
    case wm::kNcLButtonDown: self->OnNcLButtonDown(hwnd, 0, x, y, value); return 0;
    case wm::kNcLButtonDblClk: self->OnNcLButtonDown(hwnd, 1, x, y, value); return 0;
    case wm::kNcLButtonUp: self->OnNcLButtonUp(hwnd, x, y, value); return 0;
    case wm::kNcRButtonDown: self->OnNcRButtonDown(hwnd, 0, x, y, value); return 0;
    case wm::kNcRButtonDblClk: self->OnNcRButtonDown(hwnd, 1, x, y, value); return 0;
    case wm::kNcRButtonUp: self->OnNcRButtonUp(hwnd, x, y, value); return 0;
    case wm::kKeyDown: self->OnKey(hwnd, value, 1, x, hi); return 0;
    case wm::kKeyUp: self->OnKey(hwnd, value, 0, x, hi); return 0;
    case wm::kChar: self->OnChar(hwnd, value, x); return 0;
    case wm::kSysKeyDown: self->OnSysKey(hwnd, value, 1, x, hi); return 0;
    case wm::kSysKeyUp: self->OnSysKey(hwnd, value, 0, x, hi); return 0;
    case wm::kMouseMove: self->OnMouseMove(hwnd, x, y, value); return 0;
    case wm::kLButtonDown: self->OnLButtonDown(hwnd, 0, x, y, value); return 0;
    case wm::kLButtonDblClk: self->OnLButtonDown(hwnd, 1, x, y, value); return 0;
    case wm::kLButtonUp: self->OnLButtonUp(hwnd, x, y, value); return 0;
    case wm::kRButtonDown: self->OnRButtonDown(hwnd, 0, x, y, value); return 0;
    case wm::kRButtonDblClk: self->OnRButtonDown(hwnd, 1, x, y, value); return 0;
    case wm::kRButtonUp: self->OnRButtonUp(hwnd, x, y, value); return 0;
    case wm::kMciNotify: self->OnMciNotify(hwnd, value, packed); return 0;
    case wm::kGameCursor: self->SetGameCursor(hwnd, value); return 0;
    case wm::kMessage803:
        self->SetSoftwareCursor(hwnd, framework::MessagePointer<gfx::CMouseSurface>(lParam));
        return 0;
    case wm::kDisplayMode:
        return self->console_thread->SetDisplayMode(value) & 0xff;
    default:
        return self->CGameMainWindow::WindowProc(hwnd, message, wParam, lParam);
    }
}

// Purpose: Closing the main window: shuts the game's display down and
// closes, unless the window is inactive with the clipped mouse (then it
// only notes the request).
std::uint32_t __fastcall CSiedlerMainWindow_OnClose(CSiedlerMainWindow* self, void*, SystemWindow* hwnd) {
    if (self->mouse_mode == kMouseModeClip && self->active == 0) {
        self->close_pending = 1;
        return 1;
    }
    self->console_thread->StopThreads();
    self->console_thread->ReleaseDirectDraw();
    return self->CGameMainWindow::OnClose(hwnd);
}

// Purpose: The mouse moved over the window's frame: moves the software
// cursor and posts a mouse-move input message.
void __fastcall CSiedlerMainWindow_OnNcMouseMove(CSiedlerMainWindow* self, void*, SystemWindow* hwnd,
                                                 std::uint32_t x, std::uint32_t y, std::uint32_t) {
    if (self->mouse_surface != nullptr) {
        MoveSoftwareCursor(self, hwnd, x, y);
    }
    if (self->active != 0) {
        PostAt(self, input::kMouseMove, x, y);
    }
}

// Purpose: The left mouse button went down (or double-clicked) over the
// window's frame: posts the input message.
void __fastcall CSiedlerMainWindow_OnNcLButtonDown(CSiedlerMainWindow* self, void*, SystemWindow*,
                                                   std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y,
                                                   std::uint32_t) {
    if (self->active != 0) {
        PostAt(self, static_cast<std::uint8_t>(input::kLeftDown + (doubleClick != 0 ? 1 : 0)), x, y);
    }
}

// Purpose: The left mouse button went up over the window's frame.
void __fastcall CSiedlerMainWindow_OnNcLButtonUp(CSiedlerMainWindow* self, void*, SystemWindow*, std::uint32_t x,
                                                 std::uint32_t y, std::uint32_t) {
    if (self->active != 0) {
        PostAt(self, input::kLeftUp, x, y);
    }
}

// Purpose: The right mouse button went down (or double-clicked) over the
// window's frame; with the clipped mouse also the clipping code.
void __fastcall CSiedlerMainWindow_OnNcRButtonDown(CSiedlerMainWindow* self, void*, SystemWindow*,
                                                   std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y,
                                                   std::uint32_t) {
    if (self->active == 0) {
        return;
    }
    PostAt(self, static_cast<std::uint8_t>(input::kRightDown + (doubleClick != 0 ? 1 : 0)), x, y);
    if (self->mouse_mode == kMouseModeClip) {
        S3RE_CALL(kClipOnRightDown, CSiedlerMainWindow_ClipCursorToPoint)(self, nullptr);
    }
}

// Purpose: The right mouse button went up over the window's frame; with the
// clipped mouse also the clipping code.
void __fastcall CSiedlerMainWindow_OnNcRButtonUp(CSiedlerMainWindow* self, void*, SystemWindow*, std::uint32_t x,
                                                 std::uint32_t y, std::uint32_t) {
    if (self->active == 0) {
        return;
    }
    PostAt(self, input::kRightUp, x, y);
    if (self->mouse_mode == kMouseModeClip) {
        S3RE_CALL(kClipOnRightUp, CSiedlerMainWindow_ReleaseCursorClip)(self, nullptr);
    }
}

// Purpose: An MCI notification (probably the CD music track ended): posts
// it as an input message.
void __fastcall CSiedlerMainWindow_OnMciNotify(CSiedlerMainWindow* self, void*, SystemWindow*,
                                               std::uint32_t flags, std::uint32_t) {
    if (self->active == 0) {
        return;
    }
    InputMessage message{};  // (only type and value: no modifiers, no position)
    message.type = input::kMciNotify;
    message.value = static_cast<std::uint8_t>(flags);
    S3RE_CALL(kMessageQueuePush, replay::Hooked_MessageQueue_Push)(
        self->console_queue, nullptr, &message, kMessageDwords,
        static_cast<std::int32_t>(self->signal_queue));
}

// Purpose: Collects the DirectInput mouse movement and, when asked, posts
// what was collected as one input message.
void __fastcall CSiedlerMainWindow_PostMouseDelta(CSiedlerMainWindow* self, void*, std::int32_t dx,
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
void __fastcall CSiedlerMainWindow_FlushMouseDelta(CSiedlerMainWindow* self, void*) {
    self->PostMouseDelta(0, 0, 1);
}

// Purpose: One record of the DirectInput mouse's buffered data: the X and
// Y movements are collected, the wheel and the buttons ignored.
void __fastcall CSiedlerMainWindow_OnMouseData(CSiedlerMainWindow* self, void*, const framework::DirectInputEvent* data) {
    const std::uint32_t offset = data->offset;
    const std::uint32_t value = data->value;
    if (offset == kOffsetX) {
        self->PostMouseDelta(value, 0, 0);
    } else if (offset == kOffsetY) {
        self->PostMouseDelta(0, value, 0);
    } else if (offset == kOffsetWheel || (offset >= kOffsetButton0 && offset <= kOffsetButton3)) {
        // nothing
    } else {
        S3RE_CALL(kThrowAssertmentFailed, Win32_ThrowAssertmentFailed)(
            texts::kUnexpectedDeviceData, texts::kMainWindowFile, kUnexpectedDataLine);
    }
}

using WindowProcFn = std::uint32_t(__fastcall*)(CSiedlerMainWindow*, void*, SystemWindow*, std::uint32_t,
                                                std::uint32_t, std::uint32_t);
using Handler4Fn = void(__fastcall*)(CSiedlerMainWindow*, void*, SystemWindow*, std::uint32_t, std::uint32_t,
                                     std::uint32_t);
using Handler5Fn = void(__fastcall*)(CSiedlerMainWindow*, void*, SystemWindow*, std::uint32_t, std::uint32_t,
                                     std::uint32_t, std::uint32_t);

S3RE_HOOK(0x0045c820, CSiedlerMainWindow_WindowProc, decltype(&CSiedlerMainWindow_WindowProc), Original_CSiedlerMainWindow_WindowProc,
          CSiedlerMainWindow_WindowProc);
S3RE_HOOK(0x0045c860, CSiedlerMainWindow_OnMessage, decltype(&CSiedlerMainWindow_OnMessage), Original_CSiedlerMainWindow_OnMessage,
          CSiedlerMainWindow_OnMessage);
using OnCloseFn = decltype(&CSiedlerMainWindow_OnClose);
S3RE_HOOK(0x0045c2c0, CSiedlerMainWindow_OnClose, OnCloseFn, Original_CSiedlerMainWindow_OnClose,
          CSiedlerMainWindow_OnClose);
S3RE_HOOK(0x0045c200, CSiedlerMainWindow_OnNcMouseMove, decltype(&CSiedlerMainWindow_OnNcMouseMove), Original_CSiedlerMainWindow_OnNcMouseMove,
          CSiedlerMainWindow_OnNcMouseMove);
S3RE_HOOK(0x0045c0a0, CSiedlerMainWindow_OnNcLButtonDown, decltype(&CSiedlerMainWindow_OnNcLButtonDown), Original_CSiedlerMainWindow_OnNcLButtonDown,
          CSiedlerMainWindow_OnNcLButtonDown);
S3RE_HOOK(0x0045c0f0, CSiedlerMainWindow_OnNcLButtonUp, decltype(&CSiedlerMainWindow_OnNcLButtonUp), Original_CSiedlerMainWindow_OnNcLButtonUp,
          CSiedlerMainWindow_OnNcLButtonUp);
S3RE_HOOK(0x0045c140, CSiedlerMainWindow_OnNcRButtonDown, decltype(&CSiedlerMainWindow_OnNcRButtonDown), Original_CSiedlerMainWindow_OnNcRButtonDown,
          CSiedlerMainWindow_OnNcRButtonDown);
S3RE_HOOK(0x0045c1a0, CSiedlerMainWindow_OnNcRButtonUp, decltype(&CSiedlerMainWindow_OnNcRButtonUp), Original_CSiedlerMainWindow_OnNcRButtonUp,
          CSiedlerMainWindow_OnNcRButtonUp);
using Handler3Fn = decltype(&CSiedlerMainWindow_OnMciNotify);
S3RE_HOOK(0x0045c350, CSiedlerMainWindow_OnMciNotify, Handler3Fn, Original_CSiedlerMainWindow_OnMciNotify,
          CSiedlerMainWindow_OnMciNotify);
using DeltaFn = decltype(&CSiedlerMainWindow_PostMouseDelta);
S3RE_HOOK(0x0045cea0, CSiedlerMainWindow_PostMouseDelta, DeltaFn, Original_CSiedlerMainWindow_PostMouseDelta,
          CSiedlerMainWindow_PostMouseDelta);
using FlushFn = decltype(&CSiedlerMainWindow_FlushMouseDelta);
S3RE_HOOK(0x0045ce90, CSiedlerMainWindow_FlushMouseDelta, FlushFn, Original_CSiedlerMainWindow_FlushMouseDelta,
          CSiedlerMainWindow_FlushMouseDelta);
using MouseDataFn = decltype(&CSiedlerMainWindow_OnMouseData);
S3RE_HOOK(0x0045ce10, CSiedlerMainWindow_OnMouseData, MouseDataFn, Original_CSiedlerMainWindow_OnMouseData,
          CSiedlerMainWindow_OnMouseData);

}  // namespace s3re::game
