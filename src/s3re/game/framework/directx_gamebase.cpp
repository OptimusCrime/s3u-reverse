// Small members of DirectX\Gamebase.cpp: the game threads' request flags
// and main loop (DirectX::CGameThread), the main window's message handlers
// (DirectX::CGameMainWindow) and GetApplication.
//
// DirectX::CGameThread (layout: GameThreadView below):
//   RequestQuit (0x005b6490): under the critical section (+0x34; Enter /
//     Leave 0x60d670 / 0x60d680) sets request bit 1 (+0x2c). EAX = Leave's.
//   SetActive (0x005b64b0): (bool active) ret 4: under the section: +0x30 =
//     active, request bit 2; then the thread's event (+0x38) is set (active)
//     or reset (Win32::CEvent::Set 0x42cf80 / Reset 0x523110). EAX = that
//     call's.
//   RequestStop (0x005b64f0): (result) ret 4: under the section: +0x3c =
//     result, request bit 4. EAX = Leave's.
//   Main (0x005b63d0, vtable slot 5): the loop of every game thread: under
//     the section, bit 1 (quit) returns 0; bit 4 (stop) is cleared and
//     returns +0x3c; bit 2 (activation) is cleared and the thread's
//     OnActivate (slot 10) gets +0x30 (the pushed dword's upper bytes are
//     those of the new request flags), still inside the section.
//     Otherwise, after leaving it: an inactive thread (+0x28 == 0) that
//     waits while inactive (+0x29) waits on its event (slot 0 of +0x38 with
//     (DirectX::GetTimeout(1) 0x5b8c10, 0)), else Step (slot 9).
// DirectX::CGameMainWindow (thiscall, `this` unused; S3.EXE's imports):
//   OnClose (0x005b5dc0): (hwnd) ret 4: g_app's slot 3 (probably "quit"),
//     then DefWindowProcA(hwnd, WM_CLOSE, 0, 0).
//   OnPaint (0x005b5df0): (hwnd) ret 4: BeginPaint / EndPaint with a stack
//     PAINTSTRUCT. EAX = EndPaint's.
//   OnSetCursor (0x005b5e20): (hwnd, cursorWindow, hitTest, message) ret
//     10h: DefWindowProcA(hwnd, WM_SETCURSOR, cursorWindow, MAKELPARAM(hitTest,
//     message)).
//   OnSysCommand (0x005b5e50): (hwnd, command, x, y) ret 10h: SC_KEYMENU
//     (command & 0xfff0 == 0xf100) is swallowed (EAX = command); others go
//     to DefWindowProcA(hwnd, WM_SYSCOMMAND, command, MAKELPARAM(x, y)).
// DirectX::GetApplication (0x005b8c00): EAX = g_app.

#include "game/globals.h"
#include "hooks.h"
#include "game/call.h"
#include "game/framework/framework_layout.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __fastcall Win32_CCriticalSection_Enter(framework::CCriticalSection* self, void* /*edx*/);  // framework/win32_locks.cpp
std::uint32_t __fastcall Win32_CCriticalSection_Leave(framework::CCriticalSection* self, void* /*edx*/);  // framework/win32_locks.cpp
std::uint32_t __fastcall DirectX_GetTimeout(std::uint32_t kind);                   // framework/win32_app_members.cpp

