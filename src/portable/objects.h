#pragma once

// For the files that still have Windows' names (windows_drawing.cpp, windows_window.cpp,
// direct_input.cpp, input_inject.cpp, display_screen.cpp, cd_audio_tracks.cpp): our windows.h, the
// neutral helpers, and what the window offers. Goes with them.

#include "windows.h"

#include "system/objects.h"
#include "system/texts.h"

#include <cstdint>
#include <functional>

namespace s3re::portable {

// Runs `work` on the thread that has the window and waits for it (windows_window.cpp).
void OnWindowThread(const std::function<void()>& work);
// The size of the game's screen (the picture in the window), and a new one.
SIZE GameScreen();
void SetGameScreen(int width, int height);
// For scripts: a message for the game's window as if the mouse was at `at`, and no more
// messages from the real mouse and keyboard. False without a window.
bool GiveToWindow(UINT message, WPARAM wParam, LPARAM lParam, POINT at);
void DropRealInput();
// The movement of the mouse, for DirectInput (direct_input.cpp).
void SetMouseMovement(std::function<void(int x, int y)> moved);
// A resource of S3.EXE: its bytes, or null.
const std::uint8_t* ResourceOf(unsigned type, unsigned name, std::size_t* bytes);

}  // namespace s3re::portable
