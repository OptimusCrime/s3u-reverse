#pragma once

// Drawing texts and lines on a picture (a device context).

#include <cstdint>

namespace s3re {

// Functions (Windows' own names: system/drawing.cpp).

// Something to draw on.
void* NewDeviceContext(void* dc);
// Ends its use.
int DropDeviceContext(void* dc);
// A window's, or the screen's.
void* ScreenDeviceContext(void* window);
// Gives it back.
int ReleaseScreenDeviceContext(void* window, void* dc);
// One of its properties, by number.
std::int32_t DeviceProperty(void* dc, std::int32_t index);
// A picture whose pixels the game reads itself.
void* NewDrawingPicture(void* dc, const void* info, std::uint32_t usage, void** bits, void* section,
                        std::uint32_t offset);
// Draws with this pen, font or picture from now on; returns the one before.
void* UseForDrawing(void* dc, void* object);
// What it draws with now.
void* UsedForDrawing(void* dc, std::uint32_t type);
// One of the system's own fonts, pens and brushes, by number.
void* SystemDrawingObject(std::int32_t object);
// Ends the use of a pen, font or picture.
int DropDrawingObject(void* object);
// A font as wished for.
void* NewFont(std::int32_t height, std::int32_t width, std::int32_t escapement, std::int32_t orientation,
              std::int32_t weight, std::uint32_t italic, std::uint32_t underline, std::uint32_t strikeOut,
              std::uint32_t charSet, std::uint32_t outPrecision, std::uint32_t clipPrecision, std::uint32_t quality,
              std::uint32_t pitchAndFamily, const char* face);
// The same, from a record of the wishes.
void* NewFontLike(const void* logFont);
// The measures of the font in use.
int MeasureFont(void* dc, void* metrics);
// How much room a text needs.
int MeasureText(void* dc, const char* text, std::int32_t length, void* size);
// The same, and how much of it fits into a width.
int MeasureTextThatFits(void* dc, const char* text, std::int32_t length, std::int32_t maxExtent, std::int32_t* fit,
                        std::int32_t* dx, void* size);
// Draws a text into a rectangle (centred, broken into lines, ...).
std::int32_t DrawTextInside(void* dc, const char* text, std::int32_t length, void* rect, std::uint32_t format);
// Draws a text at a point.
int DrawTextAt(void* dc, std::int32_t x, std::int32_t y, const char* text, std::int32_t length);
// The letters' colour.
std::uint32_t SetTextColour(void* dc, std::uint32_t colour);
// The colour behind the letters.
std::uint32_t SetPaperColour(void* dc, std::uint32_t colour);
// Whether that is drawn (2) or not (1).
std::int32_t SetPaperMode(void* dc, std::int32_t mode);
// A pen for lines.
void* NewPen(std::int32_t style, std::int32_t width, std::uint32_t colour);
// Moves it without drawing.
int MovePen(void* dc, std::int32_t x, std::int32_t y, void* point);
// Draws from there.
int DrawLineTo(void* dc, std::int32_t x, std::int32_t y);
// A rectangle as an area.
void* NewDrawingArea(std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom);
// Draws only inside an area from now on.
std::int32_t DrawOnlyInside(void* dc, void* region);
// Returns when everything asked for is drawn.
int FinishDrawing();
// Fills in a rectangle's sides.
int FillRectangle(void* rect, std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom);
// What two rectangles share; 0: nothing.
int IntersectRectangles(void* out, const void* a, const void* b);

}  // namespace s3re
