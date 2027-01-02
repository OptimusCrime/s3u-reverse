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
int DeviceProperty(void* dc, int index);
// A picture whose pixels the game reads itself.
void* NewDrawingPicture(void* dc, const void* info, std::uint32_t usage, void** bits, void* section,
                        std::uint32_t offset);
// Draws with this pen, font or picture from now on; returns the one before.
void* UseForDrawing(void* dc, void* object);
// What it draws with now.
void* UsedForDrawing(void* dc, std::uint32_t type);
// One of the system's own fonts, pens and brushes, by number.
void* SystemDrawingObject(int object);
// Ends the use of a pen, font or picture.
int DropDrawingObject(void* object);
// A font as wished for.
void* NewFont(int height, int width, int escapement, int orientation, int weight, std::uint32_t italic,
              std::uint32_t underline, std::uint32_t strikeOut, std::uint32_t charSet, std::uint32_t outPrecision,
              std::uint32_t clipPrecision, std::uint32_t quality, std::uint32_t pitchAndFamily, const char* face);
// The same, from a record of the wishes.
void* NewFontLike(const void* logFont);
// The measures of the font in use.
int MeasureFont(void* dc, void* metrics);
// How much room a text needs.
int MeasureText(void* dc, const char* text, int length, void* size);
// The same, and how much of it fits into a width.
int MeasureTextThatFits(void* dc, const char* text, int length, int maxExtent, int* fit, int* dx, void* size);
// Draws a text into a rectangle (centred, broken into lines, ...).
int DrawTextInside(void* dc, const char* text, int length, void* rect, std::uint32_t format);
// Draws a text at a point.
int DrawTextAt(void* dc, int x, int y, const char* text, int length);
// The letters' colour.
std::uint32_t SetTextColour(void* dc, std::uint32_t colour);
// The colour behind the letters.
std::uint32_t SetPaperColour(void* dc, std::uint32_t colour);
// Whether that is drawn (2) or not (1).
int SetPaperMode(void* dc, int mode);
// A pen for lines.
void* NewPen(int style, int width, std::uint32_t colour);
// Moves it without drawing.
int MovePen(void* dc, int x, int y, void* point);
// Draws from there.
int DrawLineTo(void* dc, int x, int y);
// A rectangle as an area.
void* NewDrawingArea(int left, int top, int right, int bottom);
// Draws only inside an area from now on.
int DrawOnlyInside(void* dc, void* region);
// Returns when everything asked for is drawn.
int FinishDrawing();
// Fills in a rectangle's sides.
int FillRectangle(void* rect, int left, int top, int right, int bottom);
// What two rectangles share; 0: nothing.
int IntersectRectangles(void* out, const void* a, const void* b);

}  // namespace s3re
