#pragma once

// Windows and their messages as the system's window functions take them.

#include "system/geometry.h"
#include "system/handles.h"

#include <cstdint>

namespace s3re {

// What the windows of a class have in common.
struct WindowClass {
    std::uint32_t style;
    std::uintptr_t procedure;  // a code address (S3RE_CODE)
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
    std::uintptr_t procedure;  // a code address (S3RE_CODE)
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

}  // namespace s3re
