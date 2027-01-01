// A bar for a value against a limit (CDrawer::DrawValueBar 0x4d79c0), on a surface of 12 x 4 pixels with 5, 6 and 5
// bits.

#include "game/globals.h"
#include "game/graphics/drawer_layout.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace s3re::game {
namespace {

using Pixels = std::vector<std::uint16_t>;

// Green and blue alike.
constexpr std::uint16_t Shade(std::uint32_t shade) { return static_cast<std::uint16_t>((shade / 4) << 5 | shade / 8); }

class ValueBar : public testing::Test {
protected:
    static constexpr std::size_t kWidth = 12;
    static constexpr std::size_t kHeight = 4;
    static constexpr std::uint16_t kWhite = 0xffff;
    static constexpr std::uint16_t kUntouched = 0x1234;

    ValueBar() {
        g_pixelFormat.get() = {{0, 5, 11}, {32, 64, 32}};
        g_drawOriginX = 0;
        g_drawOriginY = 0;
        drawer->surface_descriptor.pitch = 2 * kWidth;
        drawer->surface_descriptor.surface = pixels.data();
    }

    // The ten pixels inside the frame, checked to be the same in both rows.
    Pixels Draw(std::uint32_t value, std::uint32_t limit) {
        drawer->DrawValueBar(0, 0, kWidth - 1, kHeight - 1, value, limit);
        const auto row = pixels.begin() + kWidth;
        const Pixels upper(row + 1, row + kWidth - 1);
        EXPECT_EQ(upper, Pixels(row + kWidth + 1, row + 2 * kWidth - 1));
        EXPECT_EQ(Pixels(kWidth, kWhite), Pixels(pixels.begin(), row));
        EXPECT_EQ(kWhite, row[0]);
        EXPECT_EQ(kWhite, row[kWidth - 1]);
        return upper;
    }

    Pixels pixels = Pixels(kWidth * kHeight, kUntouched);
    std::unique_ptr<CDrawer> drawer = std::make_unique<CDrawer>(nullptr, nullptr, 0);
};

TEST_F(ValueBar, AValueOverTheLimitIsFilledInProportion) {
    // limit / value of the width, brighter to the right: from 40 on by 180 / 10 a column
    EXPECT_EQ((Pixels{Shade(40), Shade(58), Shade(76), Shade(94), Shade(112), kUntouched, kUntouched, kUntouched,
                      kUntouched, kUntouched}),
              Draw(200, 100));
}

TEST_F(ValueBar, AValueWithinTheLimitHasStripesThatGrow) {
    // one unit a column; the first stripe is as long as the value, 2; then 3, 4, 5 (each a quarter and one more)
    constexpr std::uint16_t kLight = Shade(220);
    constexpr std::uint16_t kDark = Shade(180);
    EXPECT_EQ((Pixels{kLight, kDark, kDark, kDark, kLight, kLight, kLight, kLight, kDark, kDark}), Draw(2, 10));
}

}  // namespace
}  // namespace s3re::game
