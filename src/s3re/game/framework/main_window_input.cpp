// More members of CSiedlerMainWindow (Dirk\mainwindow.cpp; console-r10):
// the client-area mouse buttons, the keys, activation, destruction and the
// cursor. Layout: main_window_layout.h; the other members: main_window.cpp.
// All thiscall. The input messages go to the console queue as in
// main_window.cpp (MessageQueue::Push 0x4309c0, 5 dwords, signal +0x25),
// only while the window is active (+0x1c); byte 1 is the modifier keys.
//
// CSiedlerMainWindow::OnDestroy (0x0045c300; slot 4, WM_DESTROY): (hwnd)
//   ret 4: the software cursor is dropped (+0x40 = 0), a hidden Windows
//   cursor shown again (ShowCursor(1), +0x44 = 0), then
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
// CSiedlerMainWindow::OnChar (0x0045b420; slot 12, WM_CHAR): (hwnd, ch,
//   flags) ret 0xc, while active: without a pending lead byte (+0x3c): when
//   the code page is multibyte (__mb_cur_max 0x7a5808 not 1) and mblen
//   0x62079d(&ch, 1) is not 1, ch is kept as the lead byte (+0x3c = 1,
//   +0x3d = ch) and nothing is posted; otherwise +0x3d = ch, +0x3e = 0,
//   mbtowc 0x620677(&wide, +0x3d, 1) and message 3 with byte 4 = ch.
//   With a pending lead byte: +0x3e = ch, mbtowc(&wide, +0x3d, 2), message
//   3 with byte 4 = 0, then +0x3c = 0. Both messages carry the wide
//   character in bytes 6..7 (as mbtowc left it: unwritten when it fails)
//   and GetMessagePos(). EAX not used. Was vf12.
// CSiedlerMainWindow::OnLButtonDown (0x0045b630; slot 14): (hwnd, double,
//   x, y, keys) ret 0x14; OnLButtonUp (0x0045b850; slot 15): (hwnd, x, y,
//   keys) ret 0x10; OnRButtonDown (0x0045ba50; slot 16) and OnRButtonUp
//   (0x0045bc70; slot 17) likewise: while active, the point is converted
//   with VERIFY(::ClientToScreen (hWnd, &p)) (mainwindow.cpp lines 373,
//   398, 431, 459) and posted as message 0x10 (0x11: a double click, but
//   only in mouse mode 1), 0x12, 0x13 (+1 for a double click), 0x15; in
//   mouse mode 1 the right button also runs the clipping code 0x45cf20 /
//   0x45d2a0. EAX not used. Were vf14..vf17.
// CSiedlerMainWindow::OnMouseMove (0x0045be80; slot 18, WM_MOUSEMOVE):
//   (hwnd, x, y, keys) ret 0x10: the point goes through VERIFY(
//   ::ClientToScreen (hWnd, &p)) (line 486, also while inactive); with a
//   software cursor (+0x40), in a try block Dirk::CMouseSurface::
//   SetPosition 0x4691e0 (p), whose catch (DirectX::CDirectDrawException*)
//   deletes the exception and calls slot 29 (hwnd, 0); then, while active,
//   message 0x16 at p. Its code after the try block is the row 0x45c050
//   (OnMouseMove_tail). EAX not used. Was vf18.
// CSiedlerMainWindow::SetSoftwareCursor (0x0045c700; slot 29): (hwnd,
//   surface) ret 8: a surface: +0x40 = it, the Windows cursor hidden once
//   (ShowCursor(0), +0x44 = 1), +0x2c = 0 and SetCursor(0); null: +0x40
//   = 0, a hidden cursor shown again, then slot 28 (hwnd, +0x28). Both
//   signal Dirk::Globals::lpMouseTypeChanged (CEvent::Set; EAX: its). Was
//   vf29.
//
// CSiedlerMainWindow::ClipCursorToPoint (0x0045cf20): () (EAX not used):
//   with a DirectInput mouse (+0x10) in mouse mode 1: +0x30 = 1 (the right
//   button holds the clip), VERIFY(GetCursorPos (&p)) (line 974), the
//   cursor clipped to the 1x1 rectangle at p (VERIFY "ClipCursor (&r)",
//   line 980; its location built through _Tidy + assign and the copy
//   constructor), and the collected mouse movement (+0x34 / +0x38) reset:
//   while the right button is held the cursor stays put and the
//   DirectInput movement is collected. Was Window_sub_45cf20.
// CSiedlerMainWindow::ReleaseCursorClip (0x0045d2a0): () (EAX not used):
//   with a mouse, mouse mode 1 and +0x30 set: VERIFY(ClipCursor (NULL))
//   (line 994) and +0x30 = 0. Was Window_sub_45d2a0.
//
// Known differences: as in main_window.cpp, the message bytes the original
// never writes are its stack leftovers (ours 0); the ClientToScreen
// location's allocator byte is the low byte of an argument in the original,
// 0 in ours (never read). The code after ThrowWin32Error is not reached.

