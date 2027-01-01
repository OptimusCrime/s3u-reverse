// Drawing sprites, player-colour layers and shadows into a 16-bit surface (graphics/gfx_draw.cpp).

#include "game/graphics/gfx_layout.h"
#include "game/graphics/gfx_records.h"
#include "game/graphics/gfx_spans.h"
#include "game/tables.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

namespace s3re::game {
namespace {

constexpr int kColumns = 8;
constexpr int kRows = 4;
constexpr std::uint16_t kBackground = 0xffff;
constexpr std::uint32_t kWhole = 0x10000;
constexpr std::uint32_t kFullBrightness = 255;

// A surface of 8 x 4 pixels with a border around it, to see what is drawn outside.
class Screen {
public:
    Screen() : pixels_(static_cast<std::size_t>(kWidth * (kRows + 2 * kBorder)), kBackground) {
        desc.pitch = kWidth * 2;
        desc.surface = &pixels_[static_cast<std::size_t>(kBorder * kWidth + kBorder)];
    }
    // A row as text: '.' for the background, else the pixel's last hexadecimal digit.
    std::string Row(int row) const {
        std::string text;
        for (int x = 0; x < kColumns; ++x) {
            const std::uint16_t pixel = At(x, row);
            text += pixel == kBackground ? '.' : "0123456789abcdef"[pixel & 15];
        }
        return text;
    }
    std::uint16_t At(int x, int y) const {
        return pixels_[static_cast<std::size_t>((kBorder + y) * kWidth + kBorder + x)];
    }
    bool BorderUntouched() const {
        for (int y = -kBorder; y < kRows + kBorder; ++y) {
            for (int x = -kBorder; x < kColumns + kBorder; ++x) {
                const bool inside = x >= 0 && x < kColumns && y >= 0 && y < kRows;
                if (!inside && At(x, y) != kBackground) {
                    return false;
                }
            }
        }
        return true;
    }