namespace {

#pragma pack(push, 1)
// DirectX::CGameThread's own fields (the object as its members get it).
struct GameThreadView {
    void* const* vtable;       // +0x00
    std::uint8_t unk04[0x28 - 0x04];
    std::uint8_t active;       // +0x28 (CGameDrawThread's notes: the active byte)
    std::uint8_t waitInactive;  // +0x29 an inactive thread waits on its event instead of stepping
    std::uint8_t unk2a[2];
    std::uint32_t requests;    // +0x2c bit 1 quit, 2 activation change, 4 stop
    std::uint8_t requestedActive;  // +0x30 the activation SetActive asked for
    std::uint8_t unk31[3];
    void* section;             // +0x34 Win32::CCriticalSection*
    void* event;               // +0x38 Win32::CEvent* (set while active)
    std::uint32_t stopResult;  // +0x3c what Main returns after a stop request
};
#pragma pack(pop)
static_assert(offsetof(GameThreadView, active) == 0x28);
static_assert(offsetof(GameThreadView, requests) == 0x2c);
static_assert(offsetof(GameThreadView, section) == 0x34);
static_assert(offsetof(GameThreadView, stopResult) == 0x3c);

constexpr std::uintptr_t kEnter = 0x0060d670;       // Win32::CCriticalSection::Enter
constexpr std::uintptr_t kLeave = 0x0060d680;       // Win32::CCriticalSection::Leave
S3RE_CODE_CONSTANT std::uintptr_t kEventSet = S3RE_CODE(0x0042cf80, Win32_CEvent_Set);    // Win32::CEvent::Set
S3RE_CODE_CONSTANT std::uintptr_t kEventReset = S3RE_CODE(0x00523110, Win32_CEvent_Reset);  // Win32::CEvent::Reset
constexpr std::uintptr_t kGetTimeout = 0x005b8c10;  // DirectX::GetTimeout(ECX kind)
constexpr std::uint32_t kRequestQuit = 1;
constexpr std::uint32_t kRequestActivation = 2;
constexpr std::uint32_t kRequestStop = 4;
constexpr std::uint32_t kTimeoutKind = 1;
constexpr std::uint32_t kSlotWait = 0;         // the event's slot 0 (wait with a timeout)
constexpr std::uint32_t kSlotStep = 9;
constexpr std::uint32_t kSlotOnActivate = 10;
constexpr std::uint32_t kAppSlotClose = 3;     // g_app's slot 3 (OnClose)
constexpr std::uint32_t kWmClose = 0x10;
constexpr std::uint32_t kWmSetCursor = 0x20;
constexpr std::uint32_t kWmSysCommand = 0x112;
constexpr std::uint32_t kScMask = 0xfff0;
constexpr std::uint32_t kScKeyMenu = 0xf100;
constexpr std::uint32_t kPaintStructBytes = 0x40;

using ThisFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using Arg1Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);

GameThreadView* AsThread(void* self) { return static_cast<GameThreadView*>(self); }

std::uint32_t Enter(GameThreadView* thread) {
    return S3RE_CALL_AS(kEnter, Win32_CCriticalSection_Enter, ThisFn)(thread->section, nullptr);
}
std::uint32_t Leave(GameThreadView* thread) {
    return S3RE_CALL_AS(kLeave, Win32_CCriticalSection_Leave, ThisFn)(thread->section, nullptr);
}

std::uint32_t CallSlot(void* object, std::uint32_t slot) {
    return reinterpret_cast<ThisFn>((*static_cast<void* const* const*>(object))[slot])(object, nullptr);
}
std::uint32_t CallSlot(void* object, std::uint32_t slot, std::uint32_t a) {
    return reinterpret_cast<Arg1Fn>((*static_cast<void* const* const*>(object))[slot])(object, nullptr, a);
}
std::uint32_t CallSlot(void* object, std::uint32_t slot, std::uint32_t a, std::uint32_t b) {
    using Arg2Fn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a, std::uint32_t b);
    return reinterpret_cast<Arg2Fn>((*static_cast<void* const* const*>(object))[slot])(object, nullptr, a, b);
}

std::uint32_t MakeLong(std::uint32_t low, std::uint32_t high) {
    return ((high & 0xffff) << 16) | (low & 0xffff);
}

}  // namespace

using GameThreadFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using GameThreadArgFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t a);
using WindowHandlerFn = std::uint32_t(__fastcall*)(void* self, void* edx, void* window);
using WindowHandler4Fn = std::uint32_t(__fastcall*)(void* self, void* edx, void* window, std::uint32_t a,
                                                    std::uint32_t b, std::uint32_t c);
using GetApplicationFn = std::uint8_t*(__cdecl*)();

