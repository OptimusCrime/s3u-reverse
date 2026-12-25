#pragma once

// What windowing.cpp, messages.cpp and pointer.cpp share.
//
// The game's one visible window is the platform's (platform/platform.h); the others
// (the CD music's) only get messages. Every thread has its queue. The platform's
// events become messages when the window's thread asks for messages or waits for them.
//
// "The screen" the game sees is the picture in the window: positions on it and in the
// window are the same.

#include "system/geometry.h"
#include "system/handles.h"

#include <atomic>
#include <cstdint>
#include <vector>

namespace s3re::portable::windows {

// Messages' numbers. The game gets them in its window procedures and compares them.
constexpr std::uint32_t kCloseWindow = 0x10;
constexpr std::uint32_t kQuitLoop = 0x12;
constexpr std::uint32_t kProgramActive = 0x1c;
constexpr std::uint32_t kScreenChanged = 0x7e;
constexpr std::uint32_t kFrameCreated = 0x81;
constexpr std::uint32_t kFrameDestroyed = 0x82;
constexpr std::uint32_t kKeyPressed = 0x100;
constexpr std::uint32_t kKeyReleased = 0x101;
constexpr std::uint32_t kCharacterTyped = 0x102;
constexpr std::uint32_t kKeyPressedWithAlt = 0x104;
constexpr std::uint32_t kKeyReleasedWithAlt = 0x105;
constexpr std::uint32_t kWindowMenuCommand = 0x112;
constexpr std::uint32_t kMouseMoved = 0x200;
constexpr std::uint32_t kLeftPressed = 0x201;  // then released and pressed twice; the right and the middle button follow
constexpr std::uint32_t kMessagesPerButton = 3;
constexpr std::uintptr_t kMenuClose = 0xf060;  // of kWindowMenuCommand

constexpr std::uint32_t kForever = 0xffffffff;

using WindowProcedure = std::intptr_t(__stdcall*)(SystemWindow* window, std::uint32_t message, std::uintptr_t w,
                                                  std::intptr_t l);

struct Class {
    std::uint32_t style;
    WindowProcedure procedure;
    std::int32_t extraBytes;
};

struct Window {
    Class kind;
    std::uint32_t thread;
    std::intptr_t style;
    std::vector<std::uint8_t> extra;
};

// The window of a handle, or null (and the system's error). Under Lock().
Window* Find(void* window);

// The window on the screen and its thread (0: none yet).
extern std::atomic<SystemWindow*> g_shown;
extern std::atomic<std::uint32_t> g_shownThread;

extern std::atomic<std::int32_t> g_mouseX;
extern std::atomic<std::int32_t> g_mouseY;

// Calls a window's procedure on this thread; 0 without such a window.
std::intptr_t Call(void* window, std::uint32_t message, std::uintptr_t w, std::intptr_t l);
// The window thread's look at the platform; nothing on the others.
void Pump();
// Sends a message to the shown window from its thread's next look at its messages, without
// waiting: that thread may be waiting for this one.
void SendToShownLater(std::uint32_t message, std::uintptr_t w, std::intptr_t l);

// Brings the pointer's picture to the platform when it has changed (the window's thread);
// `PointerChanged`: it has to be brought again.
void ShowPointer();
void PointerChanged();

// Two numbers of 16 bits in one, as messages have a point.
inline std::intptr_t PointParameter(int x, int y) {
    return static_cast<std::intptr_t>((y & 0xffff) << 16 | (x & 0xffff));
}

}  // namespace s3re::portable::windows
