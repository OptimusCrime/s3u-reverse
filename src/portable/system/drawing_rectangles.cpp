// The two functions of system/drawing.h that only calculate.

#include "system/drawing.h"

#include "system/geometry.h"

namespace s3re {

int FillRectangle(void* rect, std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom) {
    *static_cast<PixelRect*>(rect) = {left, top, right, bottom};
    return 1;
}

int IntersectRectangles(void* out, const void* a, const void* b) {
    return Intersect(static_cast<PixelRect*>(out), *static_cast<const PixelRect*>(a), *static_cast<const PixelRect*>(b))
               ? 1
               : 0;
}

}  // namespace s3re