std::uint32_t __fastcall DirectX_CGameThread_RequestQuit(void* self, void* edx);
std::uint32_t __fastcall DirectX_CGameThread_SetActive(void* self, void* edx, std::uint32_t active);
std::uint32_t __fastcall DirectX_CGameThread_RequestStop(void* self, void* edx, std::uint32_t result);
std::uint32_t __fastcall DirectX_CGameThread_Main(void* self, void* edx);
std::uint32_t __fastcall DirectX_CGameMainWindow_OnClose(void* self, void* edx, void* window);
std::uint32_t __fastcall DirectX_CGameMainWindow_OnPaint(void* self, void* edx, void* window);
std::uint32_t __fastcall DirectX_CGameMainWindow_OnSetCursor(void* self, void* edx, void* window,
                                                             std::uint32_t cursorWindow, std::uint32_t hitTest,
                                                             std::uint32_t message);
std::uint32_t __fastcall DirectX_CGameMainWindow_OnSysCommand(void* self, void* edx, void* window,
                                                              std::uint32_t command, std::uint32_t x, std::uint32_t y);
std::uint8_t* __cdecl DirectX_GetApplication();

S3RE_HOOK(0x005b6490, DirectX_CGameThread_RequestQuit, GameThreadFn, Original_DirectX_CGameThread_RequestQuit,
          DirectX_CGameThread_RequestQuit);

// Purpose: asks a game thread to end (its loop returns 0).
std::uint32_t __fastcall DirectX_CGameThread_RequestQuit(void* self, void* /*edx*/) {
    GameThreadView* const thread = AsThread(self);
    Enter(thread);
    thread->requests |= kRequestQuit;
    return Leave(thread);
}

S3RE_HOOK(0x005b64b0, DirectX_CGameThread_SetActive, GameThreadArgFn, Original_DirectX_CGameThread_SetActive,
          DirectX_CGameThread_SetActive);

// Purpose: tells a game thread that the application was (de)activated; the
// thread's loop passes it on to the thread's OnActivate, and an inactive
// thread's event is reset so that it waits.
std::uint32_t __fastcall DirectX_CGameThread_SetActive(void* self, void* /*edx*/, std::uint32_t active) {
    GameThreadView* const thread = AsThread(self);
    const auto flag = static_cast<std::uint8_t>(active);
    Enter(thread);
    thread->requestedActive = flag;
    thread->requests |= kRequestActivation;
    Leave(thread);
    return reinterpret_cast<ThisFn>(flag != 0 ? kEventSet : kEventReset)(thread->event, nullptr);
}

S3RE_HOOK(0x005b64f0, DirectX_CGameThread_RequestStop, GameThreadArgFn, Original_DirectX_CGameThread_RequestStop,
          DirectX_CGameThread_RequestStop);

// Purpose: asks a game thread to stop with a result (its loop returns it).
std::uint32_t __fastcall DirectX_CGameThread_RequestStop(void* self, void* /*edx*/, std::uint32_t result) {
    GameThreadView* const thread = AsThread(self);
    Enter(thread);
    thread->stopResult = result;
    thread->requests |= kRequestStop;
    return Leave(thread);
}

S3RE_HOOK(0x005b63d0, DirectX_CGameThread_Main, GameThreadFn, Original_DirectX_CGameThread_Main,
          DirectX_CGameThread_Main);