#include "game/graphics/mouse_surface_layout.h"
#include "game/framework/directx_input_layout.h"
#include "game/framework/exception_strings.h"
#include "game/framework/main_window_layout.h"
#include "game/globals.h"
#include "game/texts.h"
#include "hooks.h"
#include "game/vtables.h"
#include "msvc6/catch_match.h"
#include "msvc6/game_heap.h"
#include "msvc6/string.h"
#include "system/program.h"
#include "system/windowing.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/framework/exceptions.h"
#include "game/framework/framework_layout.h"
#include "msvc6/throw.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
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
std::int32_t __cdecl HostCrt_Mblen(const char* text, std::uint32_t count);  // ../msvc6/host_crt_locale.cpp
std::int32_t __cdecl HostCrt_Mbtowc(char16_t* wide, const char* text,
                                    std::uint32_t count);                   // ../msvc6/host_crt_locale.cpp
}  // namespace s3re::msvc6

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall CSiedlerMainWindow_ReleaseCursorClip(CSiedlerMainWindow* self,
                                                     void*);  // framework/main_window_input.cpp
void __fastcall CSiedlerMainWindow_ClipCursorToPoint(CSiedlerMainWindow* self,
                                                     void*);           // framework/main_window_input.cpp
void __fastcall Win32_ThrowWin32Error(const char* text, const char* file, std::int32_t line, std::uint32_t error,
                                      const msvc6::String* location);  // framework/win32_throwers.cpp
s3re::game::framework::CDirectDrawException* __fastcall DirectX_CDirectDrawException_Construct(s3re::game::framework::CDirectDrawException* self, void* /*edx*/, std::int32_t hr, const char* where,
                                                        std::uint32_t mostDerived);  // framework/directx_input.cpp

