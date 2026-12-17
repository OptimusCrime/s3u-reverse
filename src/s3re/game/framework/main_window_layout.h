#pragma once

// The fields of CSiedlerMainWindow (RTTI name; the game's main window,
// 0xc8 bytes, vtable 0x657238; Dirk\mainwindow.cpp) that our members use.
// Built by CConsoleThread::vf04 (0x404c53) with the console thread and its
// console queue; the constructor 0x45aca0 sets the defaults noted here.
// Members in main_window.cpp.

#include "watcom/skip_list.h"

#include "game/framework/framework_layout.h"
#include "game/framework/virtuals.h"
#include "game/graphics/mouse_surface_layout.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game {

#pragma pack(push, 1)
// A Win32::CWindowBase (+0x00 the vtable 0x657238, +0x04 the window handle,
// Folded_GetMember4).
struct CSiedlerMainWindowFields : framework::CWindowBase {
    ConsoleThreadFields* console_thread;  // +0x08 the CConsoleThread (constructor argument 1)
    MessageQueue* console_queue;  // +0x0c the console queue the input messages go to (MessageQueue::Push;
                                  //       constructor argument 2)
    std::uint32_t mouse;          // +0x10 the DirectInput mouse (acquired / unacquired by OnActivateApp); 0 at first
    std::uint8_t modifiers;       // +0x14 the modifier keys held (OnKey: bit 0 Shift, 1 Alt, 2 Ctrl); byte 1
                                  //       of every input message
    std::uint8_t unk015[3];
    std::uint32_t unk18;          // +0x18 0x90c80000 from the constructor
    std::uint8_t active;          // +0x1c input messages are posted only while set
    std::uint8_t unk01d[3];
    std::uint32_t mouse_mode;     // +0x20 1: the mouse buttons also clip the cursor (0x45cf20 / 0x45d2a0) and
                                  //       closing is deferred while inactive (OnClose)
    std::uint8_t close_pending;   // +0x24 set by OnClose instead of closing (mouse mode 1, inactive)
    std::uint8_t signal_queue;    // +0x25 MessageQueue::Push's signal argument (1 from the constructor)
    std::uint8_t unk026[2];
    std::uint32_t unk28;          // +0x28 0x73 from the constructor (SetSoftwareCursor passes it to slot 28)
    std::uint32_t cursor;         // +0x2c the cursor OnSetCursor sets (SetCursor)
    std::uint8_t unk30;           // +0x30 the right button is held with the clip (set by 0x45cf20; OnActivateApp posts a right-up message when set)
    std::uint8_t unk031[3];
    std::int32_t mouse_dx;        // +0x34 the mouse movement collected from DirectInput (PostMouseDelta)
    std::int32_t mouse_dy;        // +0x38
    std::uint8_t char_bytes[3];   // +0x3c OnChar: 1 while a double-byte character's lead byte waits; +0x3d,
                                  //       +0x3e its bytes (mbtowc's input)
    std::uint8_t unk03f;
    gfx::CMouseSurface* mouse_surface;  // +0x40 a Dirk::CMouseSurface (the software cursor; OnNcMouseMove moves it)
    std::uint8_t cursor_hidden;   // +0x44 the Windows cursor is hidden (ShowCursor; OnDestroy / SetSoftwareCursor)
    std::uint8_t unk045[3];
    watcom::SkipNonTempBase cursor_cache;  // +0x48 WCValSkipListDict<int, HICON>: the loaded cursors
    std::uint32_t cached_cursor_id;  // +0xc0 the dictionary's key buffer ...
    std::uint32_t cached_cursor;     // +0xc4 ... and its value

    framework::SiedlerWindowVirtuals& Virtual() { return *reinterpret_cast<framework::SiedlerWindowVirtuals*>(this); }

    // <generated methods: python tools/class_methods.py gen>
    void FlushMouseDelta();
    std::uint32_t OnClose(std::uint32_t hwnd);
    void OnMciNotify(std::uint32_t arg2, std::uint32_t flags, std::uint32_t arg4);
    std::uint32_t OnMessage(std::uint32_t hwnd, std::uint32_t message, std::uint32_t wParam, std::uint32_t lParam);
    void OnMouseData(const std::uint32_t* data);
    void OnNcLButtonDown(std::uint32_t arg2, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y, std::uint32_t arg6);
    void OnNcLButtonUp(std::uint32_t arg2, std::uint32_t x, std::uint32_t y, std::uint32_t arg5);
    void OnNcMouseMove(std::uint32_t hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t arg5);
    void OnNcRButtonDown(std::uint32_t arg2, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y, std::uint32_t arg6);
    void OnNcRButtonUp(std::uint32_t arg2, std::uint32_t x, std::uint32_t y, std::uint32_t arg5);
    void PostMouseDelta(std::int32_t dx, std::int32_t dy, std::uint32_t post);
    std::uint32_t SetActiveMode(std::uint32_t mode, std::uint32_t active);
    std::uint32_t WindowProc(std::uint32_t hwnd, std::uint32_t message, std::uint32_t wParam, std::uint32_t lParam);
    std::uint32_t IsRightButtonHeld() const;
    // </generated methods>
};
#pragma pack(pop)
static_assert(offsetof(CSiedlerMainWindowFields, console_queue) == 0x0c);
static_assert(offsetof(CSiedlerMainWindowFields, modifiers) == 0x14);
static_assert(offsetof(CSiedlerMainWindowFields, active) == 0x1c);
static_assert(offsetof(CSiedlerMainWindowFields, mouse_mode) == 0x20);
static_assert(offsetof(CSiedlerMainWindowFields, signal_queue) == 0x25);
static_assert(offsetof(CSiedlerMainWindowFields, cursor) == 0x2c);
static_assert(offsetof(CSiedlerMainWindowFields, mouse_dx) == 0x34);
static_assert(offsetof(CSiedlerMainWindowFields, char_bytes) == 0x3c);
static_assert(offsetof(CSiedlerMainWindowFields, mouse_surface) == 0x40);
static_assert(offsetof(CSiedlerMainWindowFields, cursor_hidden) == 0x44);
static_assert(offsetof(CSiedlerMainWindowFields, cursor_cache) == 0x48);
static_assert(sizeof(CSiedlerMainWindowFields) == 0xc8);

// The input message the window posts to the console queue (5 dwords; only
// the bytes named here are written, the rest are the original's stack
// leftovers).
struct InputMessage {
    std::uint8_t type;       // +0x00 0x10/0x11 left button down (double click), 0x12 up, 0x13/0x14 right
                             //       button down, 0x15 up, 0x16 mouse move, 0x17 mouse movement (DirectInput),
                             //       0x20 MCI notification; 1 / 2 key down / up (main_window_input.cpp)
    std::uint8_t modifiers;  // +0x01 the window's modifier keys
    std::uint8_t value;      // +0x02 (0x20: the MCI notification flags)
    std::uint8_t unk03;
    std::uint8_t key;        // +0x04 1 / 2 (key down / up): the virtual key
    std::uint8_t unk05[3];
    std::int16_t x;          // +0x08
    std::int16_t y;          // +0x0a
    std::uint8_t unk0c[8];
};
static_assert(sizeof(InputMessage) == 0x14);
static_assert(offsetof(InputMessage, x) == 0x08);

}  // namespace s3re::game

#include "game/framework/main_window_methods.h"
