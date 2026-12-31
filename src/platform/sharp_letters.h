#pragma once

// From a letter's outline to its pixels, for letters without soft edges, as Windows does it
// (found by comparing with GDI's letters, 2026-12-25). FreeType's own way differs in a few
// pixels of a few letters.

#include <cstdint>
#include <vector>

namespace s3re::platform {

struct OutlinePoint {
    int x;  // in 64ths of a pixel, y upwards
    int y;
    bool on;  // of the curve, or the point that pulls it
};
using OutlineContour = std::vector<OutlinePoint>;

// What happens where the shape is so thin that it passes between two pixels' centres
// (a font chooses it for each size).
struct ThinParts {
    bool filled = true;   // by a pixel nevertheless
    bool nearer = false;  // the nearer of the two; else the left or lower one
    bool ends = false;    // also at the end of a stroke
};

struct PixelShape {
    int left = 0;    // of the first column
    int bottom = 0;  // of the lowest row
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> pixels;  // 0 or 1, rows of `width`, the highest first

    bool At(int column, int row) const {
        return column >= 0 && row >= 0 && column < width && row < height &&
               pixels[static_cast<std::size_t>((height - 1 - row) * width + column)] != 0;
    }
    void Set(int column, int row) {
        if (column >= 0 && row >= 0 && column < width && row < height) {
            pixels[static_cast<std::size_t>((height - 1 - row) * width + column)] = 1;
        }
    }
};

PixelShape SharpLetter(const std::vector<OutlineContour>& contours, ThinParts thin);

}  // namespace s3re::platform