namespace {

using msvc6::String;

S3RE_CODE_CONSTANT std::uintptr_t kMessageQueuePush = S3RE_CODE(0x004309c0, Hooked_MessageQueue_Push);          // MessageQueue::Push (verified)
constexpr std::uintptr_t kMainWindowOnDestroy = 0x006100d0;       // Win32::CMainWindow::OnDestroy
constexpr std::uintptr_t kDirectXOnActivateApp = 0x005b9000;      // DirectX::CDirectXMainWindow::OnActivateApp
constexpr std::uintptr_t kGameMainWindowProc = 0x005b5ea0;        // DirectX::CGameMainWindow::WindowProc
S3RE_CODE_CONSTANT std::uintptr_t kDIAcquire = S3RE_CODE(0x005b9f90, DirectX_CDirectInputDevice_DIAcquire);                 // DirectX::CDirectInputDevice::DIAcquire
S3RE_CODE_CONSTANT std::uintptr_t kDIUnacquire = S3RE_CODE(0x005b9fb0, DirectX_CDirectInputDevice_DIUnacquire);               // DirectX::CDirectInputDevice::DIUnacquire
constexpr std::uintptr_t kClipOnRightDown = 0x0045cf20;           // ClipCursorToPoint (below)
constexpr std::uintptr_t kClipOnRightUp = 0x0045d2a0;             // ReleaseCursorClip (below)
constexpr std::uintptr_t kEventSet = 0x0042cf80;                  // Win32::CEvent::Set (verified)
constexpr std::uintptr_t kThrowWin32Error = 0x00610de0;
constexpr std::uintptr_t kDebugLog = 0x00428720;
constexpr std::uint32_t kSlotSoftwareCursor = 29;                // SetSoftwareCursor (hwnd, 0)
constexpr char kDirectDrawExceptionName[] = ".PAVCDirectDrawException@DirectX@@";

constexpr std::uintptr_t kMbLen = 0x0062079d;   // the CRT's mblen
constexpr std::uintptr_t kMbToWc = 0x00620677;  // the CRT's mbtowc

constexpr std::uint32_t kMessageDwords = sizeof(InputMessage) / 4;
constexpr std::uint32_t kMouseModeClip = 1;
constexpr std::uint32_t kSlotRestoreCursor = 28;  // vf28 (hwnd, +0x28)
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
constexpr std::uint32_t kLineMouseMove = 486;
constexpr std::uint32_t kLineGetCursorPos = 974;
constexpr std::uint32_t kLineClipCursor = 980;
constexpr std::uint32_t kLineUnclipCursor = 994;

void Push(const CSiedlerMainWindow* self, InputMessage& message) {
    message.modifiers = self->modifiers;
    S3RE_CALL(kMessageQueuePush, replay::Hooked_MessageQueue_Push)(
        self->console_queue, nullptr, &message, kMessageDwords,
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
        String location;
        framework::MakeEmpty(&location, 0);
        framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(), 0);
        const std::uint32_t error = LastSystemError();
        framework::DestroyedOnUnwind(&location, [&] {  // (the location's EH state, b2-part4)
            S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(
                texts::kVerifyClientToScreen.c_str(), texts::kMainWindowFile.c_str(), line, error, &location);
        });
        framework::EraseAndFree(&location);  // not reached: ThrowWin32Error throws
    }
    message.x = static_cast<std::int16_t>(point.x);
    message.y = static_cast<std::int16_t>(point.y);
    Push(self, message);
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

// try { SetPosition(x, y) } catch (CDirectDrawException* e) { delete e; SetSoftwareCursor(hwnd, null) }
void MoveSoftwareCursor(CSiedlerMainWindow* self, SystemWindow* hwnd, std::uint32_t x, std::uint32_t y) {
    framework::CException* caught = nullptr;
    S3RE_TRY_CATCH {
        self->mouse_surface->SetPosition(x, y);
    } S3RE_CATCH(DirectDrawExceptionFilter(S3RE_THROWN, &caught)) {
        msvc6::DeleteCaughtException(caught);
        self->SetSoftwareCursor(hwnd, nullptr);
    } S3RE_CATCH_END
}

// A failed VERIFY: ThrowWin32Error with GetLastError() and the location.
void ThrowVerify(const GameText& expression, std::uint32_t line, const String* location) {
    const std::uint32_t error = LastSystemError();
    // The location is destroyed while the exception unwinds (its EH state in
    // the original, b2-part4).
    framework::DestroyedOnUnwind(const_cast<String*>(location), [&] {
        S3RE_CALL(kThrowWin32Error, Win32_ThrowWin32Error)(
            expression.c_str(), texts::kMainWindowFile.c_str(), line, error, location);
    });
}

// The ClipCursor VERIFY's location: string(text) through _Tidy + assign(text,
// n) and the copy constructor (0x4078a0).
void AssignThroughAssignAndCopy(String* target, const char* text) {
    const std::uint8_t allocator = 0;
    String fromText;
    framework::MakeEmpty(&fromText, allocator);
    msvc6::String_AssignChars(&fromText, nullptr, text, msvc6::detail::Length(text));
    String copy;
    msvc6::String_FromSubstr(&copy, nullptr, &fromText, 0, 0xFFFFFFFFu, &allocator);
    msvc6::String_AssignSubstr(target, nullptr, &copy, 0, msvc6::detail::Npos());
    msvc6::String_Tidy(&copy, nullptr, 1);
    msvc6::String_Tidy(&fromText, nullptr, 1);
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

// Purpose: The main window is destroyed: the Windows cursor comes back and
// the application is told to quit.
std::uint32_t __fastcall CSiedlerMainWindow_OnDestroy(CSiedlerMainWindow* self, void*, SystemWindow* hwnd) {
    self->mouse_surface = nullptr;
    ShowWindowsCursor(self);
    return self->CMainWindow::OnDestroy(hwnd);
}

// Purpose: The game was switched to or away from: drops the modifier keys
// and a held right button, (un)acquires the DirectInput mouse and lets the
// game threads know.
std::uint32_t __fastcall CSiedlerMainWindow_OnActivateApp(CSiedlerMainWindow* self, void*, SystemWindow* hwnd,
                                                          std::uint32_t activate, std::uint32_t threadId) {
    GameDebugLog(texts::kActivateAppLog, activate);
    self->modifiers = 0;
    if (self->active != 0 && self->unk30 != 0) {
        InputMessage message{};
        message.type = input::kRightUp;
        PushAtMessagePos(self, message);
        if (self->mouse_mode == kMouseModeClip) {
            S3RE_CALL(kClipOnRightUp, CSiedlerMainWindow_ReleaseCursorClip)(self, nullptr);
        }
    }
    if (self->mouse != nullptr) {
        if (activate != 0) {
            self->mouse->DIAcquire();
        } else {
            self->mouse->DIUnacquire();
        }
    }
    return self->CDirectXMainWindow::OnActivateApp(hwnd, activate, threadId);
}

// Purpose: Windows asks for the cursor: sets the game's.
std::uint32_t __fastcall CSiedlerMainWindow_OnSetCursor(CSiedlerMainWindow* self, void*, SystemWindow*, std::uint32_t,
                                                        std::uint32_t, std::uint32_t) {
    SetPointerPicture(self->cursor);
    return 1;
}

// Purpose: A key went down or up: keeps the modifier keys and posts the key.
void __fastcall CSiedlerMainWindow_OnKey(CSiedlerMainWindow* self, void*, SystemWindow*, std::uint32_t vk, std::uint32_t down,
                                         std::uint32_t, std::uint32_t) {
    HandleKey(self, vk, down);
}

// Purpose: A typed character (WM_CHAR): posts it, joining the two bytes of
// a double-byte character first.
void __fastcall CSiedlerMainWindow_OnChar(CSiedlerMainWindow* self, void*, SystemWindow*, std::uint32_t ch, std::uint32_t) {
    if (self->active == 0) {
        return;
    }
    InputMessage message{};
    message.type = input::kChar;
    char16_t wide = 0;
    if (self->lead_byte_waits == 0) {
        const char byte = static_cast<char>(ch);
        if (g_mbCurMax.get() != 1 && S3RE_CALL(kMbLen, msvc6::HostCrt_Mblen)(&byte, 1) != 1) {
            self->lead_byte_waits = 1;
            self->typed_bytes[0] = byte;
            return;
        }
        self->typed_bytes[0] = byte;
        self->typed_bytes[1] = 0;
        S3RE_CALL(kMbToWc, msvc6::HostCrt_Mbtowc)(&wide, self->typed_bytes, 1);
        message.key = static_cast<std::uint8_t>(ch);
        std::memcpy(message.unk05 + 1, &wide, 2);  // bytes 6..7
        PushAtMessagePos(self, message);
        return;
    }
    self->typed_bytes[1] = static_cast<char>(ch);
    S3RE_CALL(kMbToWc, msvc6::HostCrt_Mbtowc)(&wide, self->typed_bytes, 2);
    std::memcpy(message.unk05 + 1, &wide, 2);
    PushAtMessagePos(self, message);
    self->lead_byte_waits = 0;
}

// Purpose: A system key (with Alt, or F10) went down or up: as OnKey, then
// the default handling (Alt+F4 and the like).
std::uint32_t __fastcall CSiedlerMainWindow_OnSysKey(CSiedlerMainWindow* self, void*, SystemWindow* hwnd, std::uint32_t vk,
                                                     std::uint32_t down, std::uint32_t repeat, std::uint32_t flags) {
    HandleKey(self, vk, down);
    const std::uintptr_t lParam = (flags & 0xffff) << 16 | (repeat & 0xffff);
    return static_cast<std::uint32_t>(  // x64-ok: a number, no address
        self->CGameMainWindow::WindowProc(hwnd, down != 0 ? kWmSysKeyDown : kWmSysKeyUp, vk, lParam));
}

// Purpose: The left mouse button went down in the window: posts it (in
// screen coordinates).
void __fastcall CSiedlerMainWindow_OnLButtonDown(CSiedlerMainWindow* self, void*, SystemWindow* hwnd, std::uint32_t doubleClick,
                                                 std::uint32_t x, std::uint32_t y, std::uint32_t) {
    if (self->active == 0) {
        return;
    }
    const bool asDouble = doubleClick != 0 && self->mouse_mode == kMouseModeClip;
    PushScreenPoint(self, asDouble ? input::kLeftDown + 1 : input::kLeftDown, hwnd, x, y, kLineLButtonDown);
}

// Purpose: The left mouse button went up in the window.
void __fastcall CSiedlerMainWindow_OnLButtonUp(CSiedlerMainWindow* self, void*, SystemWindow* hwnd, std::uint32_t x,
                                               std::uint32_t y, std::uint32_t) {
    if (self->active != 0) {
        PushScreenPoint(self, input::kLeftUp, hwnd, x, y, kLineLButtonUp);
    }
}

// Purpose: The right mouse button went down in the window; with the clipped
// mouse also the clipping code.
void __fastcall CSiedlerMainWindow_OnRButtonDown(CSiedlerMainWindow* self, void*, SystemWindow* hwnd, std::uint32_t doubleClick,
                                                 std::uint32_t x, std::uint32_t y, std::uint32_t) {
    if (self->active == 0) {
        return;
    }
    PushScreenPoint(self, static_cast<std::uint8_t>(input::kRightDown + (doubleClick != 0 ? 1 : 0)), hwnd, x, y,
                    kLineRButtonDown);
    if (self->mouse_mode == kMouseModeClip) {
        S3RE_CALL(kClipOnRightDown, CSiedlerMainWindow_ClipCursorToPoint)(self, nullptr);
    }
}

// Purpose: The right mouse button went up in the window; with the clipped
// mouse also the clipping code.
void __fastcall CSiedlerMainWindow_OnRButtonUp(CSiedlerMainWindow* self, void*, SystemWindow* hwnd, std::uint32_t x,
                                               std::uint32_t y, std::uint32_t) {
    if (self->active == 0) {
        return;
    }
    PushScreenPoint(self, input::kRightUp, hwnd, x, y, kLineRButtonUp);
    if (self->mouse_mode == kMouseModeClip) {
        S3RE_CALL(kClipOnRightUp, CSiedlerMainWindow_ReleaseCursorClip)(self, nullptr);
    }
}

// Purpose: Switches between the game's software cursor (a surface) and the
// Windows cursor (null), and signals the change.
std::uint32_t __fastcall CSiedlerMainWindow_SetSoftwareCursor(CSiedlerMainWindow* self, void*, SystemWindow* hwnd,
                                                              s3re::game::gfx::CMouseSurface* surface) {
    if (surface != 0) {
        self->mouse_surface = surface;
        if (self->cursor_hidden == 0) {
            self->cursor_hidden = 1;
            CountPointerShown(0);
        }
        self->cursor = 0;
        SetPointerPicture(nullptr);
    } else {
        self->mouse_surface = nullptr;
        ShowWindowsCursor(self);
        self->SetGameCursor(hwnd, self->unk28);
    }
    return g_mouseTypeChanged.get()->Set();
}

// Purpose: The mouse moved in the window: moves the software cursor and
// posts a mouse-move message (in screen coordinates).
void __fastcall CSiedlerMainWindow_OnMouseMove(CSiedlerMainWindow* self, void*, SystemWindow* hwnd, std::uint32_t x,
                                               std::uint32_t y, std::uint32_t) {
    PixelPoint point{static_cast<std::int32_t>(x), static_cast<std::int32_t>(y)};
    if (PointOnScreen(hwnd, &point) == 0) {
        String location;
        framework::MakeEmpty(&location, 0);
        framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(), 0);
        ThrowVerify(texts::kVerifyClientToScreen, kLineMouseMove, &location);
        framework::EraseAndFree(&location);  // not reached: ThrowWin32Error throws
    }
    if (self->mouse_surface != nullptr) {
        MoveSoftwareCursor(self, hwnd, static_cast<std::uint32_t>(point.x), static_cast<std::uint32_t>(point.y));
    }
    if (self->active != 0) {
        InputMessage message{};
        message.type = input::kMouseMove;
        message.x = static_cast<std::int16_t>(point.x);
        message.y = static_cast<std::int16_t>(point.y);
        Push(self, message);
    }
}

// Purpose: The right button went down with the clipped mouse: the cursor is
// held where it is (clipped to one pixel), the movement collected anew.
void __fastcall CSiedlerMainWindow_ClipCursorToPoint(CSiedlerMainWindow* self, void*) {
    if (self->mouse == nullptr || self->mouse_mode != kMouseModeClip) {
        return;
    }
    self->unk30 = 1;
    PixelPoint point;
    if (PointerPlace(&point) == 0) {
        String location;
        framework::MakeEmpty(&location, 0);
        framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(), 0);
        ThrowVerify(texts::kVerifyGetCursorPos, kLineGetCursorPos, &location);
        framework::EraseAndFree(&location);  // not reached: ThrowWin32Error throws
    }
    const PixelRect rect{point.x, point.y, point.x + 1, point.y + 1};
    if (KeepPointerInside(&rect) == 0) {
        String location;
        framework::MakeEmpty(&location, 0);
        AssignThroughAssignAndCopy(&location, texts::kEmpty.c_str());
        ThrowVerify(texts::kVerifyClipCursor, kLineClipCursor, &location);
        framework::EraseAndFree(&location);  // not reached
    }
    self->mouse_dx = 0;
    self->mouse_dy = 0;
}

