// The colours of a film (film_picture.h).
//
// The formula is the usual one of video (BT.601, black 16, white 235), which the game's codec uses
// as well. The colour planes have a quarter of the picture's width and height; the codec hides that
// with a pattern of 2x2 pixels that moves the colours by up to 2, ours blends them.

#include "host/films/film_picture.h"

#include <algorithm>

namespace s3re::films {
namespace {

constexpr int kFraction = 16;  // bits behind the point
// (Of positive numbers.)
// NOLINTNEXTLINE(bugprone-incorrect-roundings): std::lround is no constexpr
constexpr int Fixed(double value) { return static_cast<int>(value * (1 << kFraction) + 0.5); }

// The colour at pixel x, y in 16ths: the samples lie in the middle of their 4x4 pixels.
int Blended(const Plane& plane, int x, int y) {
    const int across = 2 * x - 3;  // in 8ths of a sample, from the first sample's middle
    const int down = 2 * y - 3;
    const int column = across >> 3;
    const int row = down >> 3;
    const int right = across & 7;
    const int below = down & 7;
    const auto at = [&](int c, int r) -> int {
        return plane.Row(std::clamp(r, 0, plane.height - 1))[std::clamp(c, 0, plane.width - 1)];
    };
    return ((at(column, row) * (8 - right) + at(column + 1, row) * right) * (8 - below) +
            (at(column, row + 1) * (8 - right) + at(column + 1, row + 1) * right) * below) >>
           2;
}

std::uint32_t Channel(int value) { return static_cast<std::uint32_t>(std::clamp(value >> kFraction, 0, 255)); }

}  // namespace

void DrawDoubled(const Picture& picture, std::vector<std::uint16_t>& pixels) {
    const Plane& luma = picture.planes[0];
    const int width = luma.width * 2;
    pixels.resize(static_cast<std::size_t>(width) * luma.height * 2);
    for (int y = 0; y < luma.height; ++y) {
        const std::int16_t* const from = luma.Row(y);
        std::uint16_t* const to = pixels.data() + static_cast<std::size_t>(y) * 2 * width;
        for (int x = 0; x < luma.width; ++x) {
            // (the planes' samples count from 128)
            const int light = (std::clamp(from[x] + 128, 0, 255) - 16) * Fixed(1.164) + (1 << (kFraction - 1));
            const int u = Blended(picture.planes[1], x, y);
            const int v = Blended(picture.planes[2], x, y);
            const std::uint32_t red = Channel(light + v * (Fixed(1.596) / 16));
            const std::uint32_t green = Channel(light - v * (Fixed(0.813) / 16) - u * (Fixed(0.391) / 16));
            const std::uint32_t blue = Channel(light + u * (Fixed(2.018) / 16));
            const auto pixel = static_cast<std::uint16_t>((red >> 3) << 11 | (green >> 2) << 5 | blue >> 3);
            to[2 * x] = pixel;
            to[2 * x + 1] = pixel;
        }
        std::copy_n(to, width, to + width);
    }
}

}  // namespace s3re::films
