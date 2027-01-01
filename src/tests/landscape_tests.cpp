// The landscape's triangles (graphics/landscape_render.cpp): a small piece of map drawn into a surface of our own. The
// textures here are all of one colour, and a pixel says which texture and which shade it came from.

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "tests/own_surface.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace s3re::game {
namespace {

// The surface: its lowest 40 rows are never shown, the rows above them wrap around.
constexpr int kWidth = 200;
constexpr int kHiddenRows = 40;
constexpr int kShownRows = 120;
// The cells: 16 pixels apart, each row 9 pixels lower and half a cell to the left.
constexpr int kCellWidth = 16;
constexpr int kRowHeight = 9;
constexpr int kOriginX = 8;
constexpr int kOriginY = 31;
constexpr int kFirstColumn = 3;  // the cell drawn at the origin
constexpr int kFirstRow = 2;
constexpr int kTriangles = 16;  // in a row
constexpr int kRows = 8;
constexpr int kBottom = kOriginY + kRows * kRowHeight;

constexpr std::uint16_t kNotDrawn = 0xffff;
constexpr std::size_t kTextureSize = 4096;
constexpr int kShades = 128;

constexpr std::uint8_t kGrass = 0x10;
constexpr std::uint8_t kGrassTexture = 0x00;
constexpr std::uint8_t kSwamp = 0x80;
constexpr std::uint8_t kSwampTexture = 0x18;
constexpr std::uint8_t kChanged = 0x80;
constexpr std::int32_t kDrawEverything = 10000000;

using Picture = std::vector<std::uint16_t>;

class Landscape : public testing::Test {
protected:
    Landscape() {
        surface_.width = kWidth;
        surface_.height = kShownRows + kHiddenRows;
        surface_.origin_x = kOriginX;
        surface_.origin_y = kOriginY;
        GivePixels(&surface_, kWidth, kShownRows + kHiddenRows);
        for (std::size_t texture = 0; texture < surface_.texture_starts.size(); ++texture) {
            const std::size_t start = texture * kTextureSize;
            surface_.texture_starts[texture] = static_cast<std::uint32_t>(start);
            std::fill_n(surface_.texels.begin() + static_cast<std::ptrdiff_t>(start + 1), kTextureSize - 1,
                        static_cast<std::uint8_t>(texture));
        }
        for (std::size_t i = 0; i < surface_.shades.size(); ++i) {
            surface_.shades[i] = static_cast<std::uint16_t>(i);
        }
        g_screenWidth = kTriangles / 2 * kCellWidth;
        g_screenHeight = kRows * kRowHeight;
        g_displayMode = 1;

        data_->visible_columns = (kTriangles + 18) / 2;
        data_->visible_rows = kRows + 10;
        data_->drawn_view_x = kDrawEverything;
        data_->drawn_view_y = kDrawEverything;
        for (auto& column : data_->cells) {
            for (DrawCell& cell : column) {
                cell.terrain = kGrass;
            }
        }
    }
    ~Landscape() noexcept override {
        g_screenWidth = 0;
        g_screenHeight = 0;
        g_displayMode = 0;
    }

    Picture Draw() {
        constexpr std::uint32_t kWait = 1;
        ddraw::SurfaceDesc desc{};
        desc.size = sizeof(desc);
        surface_.surface->Lock(nullptr, &desc, kWait, nullptr);
        const auto stride = static_cast<std::size_t>(desc.pitch) / sizeof(std::uint16_t);
        auto* const pixels = static_cast<std::uint16_t*>(desc.surface);
        std::fill_n(pixels, stride * desc.height, kNotDrawn);
        surface_.surface->Unlock(desc.surface);

        surface_.RenderTerrain(data_.get());

        surface_.surface->Lock(nullptr, &desc, kWait, nullptr);
        Picture picture;
        const auto* row = static_cast<const std::uint16_t*>(desc.surface);
        for (int y = 0; y < kShownRows + kHiddenRows; ++y, row += stride) {
            picture.insert(picture.end(), row, row + kWidth);
        }
        surface_.surface->Unlock(desc.surface);
        return picture;
    }
    // The area every row of triangles covers whole.
    static bool IsInside(int x, int y) {
        return x >= kOriginX && x < kOriginX + (kTriangles - 1) * kCellWidth / 2 && y >= kOriginY && y < kBottom;
    }
    // Whether the pixel belongs to one of the six triangles around the cell, on flat ground: in the nine rows below it
    // and the nine above it a strip two cells wide at the cell and one cell wide at the far end.
    static bool IsAround(int column, int row, int x, int y) {
        const int down = row - kFirstRow;
        const int cellX = kOriginX + (column - kFirstColumn) * kCellWidth - down * kCellWidth / 2;
        const int cellY = kOriginY + down * kRowHeight;
        const int below = y - cellY;
        const int reach = below >= 0 ? kCellWidth - below : kCellWidth / 2 + (below + kRowHeight);
        return below >= -kRowHeight && below < kRowHeight && x >= cellX - reach && x < cellX + reach;
    }
    DrawCell& Cell(int column, int row) {
        return data_->cells[static_cast<std::size_t>(column)][static_cast<std::size_t>(row)];
    }

