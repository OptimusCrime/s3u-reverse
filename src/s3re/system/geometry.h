#pragma once

// Places on the screen and in pictures, in pixels. The game's records contain
// them and the original hands them to Windows and DirectDraw, so the layout is
// that of Windows' RECT, POINT and SIZE.
// `right` and `bottom` are just outside.

#include <cstdint>

namespace s3re {

struct PixelRect {
    std::int32_t left;
    std::int32_t top;
    std::int32_t right;
    std::int32_t bottom;
};

struct PixelPoint {
    std::int32_t x;
    std::int32_t y;
};

struct PixelSize {
    std::int32_t width;
    std::int32_t height;
};

// Purpose: whether a rectangle has no pixel in it.
bool IsEmpty(const PixelRect& rect);

// Purpose: whether a point is inside a rectangle.
bool PointInside(const PixelRect& rect, PixelPoint point);

// Purpose: writes the part two rectangles share to *common (which may be one
// of them), all 0 if there is none, and returns whether there is one.
bool Intersect(PixelRect* common, const PixelRect& a, const PixelRect& b);

// The part two rectangles have in common, empty (all 0) without one.
PixelRect Overlap(const PixelRect& a, const PixelRect& b);

}  // namespace s3re
