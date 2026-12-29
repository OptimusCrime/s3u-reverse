#include "system/geometry.h"

#include "game/globals.h"

#include <cstring>

namespace s3re {

namespace computed {

static bool IsEmpty(const PixelRect& rect) {
    return rect.left >= rect.right || rect.top >= rect.bottom;
}

static bool PointInside(const PixelRect& rect, PixelPoint point) {
    return point.x >= rect.left && point.x < rect.right && point.y >= rect.top && point.y < rect.bottom;
}

static bool Intersect(PixelRect* common, const PixelRect& a, const PixelRect& b) {
    const PixelRect shared{a.left > b.left ? a.left : b.left, a.top > b.top ? a.top : b.top,
                           a.right < b.right ? a.right : b.right, a.bottom < b.bottom ? a.bottom : b.bottom};
    const bool any = !computed::IsEmpty(a) && !computed::IsEmpty(b) && !computed::IsEmpty(shared);
    *common = any ? shared : PixelRect{};
    return any;
}

}  // namespace computed

bool IsEmpty(const PixelRect& rect) { return computed::IsEmpty(rect); }
bool PointInside(const PixelRect& rect, PixelPoint point) { return computed::PointInside(rect, point); }
bool Intersect(PixelRect* common, const PixelRect& a, const PixelRect& b) { return computed::Intersect(common, a, b); }

}  // namespace s3re
