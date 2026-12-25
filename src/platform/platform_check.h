#pragma once

// Windows' part of the platform check (platform_check_input.cpp): real key presses and mouse
// movements, as a user makes them, and what the screen shows afterwards.

#include <cstdint>
#include <string>
#include <vector>

namespace s3re::platform_check {

// False: our window is not the one in front, so nothing was sent.
bool PressKey(std::uint32_t scanCode, bool down);  // bit 8: an extended key
bool MoveMouse(int x, int y);                      // by so much
bool PressButton(int button, bool down);           // 0 left, 1 right, 2 middle
void PutPointer(int x, int y);                     // on the screen
void WherePointer(int* x, int* y);
std::string DescribePointer();  // whether it is shown, its size and its pixels' sum
bool CloseWindow();             // as with the window's x
std::vector<std::uint32_t> ReadScreen(int* width, int* height);
bool IsInFront();

}  // namespace s3re::platform_check
