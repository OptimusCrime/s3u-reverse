#pragma once

// What the rest of the portable program asks of the game's window (windowing.cpp,
// messages.cpp, pointer.cpp) beyond system/windowing.h.

#include "system/geometry.h"

#include <cstddef>
#include <cstdint>
#include <functional>

namespace s3re::portable {

// Runs `work` on the thread that has the window and waits for it.
void OnWindowThread(const std::function<void()>& work);
// The size of the game's screen (the picture in the window), and a new one.
PixelSize GameScreen();
void SetGameScreen(int width, int height);

// Waits for objects (as WaitForSeveral, system/threads.h) or a message to this thread
// (then the answer is `count`), and looks at the platform's events meanwhile.
std::uint32_t WaitWithMessages(std::uint32_t count, void* const* handles, std::int32_t all,
                               std::uint32_t milliseconds);

// For scripts: a message for the game's window as if the mouse was at `at`, and no more
// messages from the real mouse and keyboard. False without a window.
bool GiveToWindow(std::uint32_t message, std::uintptr_t w, std::intptr_t l, PixelPoint at);
void DropRealInput();
// Asks every window to close, as the user would.
void CloseAllWindows();

// The movement of the mouse, for the game's mouse device (direct_input.cpp).
void SetMouseMovement(std::function<void(int x, int y)> moved);

}  // namespace s3re::portable
