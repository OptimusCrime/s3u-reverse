#pragma once

// Windows and their messages as the system's window functions take them.

#include "system/geometry.h"
#include "system/handles.h"

#include <cstdint>

namespace s3re {

// The function that gets a window's messages.
using WindowProcedure = std::intptr_t(__stdcall*)(SystemWindow* window, std::uint32_t message, std::uintptr_t w,
                                                  std::intptr_t l);

// What the windows of a class have in common.
struct WindowClass {
    std::uint32_t style;
    WindowProcedure procedure;
    std::int32_t class_extra_bytes;
    std::int32_t window_extra_bytes;
    void* program;
    void* icon;
    void* cursor;
    void* background;
    const char* menu_name;
    const char* name;
};

// The same with its size in front and a small icon.
struct SizedWindowClass {
    std::uint32_t bytes;
    std::uint32_t style;
    WindowProcedure procedure;
    std::int32_t class_extra_bytes;
    std::int32_t window_extra_bytes;
    void* program;
    void* icon;
    void* cursor;
    void* background;
    const char* menu_name;
    const char* name;
    void* small_icon;
};

// A window to be made.
struct WindowCreation {
    void* parameter;
    void* program;
    void* menu;
    void* parent;
    std::int32_t height;
    std::int32_t width;
    std::int32_t y;
    std::int32_t x;
    std::uint32_t style;
    const char* title;
    const char* class_name;
    std::uint32_t extended_style;
};

// A message of a thread's queue.
struct QueuedMessage {
    SystemWindow* window;
    std::uint32_t message;
    std::uintptr_t w;
    std::intptr_t l;
    std::uint32_t time;
    PixelPoint cursor;
};

// What a window repaints, while it does.
struct WindowPainting {
    DeviceContext device;
    std::int32_t erase;
    PixelRect area;
    std::int32_t restore;
    std::int32_t incremental;
    std::uint8_t reserved[32];
};

// Messages every window gets.
constexpr std::uint32_t kWindowCreated = 1;
constexpr std::uint32_t kWindowDestroyed = 2;

constexpr std::int32_t kAnyPlace = static_cast<std::int32_t>(0x80000000);  // the system chooses a window's place or size
constexpr std::uint32_t kLeaveInQueue = 0;                                 // look at a message without taking it

// What the system is asked to measure.
constexpr std::int32_t kScreenWidthMetric = 0;
constexpr std::int32_t kScreenHeightMetric = 1;

// The kinds of message boxes.
constexpr std::uint32_t kBoxOk = 0;
constexpr std::uint32_t kBoxError = 0x10;
constexpr std::uint32_t kBoxInFrontOfAll = 0x1000;

// Icons and cursors are named by a number where a text is expected.
__forceinline const char* ResourceName(std::uintptr_t number) {
    return reinterpret_cast<const char*>(static_cast<std::uintptr_t>(static_cast<std::uint16_t>(number)));
}

// Functions (Windows' own names: system/windowing.cpp).

// Makes a kind of window known.
std::uint16_t AddWindowClass(const void* windowClass);
// The same, with a SizedWindowClass.
std::uint16_t AddSizedWindowClass(const void* windowClass);
// Opens a window.
void* NewWindow(std::uint32_t exStyle, const char* className, const char* title, std::uint32_t style, std::int32_t x,
                std::int32_t y, std::int32_t width, std::int32_t height, void* parent, void* menu, void* instance,
                void* param);
// Closes it.
int DropWindow(void* handle);
// Shows, hides, shrinks it.
int ChangeWindowShow(void* window, std::int32_t show);
// Its place and size.
std::int32_t PlaceWindow(void* window, std::int32_t x, std::int32_t y, std::int32_t width, std::int32_t height,
                         std::int32_t repaint);
// One of the values a window keeps, by number.
std::intptr_t WindowValue(void* window, std::int32_t index);
// Changes it.
std::intptr_t SetWindowValue(void* window, std::int32_t index, std::intptr_t value);
// The size of its inside.
std::int32_t InsideOfWindow(void* window, void* rect);
// A point inside it, as a point on the screen.
std::int32_t PointOnScreen(void* window, void* point);
// Starts repainting it.
void* StartPainting(void* window, void* paint);
// Ends that.
std::uint32_t StopPainting(void* window, void* paint);
// The thread's next message; waits for one.
int NextMessage(void* message, void* window, std::uint32_t first, std::uint32_t last);
// The same without waiting.
int LookForMessage(void* msg, void* window, std::uint32_t first, std::uint32_t last, std::uint32_t remove);
// Adds the character messages of a key.
std::int32_t MakeCharacters(const void* message);
// Gives a message to its window's procedure.
std::int32_t DeliverMessage(const void* message);
// What every window does with a message.
std::uintptr_t AnswerAsUsual(void* window, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam);
// Puts a message into a window's queue.
int PostToWindow(void* window, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam);
// Calls a window's procedure and waits for the answer.
std::int32_t SendToWindow(void* window, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam);
// The same, but not longer than this.
std::uint32_t SendToWindowWithin(void* window, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam,
                                 std::uint32_t flags, std::uint32_t timeout, std::uintptr_t* result);
// Puts a message into a thread's queue.
int PostToThread(std::uint32_t thread, std::uint32_t message, std::uintptr_t wParam, std::uintptr_t lParam);
// Tells the thread's message loop to end.
void PostQuit(std::int32_t exitCode);
// A measure of the screen, by number.
std::int32_t SystemMeasure(std::int32_t index);
// A message the user has to answer.
int AskUser(void* window, const char* text, const char* caption, std::uint32_t type);
// An icon of the program.
void* LoadIconPicture(void* instance, std::uintptr_t name);
// A mouse pointer of the program or the system.
void* LoadPointerPicture(void* instance, const char* name);
// The mouse pointer's picture; returns the one before.
void* SetPointerPicture(void* cursor);
// Shows (1) or hides (0) the pointer; both are counted.
std::int32_t CountPointerShown(std::int32_t show);
// Where it is on the screen.
std::int32_t PointerPlace(void* point);
// Where it was at the last message.
std::uint32_t PointerPlaceOfMessage();
// Keeps it in a rectangle; null: lets it go.
std::int32_t KeepPointerInside(const void* rect);

}  // namespace s3re