// Purpose: the main loop of the logic, draw and network threads: handles
// the quit / stop / activation requests and otherwise runs one Step (or
// waits while the application is inactive).
std::uint32_t __fastcall DirectX_CGameThread_Main(void* self, void* /*edx*/) {
    GameThreadView* const thread = AsThread(self);
    for (;;) {
        Enter(thread);
        if ((thread->requests & kRequestQuit) != 0) {
            Leave(thread);
            return 0;
        }
        if ((thread->requests & kRequestStop) != 0) {
            thread->requests &= ~kRequestStop;
            Leave(thread);
            return thread->stopResult;
        }
        if ((thread->requests & kRequestActivation) != 0) {
            thread->requests &= ~kRequestActivation;
            // (the pushed dword: the flags' upper bytes, the requested state in AL)
            CallSlot(self, kSlotOnActivate, (thread->requests & 0xFFFFFF00u) | thread->requestedActive);
            Leave(thread);
            continue;
        }
        Leave(thread);
        if (thread->active == 0 && thread->waitInactive != 0) {
            void* const event = thread->event;
            using GetTimeoutFn = std::uint32_t(__fastcall*)(std::uint32_t kind);
            CallSlot(event, kSlotWait, S3RE_CALL_AS(kGetTimeout, DirectX_GetTimeout, GetTimeoutFn)(kTimeoutKind), 0);
        } else {
            CallSlot(self, kSlotStep);
        }
    }
}

S3RE_HOOK(0x005b5dc0, DirectX_CGameMainWindow_OnClose, WindowHandlerFn, Original_DirectX_CGameMainWindow_OnClose,
          DirectX_CGameMainWindow_OnClose);

// Purpose: WM_CLOSE of the game window: tells the application, then
// Windows' default handling.
std::uint32_t __fastcall DirectX_CGameMainWindow_OnClose(void* /*self*/, void* /*edx*/, void* window) {
    CallSlot(g_app.get(), kAppSlotClose);
    return g_importDefWindowProcA.get()(window, kWmClose, 0, 0);
}

S3RE_HOOK(0x005b5df0, DirectX_CGameMainWindow_OnPaint, WindowHandlerFn, Original_DirectX_CGameMainWindow_OnPaint,
          DirectX_CGameMainWindow_OnPaint);

// Purpose: WM_PAINT of the game window: validates it without drawing (the
// game draws through DirectDraw).
std::uint32_t __fastcall DirectX_CGameMainWindow_OnPaint(void* /*self*/, void* /*edx*/, void* window) {
    std::uint8_t paint[kPaintStructBytes];  // PAINTSTRUCT
    g_importBeginPaint.get()(window, paint);
    return g_importEndPaint.get()(window, paint);
}

S3RE_HOOK(0x005b5e20, DirectX_CGameMainWindow_OnSetCursor, WindowHandler4Fn,
          Original_DirectX_CGameMainWindow_OnSetCursor, DirectX_CGameMainWindow_OnSetCursor);

// Purpose: WM_SETCURSOR of the game window: Windows' default handling.
std::uint32_t __fastcall DirectX_CGameMainWindow_OnSetCursor(void* /*self*/, void* /*edx*/, void* window,
                                                             std::uint32_t cursorWindow, std::uint32_t hitTest,
                                                             std::uint32_t message) {
    return g_importDefWindowProcA.get()(window, kWmSetCursor, cursorWindow, MakeLong(hitTest, message));
}

S3RE_HOOK(0x005b5e50, DirectX_CGameMainWindow_OnSysCommand, WindowHandler4Fn,
          Original_DirectX_CGameMainWindow_OnSysCommand, DirectX_CGameMainWindow_OnSysCommand);

// Purpose: WM_SYSCOMMAND of the game window: the Alt key's menu (SC_KEYMENU)
// is swallowed, the rest goes to Windows.
std::uint32_t __fastcall DirectX_CGameMainWindow_OnSysCommand(void* /*self*/, void* /*edx*/, void* window,
                                                              std::uint32_t command, std::uint32_t x,
                                                              std::uint32_t y) {
    if ((command & kScMask) == kScKeyMenu) {
        return command;
    }
    return g_importDefWindowProcA.get()(window, kWmSysCommand, command, MakeLong(x, y));
}

S3RE_HOOK(0x005b8c00, DirectX_GetApplication, GetApplicationFn, Original_DirectX_GetApplication,
          DirectX_GetApplication);

// Purpose: the application object (g_app).
std::uint8_t* __cdecl DirectX_GetApplication() {
    return g_app.get();
}

}  // namespace s3re::game
