#pragma once

// The game's main window (RTTI name CSiedlerMainWindow; Dirk\mainwindow.cpp).

#include "containers/dictionary.h"
#include "system/windowing.h"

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

struct CSiedlerMainWindow : framework::CGameMainWindow {
    CSiedlerMainWindow(CConsoleThread* consoleThread, MessageQueue* consoleQueue);  // 0x45aca0
    ~CSiedlerMainWindow() noexcept(false) override;                                 // 0x45ad60
    void Create(const std::string* title) override;                                 // 0x45ade0
    WindowClass* GetWindowClass(WindowClass* result) override;                      // 0x45aeb0
    // 0x45c820
    std::uintptr_t WindowProc(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                              std::uintptr_t lParam) override;
    std::uint32_t OnDestroy(SystemWindow* hwnd) override;  // 0x45c300
    // 0x45c780
    void OnActivateApp(SystemWindow* hwnd, std::uint32_t activate, std::uint32_t threadId) override;
    std::uint32_t OnClose(SystemWindow* hwnd) override;  // 0x45c2c0
    // 0x45c330
    std::uint32_t OnSetCursor(SystemWindow* hwnd, std::uint32_t cursorWindow, std::uint32_t hitTest,
                              std::uint32_t message) override;
    // 0x45b370
    virtual void OnKey(SystemWindow* hwnd, std::uint32_t key, std::uint32_t down, std::uint32_t repeat,
                       std::uint32_t flags);
    // 0x45b420
    virtual void OnChar(SystemWindow* hwnd, std::uint32_t character, std::uint32_t repeat);
    // 0x45b530
    virtual void OnSysKey(SystemWindow* hwnd, std::uint32_t key, std::uint32_t down, std::uint32_t repeat,
                          std::uint32_t flags);
    // 0x45b630
    virtual void OnLButtonDown(SystemWindow* hwnd, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y,
                               std::uint32_t keys);
    // 0x45b850
    virtual void OnLButtonUp(SystemWindow* hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t keys);
    // 0x45ba50
    virtual void OnRButtonDown(SystemWindow* hwnd, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y,
                               std::uint32_t keys);
    // 0x45bc70
    virtual void OnRButtonUp(SystemWindow* hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t keys);
    // 0x45be80
    virtual void OnMouseMove(SystemWindow* hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t keys);
    // 0x45c200
    virtual void OnNcMouseMove(SystemWindow* hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t hitTest);
    // 0x45c0a0
    virtual void OnNcLButtonDown(SystemWindow* hwnd, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y,
                                 std::uint32_t hitTest);
    // 0x45c0f0
    virtual void OnNcLButtonUp(SystemWindow* hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t hitTest);
    // 0x45c140
    virtual void OnNcRButtonDown(SystemWindow* hwnd, std::uint32_t doubleClick, std::uint32_t x, std::uint32_t y,
                                 std::uint32_t hitTest);
    // 0x45c1a0
    virtual void OnNcRButtonUp(SystemWindow* hwnd, std::uint32_t x, std::uint32_t y, std::uint32_t hitTest);
    virtual void OnNcPaint(SystemWindow* /*hwnd*/, std::uint32_t /*region*/) {}  // 0x45c380
    virtual std::uint32_t OnNcActivate(SystemWindow* /*hwnd*/, std::uint32_t /*active*/, std::uint32_t /*a*/,
                                       std::uint32_t /*b*/) {
        return 1;
    }  // 0x45c390
    // 0x45b0d0
    virtual void OnDisplayChange(SystemWindow* hwnd, std::uint32_t bits, std::uint32_t width, std::uint32_t height);
    // 0x45c350
    virtual void OnMciNotify(SystemWindow* hwnd, std::uint32_t flags, std::uint32_t device);
    virtual void SetGameCursor(SystemWindow* hwnd, std::uint32_t id);                 // 0x45c3a0
    virtual void SetSoftwareCursor(SystemWindow* hwnd, gfx::CMouseSurface* surface);  // 0x45c700
    // 0x45c860
    virtual std::uintptr_t OnMessage(SystemWindow* hwnd, std::uint32_t message, std::uintptr_t wParam,
                                     std::uintptr_t lParam);

    CConsoleThread* console_thread;
    MessageQueue* console_queue;  // the input messages go here
    framework::CDIMouse* mouse;   // the DirectInput mouse (acquired and released by OnActivateApp), or null
    std::uint8_t modifiers;       // the modifier keys held: bit 0 Shift, 1 Alt, 2 Ctrl
    std::uint8_t unk015[3];
    std::uint32_t style;  // the window's style
    std::uint8_t active;  // input messages are posted only while set
    std::uint8_t unk01d[3];
    std::uint32_t mouse_mode;    // 1: the right button clips the cursor, and closing waits while the window is inactive
    std::uint8_t close_pending;  // set by OnClose instead of closing (mouse mode 1, inactive)
    std::uint8_t signal_queue;   // MessageQueue::Push's signal argument
    std::uint8_t unk026[2];
    std::uint32_t game_cursor;  // the game cursor's resource number, -1: hidden
    void* cursor;               // the Windows cursor OnSetCursor sets
    // the right button is held with the clip (OnActivateApp posts a right-up message when set)
    std::uint8_t clip_button_held;
    std::uint8_t unk031[3];
    std::int32_t mouse_dx;  // the mouse movement collected from DirectInput (PostMouseDelta)
    std::int32_t mouse_dy;
    std::uint8_t lead_byte_waits;  // 1 while a double-byte character's lead byte waits
    char typed_bytes[2];           // the character's bytes
    std::uint8_t unk03f;
    gfx::CMouseSurface* mouse_surface;  // the software cursor, or null
    std::uint8_t cursor_hidden;         // the Windows cursor is hidden
    std::uint8_t unk045[3];
    containers::Dictionary<std::int32_t, void*> cursor_cache;  // the loaded cursors by id

    void ClipCursorToPoint();
    void FlushMouseDelta();
    void OnMouseData(const framework::DirectInputEvent* data);
    void PostMouseDelta(std::int32_t dx, std::int32_t dy, std::uint32_t post);
    void ReleaseCursorClip();

    std::uint32_t SetActiveMode(std::uint32_t mode, std::uint32_t active);

    bool IsRightButtonHeld() const;
    void SetMouse(framework::CDIMouse* mouse);
};

// The input message the window posts to the console queue.
struct InputMessage {
    std::uint8_t
        type;  // 1 / 2 key down / up, 3 character, 0x10 / 0x11 left button down (double click), 0x12 up, 0x13 / 0x14 right button down, 0x15 up, 0x16 mouse move, 0x17 mouse movement (DirectInput), 0x20 MCI notification
    std::uint8_t modifiers;  // the window's modifier keys
    std::uint8_t value;      // (0x20: the MCI notification flags)
    std::uint8_t unk03;
    std::uint8_t key;  // key down / up: the virtual key; a character: its byte
    std::uint8_t unk05[3];
    std::int16_t x;
    std::int16_t y;
    std::uint8_t unk0c[8];
};
static_assert(sizeof(InputMessage) == 0x14);
static_assert(offsetof(InputMessage, x) == 0x08);

}  // namespace s3re::game
