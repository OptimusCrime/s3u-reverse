#pragma once

// Scripted input as real window messages (input_inject.cpp): mouse buttons,
// mouse moves, keys and characters delivered to the game's own window
// procedure, from inside the process. Nothing goes to the desktop (no
// SendInput, no mouse_event, no SetCursorPos); the user's mouse and
// keyboard stay theirs. Tooling: works the same with --original.

#include <windows.h>

#include <cstdint>

namespace s3re::tooling {

// Installs the GetMessagePos detour when an input script or a menu script
// is set (called once when the DLL loads).
void InstallInputInjection();

// Mouse messages (WM_MOUSEMOVE, WM_LBUTTONDOWN, ...) at the game's screen
// point (x, y): the client point that ClientToScreen turns into (x, y) is
// sent, so a windowed game sees the same coordinates as a full-screen one.
// `keys` is the message's wParam (MK_LBUTTON, ...). Returns false when the
// game window was not found or did not answer in time.
bool InjectMouse(unsigned message, std::uint32_t keys, int x, int y);

// WM_KEYDOWN / WM_KEYUP with the virtual key `vk`.
bool InjectKey(unsigned vk, bool down);

// WM_CHAR with the character `ch`.
bool InjectChar(unsigned ch);

// Any window message, as given (input-script action `msg`).
bool InjectMessage(unsigned message, std::uintptr_t wParam, std::intptr_t lParam);

// A left (or right) click at (x, y): WM_MOUSEMOVE, button down, button up.
void InjectClick(int x, int y, bool right);

// The screen rect of a UI object (a control or group of the CScreenElement
// family: its vbptr at +4 leads to the CScreenElement virtual base, whose
// rect is at +8).
RECT ControlRect(std::uintptr_t object);

// The middle of cell (line, column) of a CListView (lines at +0xec, count
// +0xf8, 0x14 bytes each: +4 height, +8 y; columns at +0xd0, count +0xdc,
// 0x20 bytes each: +8 width, +0x14 x; screen coordinates). False when
// there is no such cell.
bool ListViewCellCenter(std::uintptr_t view, std::uint32_t line, std::uint32_t column, int* x, int* y);

// The middle of visible line `line` of a CListBox (from its element: the
// item rect at -0x48, line height -0x50, first visible line -0x34).
void ListBoxLineCenter(std::uintptr_t listBox, std::uint32_t line, int* x, int* y);

// The game's screen point of the last injected mouse message (GetMessagePos
// answers it while an injected message is handled).
void LastInjectedPoint(int* x, int* y);

}  // namespace s3re::tooling
