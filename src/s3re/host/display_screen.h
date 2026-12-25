#pragma once

// The screen under our own DirectDraw (host/display.cpp): the window the picture is shown
// in and the display's mode. display_screen_windows.cpp is Windows'; the portable program
// has portable/display_screen.cpp.

#include <cstdint>
#include <mutex>
#include <vector>

namespace s3re::host::screen {

struct Size {
    std::uint32_t width;
    std::uint32_t height;
};

// Guards the pixels against an exchange of the flip chain while they are copied, and the
// screen's state.
std::recursive_mutex& Lock();

void Prepare();  // when the program starts
Size DesktopSize();
std::vector<Size> Sizes();  // the display's own
// The game's mode, or the desktop's while there is none.
Size GameSize();
bool HasMode();
// The game's window (an HWND): it covers the screen.
void UseWindow(void* window);
void EnterMode(Size size);
void LeaveMode();
// `pixels`: RGB 565, each row a whole number of dwords.
void Show(const std::uint8_t* pixels, Size size);
void WaitForRefresh();

}  // namespace s3re::host::screen