    gfx::SurfaceDesc desc{};
    gfx::ClipRect clip{0, 0, kColumns, kRows};

private:
    static constexpr int kBorder = 8;
    static constexpr int kWidth = kColumns + 2 * kBorder;
    std::vector<std::uint16_t> pixels_;
};

// An image file's record: 4 bytes, the size, the offset, the number of extra bytes (1 makes the rows start evenly).
class Image {
public:
    Image(int width, int height, int offsetX = 0, int offsetY = 0) {
        for (const int value : {0, 0, width, height, offsetX, offsetY}) {
            Word(value);
        }
        bytes_.push_back(1);
        bytes_.push_back(0);
    }
    Image& Run(int skip, int count, bool last) {
        bytes_.push_back(static_cast<std::uint8_t>(count));
        bytes_.push_back(static_cast<std::uint8_t>(skip | (last ? 0x80 : 0)));
        return *this;
    }
    Image& Pixels16(std::initializer_list<int> pixels) {
        for (const int pixel : pixels) {
            Word(pixel);
        }
        return *this;
    }
    Image& Pixels8(std::initializer_list<int> pixels) {
        for (const int pixel : pixels) {
            bytes_.push_back(static_cast<std::uint8_t>(pixel));
        }
        return *this;
    }
    gfx::GfxDword Reference() const { return {bytes_.data()}; }

private:
    void Word(int value) {
        bytes_.push_back(static_cast<std::uint8_t>(value));
        bytes_.push_back(static_cast<std::uint8_t>(value >> 8));
    }
    std::vector<std::uint8_t> bytes_;
};

gfx::Point16 At(int x, int y) { return {static_cast<std::uint16_t>(x), static_cast<std::uint16_t>(y)}; }

// Two rows: "1 2 . 3" and ". . 4 5".
Image SmallSprite(int offsetX = 0, int offsetY = 0) {
    Image image(4, 2, offsetX, offsetY);
    image.Run(0, 2, false).Pixels16({1, 2}).Run(1, 1, true).Pixels16({3});
    image.Run(2, 2, true).Pixels16({4, 5});
    return image;
}

void Draw(Screen& screen, const Image& image, int x, int y, std::uint32_t fraction = kWhole) {
    const gfx::Point16 place = At(x, y);
    image.Reference().DrawSprite(&screen.desc, &place, &screen.clip, kFullBrightness, fraction);
}

}  // namespace

TEST(Sprite, TransparentPixelsAndTheImagesOffset) {
    Screen screen;
    Draw(screen, SmallSprite(1, 2), 2, -1);
    EXPECT_EQ("........", screen.Row(0));
    EXPECT_EQ("...12.3.", screen.Row(1));
    EXPECT_EQ(".....45.", screen.Row(2));
    EXPECT_EQ("........", screen.Row(3));
}

TEST(Sprite, CutOffAtEveryEdge) {
    Screen leftAndTop;
    Draw(leftAndTop, SmallSprite(), -3, -1);
    EXPECT_EQ("5.......", leftAndTop.Row(0));
    EXPECT_TRUE(leftAndTop.BorderUntouched());

    Screen rightAndBottom;
    Draw(rightAndBottom, SmallSprite(), 7, 3);
    EXPECT_EQ(".......1", rightAndBottom.Row(3));
    EXPECT_TRUE(rightAndBottom.BorderUntouched());

    Screen outside;
    Draw(outside, SmallSprite(), 20, 0);
    EXPECT_TRUE(outside.BorderUntouched());
}

TEST(Sprite, CutOffAtBothSides) {
    Screen screen;
    screen.clip = {2, 0, 4, 4};
    Image image(8, 1);
    image.Run(0, 8, true).Pixels16({1, 2, 3, 4, 5, 6, 7, 8});
    Draw(screen, image, 0, 0);
    EXPECT_EQ("..34....", screen.Row(0));
}

TEST(Sprite, NoFractionDrawsNothing) {
    Screen screen;
    Draw(screen, SmallSprite(), 0, 0, 0);
    EXPECT_EQ("........", screen.Row(0));
    EXPECT_EQ("........", screen.Row(1));
}

// A building of 2 rows has 10 rows while it is built, the 8 upper ones dissolving: after 9/10 its first row is drawn
// through the dither mask's row 7, its second one (row 8) whole.
TEST(Sprite, AnUnfinishedBuildingDissolvesAtItsTop) {
    auto& masks = const_cast<std::uint8_t (&)[8][16]>(g_ditherMasks.get());
    masks[7][0] = 0;
    masks[7][1] = 1;
    masks[7][3] = 0;
    Screen screen;
    Draw(screen, SmallSprite(), 0, 0, 0x10000 * 9 / 10 + 1);
    EXPECT_EQ(".2......", screen.Row(0));
    EXPECT_EQ("..45....", screen.Row(1));
}

TEST(Sprite, PlayerColoursComeFromThePalette) {
    Screen screen;
    std::uint16_t palette[256] = {};
    palette[200] = 0xa;
    palette[7] = 0xb;
    Image image(3, 1);
    image.Run(1, 2, true).Pixels8({200, 7});
    const gfx::Point16 place = At(0, 1);
    image.Reference().DrawColorIndexed(&screen.desc, &place, &screen.clip, palette);
    EXPECT_EQ(".ab.....", screen.Row(1));
}

// As in the original: a layer that crosses both edges isn't cut off at the right one.
TEST(Sprite, PlayerColoursAcrossBothEdgesGoPastTheRightOne) {
    Screen screen;
    screen.clip = {2, 0, 4, 4};
    std::uint16_t palette[256] = {};
    Image image(8, 1);
    image.Run(0, 8, true).Pixels8({0, 0, 0, 0, 0, 0, 0, 0});
    const gfx::Point16 place = At(0, 0);
    image.Reference().DrawColorIndexed(&screen.desc, &place, &screen.clip, palette);
    EXPECT_EQ("..000000", screen.Row(0));
}

TEST(Shadow, HalvesEveryColourOrIsACheckerboard) {
    SetShadeMasks(kShadeMasks565);
    Image image(5, 2);
    image.Run(1, 4, true).Run(1, 4, true);
    const gfx::Point16 place = At(0, 0);

    Screen halved;
    SetDitheredShadows(false);
    image.Reference().DrawShadow(&halved.desc, &place, &halved.clip, 0, kWhole);
    EXPECT_EQ(kBackground, halved.At(0, 0));
    EXPECT_EQ(0x7bef, halved.At(1, 0));  // 31, 63, 31 -> 15, 31, 15
    EXPECT_EQ(0x7bef, halved.At(4, 1));
    EXPECT_EQ(kBackground, halved.At(5, 1));

    Screen dithered;
    SetDitheredShadows(true);
    image.Reference().DrawShadow(&dithered.desc, &place, &dithered.clip, 0, kWhole);
    SetDitheredShadows(false);
    EXPECT_EQ(".0.0....", dithered.Row(0));
    EXPECT_EQ("..0.0...", dithered.Row(1));
}

TEST(Shading, LevelsOfBrightness) {
    SetShadeMasks(kShadeMasks565);
    constexpr std::uint16_t kWhite = 0xffff;
    EXPECT_EQ(0, ShadingOf(7).Of(kWhite));            // the lowest level is black
    EXPECT_EQ(0x7bef, ShadingOf(15 * 8).Of(kWhite));  // 16 / 32
    EXPECT_EQ(0xb5d6, ShadingOf(23 * 8).Of(kWhite));  // 24 / 32: 15 + 7, 31 + 15, 15 + 7
    EXPECT_EQ(kWhite, ShadingOf(255).Of(kWhite));
    EXPECT_EQ(0x7bef, DissolvingShadingOf(3 * 32).Of(kWhite));  // 4 / 8
    EXPECT_EQ(0, DissolvingShadingOf(31).Of(kWhite));
    EXPECT_EQ(0x1234, DissolvingShadingOf(255).Of(0x1234));
}

}  // namespace s3re::game
