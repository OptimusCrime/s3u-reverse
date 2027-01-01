#include "system/geometry.h"

#include <algorithm>

namespace s3re {

bool IsEmpty(const PixelRect& rect) { return rect.left >= rect.right || rect.top >= rect.bottom; }

bool PointInside(const PixelRect& rect, PixelPoint point) {
    return point.x >= rect.left && point.x < rect.right && point.y >= rect.top && point.y < rect.bottom;
}

PixelRect Overlap(const PixelRect& a, const PixelRect& b) {
    PixelRect common;
    Intersect(&common, a, b);
    return common;
}

bool Intersect(PixelRect* common, const PixelRect& a, const PixelRect& b) {
    const PixelRect shared{(std::max)(a.left, b.left), (std::max)(a.top, b.top), (std::min)(a.right, b.right),
                           (std::min)(a.bottom, b.bottom)};
    const bool any = !IsEmpty(a) && !IsEmpty(b) && !IsEmpty(shared);
    *common = any ? shared : PixelRect{};
    return any;
}

}  // namespace s3re
