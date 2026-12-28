#pragma once

// The system under the portable program (docs/portable_plan.md, step 3): one
// window, its events, the picture in it, sound and the shapes of letters. All
// that differs between Windows, macOS and Linux is behind this header; nothing
// of any system is in it. platform_sdl.cpp is for all of them;
// platform_windows.cpp uses Windows' own functions, to compare the two
// (tools/check_platform.py).
//
// Open, Poll and SetSize belong to the thread main() runs on (macOS wants that);
// Show and the sound may come from any thread.

#include <cstddef>
#include <cstdint>
#include <ctime>
#include <functional>
#include <string>
#include <vector>

namespace s3re::platform {

struct Size {
    int width;
    int height;
};

enum class EventKind {
    MouseMove,    // x, y: in the picture's pixels
    MouseDelta,   // x, y: the movement itself; told while the pointer is held (HoldPointer)
    MouseButton,  // code: 0 left, 1 right, 2 middle; down; x, y
    Key,          // code: Windows' virtual key; down; repeated
    Character,    // code: Unicode
    Active,       // down: the window became the active one, or stopped being it
    Close,        // the user closes the window
};

struct Event {
    EventKind kind;
    int x = 0;
    int y = 0;
    std::uint32_t code = 0;
    bool down = false;
    bool repeated = false;
    std::uint32_t scanCode = 0;  // Key: the keyboard's own number, bit 8 for an extended key
};

// The window. False when there is none to be had.
bool Open(const std::string& title);
void Close();
// How large the picture shown in it is; `fullScreen`: the window covers the screen
// and the picture is scaled to fit.
void SetSize(Size picture, bool fullScreen);
Size ScreenSize();
bool IsActive();
// The next event, if there is one. Never waits.
bool Poll(Event* event);

// Shows a picture of 16-bit pixels (5 bits red, 6 green, 5 blue; `width` of them a
// row). WaitForRefresh returns when the screen has taken it.
void Show(const std::uint16_t* pixels, Size size);
void WaitForRefresh();

// The mouse pointer's picture: one 0xAARRGGBB a pixel, `hotX`, `hotY` the point of it
// that points. Null: the system's arrow.
struct PointerPicture {
    int width;
    int height;
    int hotX;
    int hotY;
    std::vector<std::uint32_t> pixels;
};
void SetPointer(bool visible, const PointerPicture* picture);
// Keeps the pointer where it is (only its movement is told, as MouseDelta) or lets it go.
void HoldPointer(bool hold);
// Where the mouse is, in the picture's pixels.
void PointerPosition(int* x, int* y);
// For checks: a MouseButton or MouseDelta as if a real mouse had made it, given to the system's
// own queue of events, from any thread. False when the system has no such way (Windows, where
// platform_check moves the real one).
bool PretendMouse(const Event& event);

// Asks for the next frames (16-bit stereo, 44,100 a second) whenever it needs them, on
// a thread of its own, until it is destroyed.
struct SoundOutput {
    virtual ~SoundOutput() = default;
};
using FillSound = std::function<void(std::int16_t* samples, std::size_t frames)>;
SoundOutput* OpenSound(FillSound fill);  // null: no sound device

// A font as Windows describes one; the system takes its nearest.
struct FontWish {
    std::string face;
    int height = 0;  // < 0: of the letters, > 0: of the line
    bool bold = false;
    bool italic = false;
    bool systemDefault = false;  // the one of dialogs, whatever the rest says
};
struct FontMetrics {
    int height;  // ascent + descent
    int ascent;
    int descent;
    int externalLeading;
    int averageWidth;
    int widestWidth;
    int underlineTop;  // from the top of the line
    int underlineHeight;
    int overhang;  // of the last letter (made-up bold): DrawTextA counts it, the other functions don't
};
struct Glyph {
    int advance = 0;  // to the next letter
    int left = 0;     // of the shape, from the pen
    int top = 0;      // of the shape, downwards from the line's top
    int width = 0;
    int height = 0;
    // One byte a pixel, rows of `width`: how much of it the letter covers, 0 to 255.
    std::vector<std::uint8_t> coverage;
};
struct Font {
    virtual ~Font() = default;
    // The name of the font the system took; empty: it has none, and nothing is drawn.
    virtual std::string Name() const = 0;
    virtual const FontMetrics& Metrics() const = 0;
    // `character`: of code page 1252. `smooth`: with soft edges, else 0 and 255 only.
    virtual const Glyph& Shape(unsigned char character, bool smooth) = 0;
    // How much further apart (negative: closer) this pair is than the advance says.
    virtual int PairSpace(unsigned char first, unsigned char second) const = 0;
};
Font* OpenFont(const FontWish& wish);

// How this user writes a date and a time, as "dd/MM/yyyy" and "HH:mm:ss".
std::string DatePattern();
std::string TimePattern();
// The sign before the decimals: "." or "," (the statistics show it).
std::string DecimalSign();

// The time here. Winter time is `secondsWest` behind UTC; `daylightBias` is added to that
// in summer (-3600). names: winter's and summer's, empty when unknown.
struct Zone {
    long secondsWest;
    long daylightBias;
    bool hasDaylight;
    std::string names[2];
};
Zone LocalZone();
bool LocalTime(std::int64_t seconds, std::tm* fields);

// Opens a file with the program the user has for it (the manual: a web page).
bool OpenDocument(const std::string& path);

// A message the user has to answer; `question`: with yes and no (true: yes).
bool Message(const std::string& title, const std::string& text, bool question);

}  // namespace s3re::platform
