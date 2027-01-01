// The layout of the game's screen for the three display modes (graphics/screen_layout.cpp).

#include "game/globals.h"
#include "game/graphics/screen_layout.h"

#include <gtest/gtest.h>

#include <cstdint>

namespace s3re::game {
namespace {

struct Expected {
    std::uint32_t mode;
    std::int32_t width, height, cell;
    std::uint32_t originX, originY;  // where the side panel's menus begin
};

class ScreenLayouts : public testing::TestWithParam<Expected> {};

TEST_P(ScreenLayouts, SizesAndThePanelsPlace) {
    const Expected& expected = GetParam();
    Render_SetScreenLayout(expected.mode);
    EXPECT_EQ(expected.width, g_displayWidth.get());
    EXPECT_EQ(expected.height, g_displayHeight.get());
    EXPECT_EQ(expected.cell, g_uiCellSize.get());
    EXPECT_EQ(expected.originX, g_drawOriginX.get());
    EXPECT_EQ(expected.originY, g_drawOriginY.get());
}

// The values of S3.EXE's own layouts.
INSTANTIATE_TEST_SUITE_P(AllModes, ScreenLayouts,
                         testing::Values(Expected{0, 640, 480, 3, 8, 152}, Expected{1, 800, 600, 4, 8, 171},
                                         Expected{2, 1024, 768, 5, 8, 228}));

TEST(ScreenLayout, AnUnknownModeChangesNothing) {
    Render_SetScreenLayout(1);
    Render_SetScreenLayout(3);
    EXPECT_EQ(800, g_displayWidth.get());
    EXPECT_EQ(171u, g_drawOriginY.get());
}

}  // namespace
}  // namespace s3re::game
