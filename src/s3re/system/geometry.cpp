#include "system/geometry.h"

#include "game/globals.h"
#include "test/difftest.h"

#include <cstring>

namespace s3re {

#if S3RE_DIRECT_CALLS || S3RE_WITH_TESTS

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

#endif

#if S3RE_DIRECT_CALLS

bool IsEmpty(const PixelRect& rect) { return computed::IsEmpty(rect); }
bool PointInside(const PixelRect& rect, PixelPoint point) { return computed::PointInside(rect, point); }
bool Intersect(PixelRect* common, const PixelRect& a, const PixelRect& b) { return computed::Intersect(common, a, b); }

#else

// The tests and the emulator compare the calls with the original's, which asks Windows.
bool IsEmpty(const PixelRect& rect) {
    return game::g_importIsRectEmpty.get()(&rect) != 0;
}

bool PointInside(const PixelRect& rect, PixelPoint point) {
    return game::g_importPtInRect.get()(&rect, point) != 0;
}

bool Intersect(PixelRect* common, const PixelRect& a, const PixelRect& b) {
    return game::g_importIntersectRect.get()(common, &a, &b) != 0;
}

#endif

}  // namespace s3re

#if S3RE_WITH_TESTS

// What the direct builds compute against what Windows answers: rectangles
// with corners in a small range (many empty, touching and reversed ones) and
// with any 32-bit numbers; the result may also be one of the operands.
S3RE_TEST(SystemGeometry_MatchesWindows) {
    using namespace s3re;
    for (int i = 0; i < 200000; ++i) {
        const bool small = i % 4 != 0;
        const auto number = [&] {
            return small ? ctx.rng().Range(-4, 4) : static_cast<std::int32_t>(ctx.rng().Next32());
        };
        const PixelRect a{number(), number(), number(), number()};
        const PixelRect b{number(), number(), number(), number()};
        const PixelPoint point{number(), number()};
        S3RE_EXPECT(IsEmpty(a) == computed::IsEmpty(a));
        S3RE_EXPECT(PointInside(a, point) == computed::PointInside(a, point));
        PixelRect expected{1, 2, 3, 4};
        PixelRect actual{5, 6, 7, 8};
        S3RE_EXPECT(Intersect(&expected, a, b) == computed::Intersect(&actual, a, b));
        S3RE_EXPECT(std::memcmp(&expected, &actual, sizeof(PixelRect)) == 0);
        expected = actual = a;
        Intersect(&expected, expected, b);
        computed::Intersect(&actual, actual, b);
        S3RE_EXPECT(std::memcmp(&expected, &actual, sizeof(PixelRect)) == 0);
    }
}

#endif  // S3RE_WITH_TESTS
