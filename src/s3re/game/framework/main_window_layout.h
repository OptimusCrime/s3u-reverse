#pragma once

// The fields of CSiedlerMainWindow (RTTI name; the game's main window,
// 0xc8 bytes, vtable 0x657238; Dirk\mainwindow.cpp) that our members use.
// Built by CConsoleThread::vf04 (0x404c53) with the console thread and its
// console queue; the constructor 0x45aca0 sets the defaults noted here.
// Members in main_window.cpp.

#include "system/windowing.h"
#include "watcom/skip_list_nodes.h"

#include "game/framework/framework_layout.h"
#include "game/framework/virtuals.h"
#include "game/graphics/mouse_surface_layout.h"

#include <cstddef>
#include <cstdint>
#include <string>

// One buffered DirectInput event (complete in game/framework/direct_input.h).
namespace s3re::game::framework {
struct DirectInputEvent;
}

namespace s3re::game {

// A DirectX::CGameMainWindow (+0x00 the vtable 0x657238, +0x04 the window handle,
// LobbyIdObject::GetId).
struct CSiedlerMainWindow : framework::CGameMainWindow {
    CSiedlerMainWindow(CConsoleThread* consoleThread, MessageQueue* consoleQueue);  // 0x45aca0
    ~CSiedlerMainWindow() noexcept(false) override;                                 // 0x45ad60; slot 0: 0x45ad40
    void Create(const std::string* title) override;                                 // slot 1: 0x45ade0
    WindowClass* GetWindowClass(WindowClass* result) override;                      // slot 2: 0x45aeb0
    // slot 3: 0x45c820
    std::uintptr_t WindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                              std::uintptr_t lParam) override;
    std::uint32_t OnDestroy(SystemWindow* hwnd) override;  // slot 4: 0x45c300
    // slot 5: 0x45c780
    std::uint32_t OnActivateApp(SystemWindow* hwnd, std::uint32_t activate, std::uint32_t threadId) override;
    std::uint32_t OnClose(SystemWindow* hwnd) override;  // slot 6: 0x45c2c0
    // slot 9: 0x45c330
    std::uint32_t OnSetCursor(SystemWindow* hwnd, std::uint32_t cursorWindow, std::uint32_t hitTest,
                              std::uint32_t message) override;
    // slot 11: 0x45b370
    virtual void OnKey(SystemWindow* hwnd, std::uint32_t key, std::uint32_t down, std::uint32_t repeat,
                       std::uint32_t flags);
    // slot 12: 0x45b420
    virtual void OnChar(SystemWindow* hwnd, std::uint32_t character, std::uint32_t repeat);
    // slot 13: 0x45b530
    virtual std::uint32_t OnSysKey(SystemWindow* hwnd, std::uint32_t key, std::uint32_t down, std::uint32_t repeat,
                                   std::uint32_t flags);
    // slot 14: 0x45b630
    virtual void OnLButtonDown(SystemWindow* hwnd, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y,
                               std::uint32_t keys);
    // slot 15: 0x45b850
    virtual void OnLButtonUp(SystemWindow* hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t keys);
    // slot 16: 0x45ba50
    virtual void OnRButtonDown(SystemWindow* hwnd, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y,
                               std::uint32_t keys);
    // slot 17: 0x45bc70
    virtual void OnRButtonUp(SystemWindow* hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t keys);
    // slot 18: 0x45be80
    virtual void OnMouseMove(SystemWindow* hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t keys);
    // slot 19: 0x45c200
    virtual void OnNcMouseMove(SystemWindow* hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t hitTest);
    // slot 20: 0x45c0a0
    virtual void OnNcLButtonDown(SystemWindow* hwnd, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y,
                                 std::uint32_t hitTest);
    // slot 21: 0x45c0f0
    virtual void OnNcLButtonUp(SystemWindow* hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t hitTest);
    // slot 22: 0x45c140
    virtual void OnNcRButtonDown(SystemWindow* hwnd, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y,
                                 std::uint32_t hitTest);
    // slot 23: 0x45c1a0
    virtual void OnNcRButtonUp(SystemWindow* hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t hitTest);
    virtual void OnNcPaint(SystemWindow* /*hwnd*/, std::uint32_t /*region*/) {
    }  // slot 24: 0x45c380 (a shared empty function)
    virtual std::uint32_t OnNcActivate(SystemWindow* /*hwnd*/, std::uint32_t /*active*/, std::uint32_t /*a*/,
                                       std::uint32_t /*b*/) {
        return 1;
    }  // slot 25: 0x45c390
    // slot 26: 0x45b0d0
    virtual void* OnDisplayChange(SystemWindow* hwnd, std::uint32_t bits, std::uint32_t width, std::uint32_t height);
    // slot 27: 0x45c350
    virtual void OnMciNotify(SystemWindow* hwnd, std::uint32_t flags, std::uint32_t device);
    virtual void SetGameCursor(SystemWindow* hwnd, std::uint32_t id);                          // slot 28: 0x45c3a0
    virtual std::uint32_t SetSoftwareCursor(SystemWindow* hwnd, gfx::CMouseSurface* surface);  // slot 29: 0x45c700
    // slot 30: 0x45c860
    virtual std::uintptr_t OnMessage(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                                     std::uintptr_t lParam);