// Purpose: The right button went up (or the game was left): the cursor is
// free again.
void __fastcall CSiedlerMainWindow_ReleaseCursorClip(CSiedlerMainWindow* self, void*) {
    if (self->mouse == nullptr || self->mouse_mode != kMouseModeClip || self->unk30 == 0) {
        return;
    }
    if (KeepPointerInside(nullptr) == 0) {
        String location;
        framework::MakeEmpty(&location, 0);
        framework::AssignThroughAssigns(&location, texts::kEmpty.c_str(), 0);
        ThrowVerify(texts::kVerifyUnclipCursor, kLineUnclipCursor, &location);
        framework::EraseAndFree(&location);  // not reached
    }
    self->unk30 = 0;
}

using ClipFn = void(__fastcall*)(Self*, void*);
using Button5Fn = void(__fastcall*)(Self*, void*, SystemWindow*, std::uint32_t, std::uint32_t, std::uint32_t,
                                    std::uint32_t);
using Button4Fn = void(__fastcall*)(Self*, void*, SystemWindow*, std::uint32_t, std::uint32_t, std::uint32_t);
using SetSoftwareCursorFn = std::uint32_t(__fastcall*)(Self*, void*, std::uint32_t, std::uint32_t);

using OnDestroyFn = decltype(&CSiedlerMainWindow_OnDestroy);
S3RE_HOOK(0x0045c300, CSiedlerMainWindow_OnDestroy, OnDestroyFn, Original_CSiedlerMainWindow_OnDestroy,
          CSiedlerMainWindow_OnDestroy);