    framework::CLandscapeSurface surface_{nullptr};
    std::unique_ptr<DrawDataView> data_ = std::make_unique<DrawDataView>();
};

std::uint16_t At(const Picture& picture, int x, int y) { return picture[static_cast<std::size_t>(y * kWidth + x)]; }
int TextureOf(std::uint16_t pixel) { return pixel / kShades; }

TEST_F(Landscape, FlatGroundHasNoGapsAndNothingOutside) {
    const Picture picture = Draw();
    for (int y = 0; y < kShownRows + kHiddenRows; ++y) {
        for (int x = 0; x < kWidth; ++x) {
            if (IsInside(x, y)) {
                ASSERT_EQ(At(picture, x, y), kGrassTexture * kShades) << x << ", " << y;
            } else if (x >= kOriginX + (kTriangles + 1) * kCellWidth / 2 || y < kOriginY || y >= kBottom) {
                ASSERT_EQ(At(picture, x, y), kNotDrawn) << x << ", " << y;
            }
        }
    }
}

TEST_F(Landscape, HillsLeaveNoGaps) {
    // Heights that differ by up to 7 from cell to cell, as on a steep map.
    for (int column = 0; column < 40; ++column) {
        for (int row = 0; row < 40; ++row) {
            Cell(column, row).lift = static_cast<std::uint8_t>((column * 5 + row * 3) % 8);
        }
    }
    const Picture picture = Draw();
    for (int y = kOriginY; y < kBottom - kRowHeight; ++y) {
        for (int x = kOriginX; x < kOriginX + (kTriangles - 1) * kCellWidth / 2; ++x) {
            ASSERT_NE(At(picture, x, y), kNotDrawn) << x << ", " << y;
        }
    }
}

TEST_F(Landscape, TheShadeIsTheLightTimesTheTerrainsBrightness) {
    for (auto& column : data_->cells) {
        for (DrawCell& cell : column) {
            cell.direction = 32;
            cell.shading = 100;
        }
    }
    const Picture picture = Draw();
    // 64 * 128 is the whole of the 128 shades.
    EXPECT_EQ(At(picture, 60, 60), 32 * 100 * kShades / (64 * 128));
}

TEST_F(Landscape, AnotherTerrainShowsInTheSixTrianglesAroundItsCell) {
    constexpr int kColumn = 7;
    constexpr int kRow = 5;
    Cell(kColumn, kRow).terrain = kSwamp;
    const Picture picture = Draw();
    for (int y = kOriginY; y < kBottom; ++y) {
        for (int x = kOriginX; x < kOriginX + (kTriangles - 1) * kCellWidth / 2; ++x) {
            ASSERT_EQ(TextureOf(At(picture, x, y)) != kGrassTexture, IsAround(kColumn, kRow, x, y)) << x << ", " << y;
        }
    }
}

TEST_F(Landscape, ATriangleOfOneTerrainHasItsTexture) {
    for (auto& column : data_->cells) {
        for (DrawCell& cell : column) {
            cell.terrain = kSwamp;
        }
    }
    EXPECT_EQ(TextureOf(At(Draw(), 60, 60)), kSwampTexture);
}

TEST_F(Landscape, OnlyTheTrianglesOfAChangedCellAreDrawnAgain) {
    data_->drawn_view_x = data_->view_x;
    data_->drawn_view_y = data_->view_y;
    const Picture nothing = Draw();
    EXPECT_TRUE(std::ranges::all_of(nothing, [](std::uint16_t pixel) { return pixel == kNotDrawn; }));

    constexpr int kColumn = 7;
    constexpr int kRow = 5;
    Cell(kColumn, kRow).direction = kChanged;
    const Picture picture = Draw();
    for (int y = 0; y < kShownRows + kHiddenRows; ++y) {
        for (int x = 0; x < kWidth; ++x) {
            ASSERT_EQ(At(picture, x, y) != kNotDrawn, IsAround(kColumn, kRow, x, y)) << x << ", " << y;
        }
    }
}

TEST_F(Landscape, TheSurfaceWrapsAroundAboveItsHiddenRows) {
    for (int column = 0; column < 40; ++column) {
        for (int row = 0; row < 40; ++row) {
            Cell(column, row).lift = static_cast<std::uint8_t>((column * 5 + row * 3) % 8);
            Cell(column, row).direction = static_cast<std::uint8_t>(8 + column % 8);
            Cell(column, row).shading = 100;
        }
    }
    const Picture straight = Draw();
    for (const int down : {50, 119, kShownRows + 30}) {
        data_->grid_y = down;
        data_->view_y = down;  // (the grid starts where the view does)
        const Picture wrapped = Draw();
        for (int y = 0; y < kShownRows; ++y) {
            for (int x = 0; x < kWidth; ++x) {
                ASSERT_EQ(At(wrapped, x, (y + down) % kShownRows), At(straight, x, y))
                    << down << ": " << x << ", " << y;
            }
        }
        for (int y = kShownRows; y < kShownRows + kHiddenRows; ++y) {
            for (int x = 0; x < kWidth; ++x) {
                ASSERT_EQ(At(wrapped, x, y), kNotDrawn) << down << ": " << x << ", " << y;
            }
        }
    }
}

}  // namespace
}  // namespace s3re::game