    CConsoleThread* console_thread;  // +0x08 the CConsoleThread (constructor argument 1)
    MessageQueue* console_queue;     // +0x0c the console queue the input messages go to (MessageQueue::Push;
                                     //       constructor argument 2)
    framework::CDIMouse* mouse;      // +0x10 the DirectInput mouse (acquired / unacquired by OnActivateApp); 0 at first
    std::uint8_t modifiers;          // +0x14 the modifier keys held (OnKey: bit 0 Shift, 1 Alt, 2 Ctrl); byte 1
                                     //       of every input message
    std::uint8_t unk015[3];
    std::uint32_t unk18;  // +0x18 0x90c80000 from the constructor
    std::uint8_t active;  // +0x1c input messages are posted only while set
    std::uint8_t unk01d[3];
    std::uint32_t mouse_mode;    // +0x20 1: the mouse buttons also clip the cursor (0x45cf20 / 0x45d2a0) and
                                 //       closing is deferred while inactive (OnClose)
    std::uint8_t close_pending;  // +0x24 set by OnClose instead of closing (mouse mode 1, inactive)
    std::uint8_t signal_queue;   // +0x25 MessageQueue::Push's signal argument (1 from the constructor)
    std::uint8_t unk026[2];
    std::uint32_t unk28;  // +0x28 0x73 from the constructor (SetSoftwareCursor passes it to slot 28)
    void* cursor;         // +0x2c the HCURSOR OnSetCursor sets (SetCursor)
    // +0x30 the right button is held with the clip (set by 0x45cf20; OnActivateApp posts a right-up message when set)
    std::uint8_t unk30;
    std::uint8_t unk031[3];
    std::int32_t mouse_dx;         // +0x34 the mouse movement collected from DirectInput (PostMouseDelta)
    std::int32_t mouse_dy;         // +0x38
    std::uint8_t lead_byte_waits;  // +0x3c OnChar: 1 while a double-byte character's lead byte waits
    char typed_bytes[2];           // +0x3d OnChar: the character's bytes (mbtowc's input)
    std::uint8_t unk03f;
    gfx::CMouseSurface* mouse_surface;  // +0x40 a Dirk::CMouseSurface (the software cursor; OnNcMouseMove moves it)
    std::uint8_t cursor_hidden;  // +0x44 the Windows cursor is hidden (ShowCursor; OnDestroy / SetSoftwareCursor)
    std::uint8_t unk045[3];
    watcom::SkipListDict<void*> cursor_cache;  // +0x48 WCValSkipListDict<int, HICON>: the loaded cursors by id

    void ClipCursorToPoint();
    void FlushMouseDelta();
    void OnMouseData(const framework::DirectInputEvent* data);
    void PostMouseDelta(std::int32_t dx, std::int32_t dy, std::uint32_t post);
    void ReleaseCursorClip();

    std::uint32_t SetActiveMode(std::uint32_t mode, std::uint32_t active);

    // <generated methods: python tools/class_methods.py gen>
    std::uint32_t IsRightButtonHeld() const;
    // </generated methods>
};
static_assert(sizeof(void*) != 4 || offsetof(CSiedlerMainWindow, console_queue) == 0x0c);
static_assert(sizeof(void*) != 4 || offsetof(CSiedlerMainWindow, modifiers) == 0x14);
static_assert(sizeof(void*) != 4 || offsetof(CSiedlerMainWindow, active) == 0x1c);
static_assert(sizeof(void*) != 4 || offsetof(CSiedlerMainWindow, mouse_mode) == 0x20);
static_assert(sizeof(void*) != 4 || offsetof(CSiedlerMainWindow, signal_queue) == 0x25);
static_assert(sizeof(void*) != 4 || offsetof(CSiedlerMainWindow, cursor) == 0x2c);
static_assert(sizeof(void*) != 4 || offsetof(CSiedlerMainWindow, mouse_dx) == 0x34);
static_assert(sizeof(void*) != 4 || offsetof(CSiedlerMainWindow, lead_byte_waits) == 0x3c);
static_assert(sizeof(void*) != 4 || offsetof(CSiedlerMainWindow, mouse_surface) == 0x40);
static_assert(sizeof(void*) != 4 || offsetof(CSiedlerMainWindow, cursor_hidden) == 0x44);
static_assert(sizeof(void*) != 4 || offsetof(CSiedlerMainWindow, cursor_cache) == 0x48);
static_assert(sizeof(void*) != 4 || sizeof(CSiedlerMainWindow) == 0xc8);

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
    std::uint8_t key;  // +0x04 1 / 2 (key down / up): the virtual key
    std::uint8_t unk05[3];
    std::int16_t x;  // +0x08
    std::int16_t y;  // +0x0a
    std::uint8_t unk0c[8];
};
static_assert(sizeof(InputMessage) == 0x14);
static_assert(offsetof(InputMessage, x) == 0x08);

}  // namespace s3re::game

#include "game/framework/main_window_methods.h"