using OnActivateAppFn = decltype(&CSiedlerMainWindow_OnActivateApp);
S3RE_HOOK(0x0045c780, CSiedlerMainWindow_OnActivateApp, OnActivateAppFn, Original_CSiedlerMainWindow_OnActivateApp,
          CSiedlerMainWindow_OnActivateApp);
using OnSetCursorFn = decltype(&CSiedlerMainWindow_OnSetCursor);
S3RE_HOOK(0x0045c330, CSiedlerMainWindow_OnSetCursor, OnSetCursorFn, Original_CSiedlerMainWindow_OnSetCursor,
          CSiedlerMainWindow_OnSetCursor);
using OnKeyFn = decltype(&CSiedlerMainWindow_OnKey);
S3RE_HOOK(0x0045b370, CSiedlerMainWindow_OnKey, OnKeyFn, Original_CSiedlerMainWindow_OnKey, CSiedlerMainWindow_OnKey);
using OnSetCursorFn3 = decltype(&CSiedlerMainWindow_OnChar);
S3RE_HOOK(0x0045b420, CSiedlerMainWindow_OnChar, OnSetCursorFn3, Original_CSiedlerMainWindow_OnChar,
          CSiedlerMainWindow_OnChar);
using OnSysKeyFn = decltype(&CSiedlerMainWindow_OnSysKey);
S3RE_HOOK(0x0045b530, CSiedlerMainWindow_OnSysKey, OnSysKeyFn, Original_CSiedlerMainWindow_OnSysKey,
          CSiedlerMainWindow_OnSysKey);
S3RE_HOOK(0x0045b630, CSiedlerMainWindow_OnLButtonDown, decltype(&CSiedlerMainWindow_OnLButtonDown), Original_CSiedlerMainWindow_OnLButtonDown,
          CSiedlerMainWindow_OnLButtonDown);
S3RE_HOOK(0x0045b850, CSiedlerMainWindow_OnLButtonUp, decltype(&CSiedlerMainWindow_OnLButtonUp), Original_CSiedlerMainWindow_OnLButtonUp,
          CSiedlerMainWindow_OnLButtonUp);
S3RE_HOOK(0x0045ba50, CSiedlerMainWindow_OnRButtonDown, decltype(&CSiedlerMainWindow_OnRButtonDown), Original_CSiedlerMainWindow_OnRButtonDown,
          CSiedlerMainWindow_OnRButtonDown);
S3RE_HOOK(0x0045bc70, CSiedlerMainWindow_OnRButtonUp, decltype(&CSiedlerMainWindow_OnRButtonUp), Original_CSiedlerMainWindow_OnRButtonUp,
          CSiedlerMainWindow_OnRButtonUp);
S3RE_HOOK(0x0045be80, CSiedlerMainWindow_OnMouseMove, decltype(&CSiedlerMainWindow_OnMouseMove), Original_CSiedlerMainWindow_OnMouseMove,
          CSiedlerMainWindow_OnMouseMove);
S3RE_HOOK(0x0045cf20, CSiedlerMainWindow_ClipCursorToPoint, decltype(&CSiedlerMainWindow_ClipCursorToPoint), Original_CSiedlerMainWindow_ClipCursorToPoint,
          CSiedlerMainWindow_ClipCursorToPoint);
S3RE_HOOK(0x0045d2a0, CSiedlerMainWindow_ReleaseCursorClip, decltype(&CSiedlerMainWindow_ReleaseCursorClip), Original_CSiedlerMainWindow_ReleaseCursorClip,
          CSiedlerMainWindow_ReleaseCursorClip);
S3RE_HOOK(0x0045c700, CSiedlerMainWindow_SetSoftwareCursor, decltype(&CSiedlerMainWindow_SetSoftwareCursor),
          Original_CSiedlerMainWindow_SetSoftwareCursor, CSiedlerMainWindow_SetSoftwareCursor);

}  // namespace s3re::game
