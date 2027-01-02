// Drawing a sprite: placing and clipping it, and its pixels, player-colour layers and shadows (formats in
// re/graphics_formats.md).
//
// A sprite's position is the given point plus the image's own offset. Under construction (a fraction of 65536 below the
// whole) only its bottom rows are drawn, and the upper 8 rows of a 16-bit sprite dissolve: they are drawn through a
// dither mask (g_ditherMasks, 8 rows of 16 bytes).
//
// An image's rows are lists of runs: a byte `count`, a byte `flags` (bits 0..6: transparent pixels before the run, bit
// 7: the row's last run), then `count` pixels (2 bytes each in 16-bit sprites, 1 byte in player-colour layers, none in
// shadows).

#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/graphics/gfx_lookup.h"
#include "game/graphics/gfx_records.h"
#include "game/graphics/gfx_spans.h"
#include "game/tables.h"
#include "registration.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>

namespace s3re::game {

namespace {

using gfx::ClipRect;
using gfx::Point16;
using gfx::SurfaceDesc;

// Fractions that mean "the whole sprite" (16.16).
constexpr std::uint32_t kWholeSprite = 0x10000;
constexpr int kDissolveRows = 8;
constexpr std::uint32_t kDitherColumns = 16;

constexpr std::uint8_t kLastRun = 0x80;
constexpr std::uint8_t kSkipMask = 0x7f;

// Where a sprite is on the surface (it may start above or to the left of it).
struct Area {
    std::int32_t x;
    std::int32_t y;
    std::int32_t width;
    std::int32_t height;
    std::int32_t hidden = 0;  // rows of the image above it that aren't drawn (construction)
};

// Coordinates are 16-bit and wrap around.
int Coordinate(std::uint32_t value) { return static_cast<std::int16_t>(value & 0xffff); }

Area AreaOf(Point16 position, Point16 offset, Point16 size) {
    const Point16 start = position.Add(offset);
    return {Coordinate(start.x), Coordinate(start.y), Coordinate(size.x), Coordinate(size.y)};
}

// Leaves only the bottom `kept` rows.
void HideUpperRows(Area& area, std::uint32_t kept) {
    const std::uint32_t hiddenRows = static_cast<std::uint32_t>(area.height) - kept;
    area.y = Coordinate(static_cast<std::uint32_t>(area.y) + hiddenRows);
    area.height = Coordinate(kept);
    area.hidden = Coordinate(hiddenRows);
}

bool Touches(const Area& area, const ClipRect& clip) {
    return area.x < clip.right && area.x + area.width >= clip.left && area.y < clip.bottom &&
           area.y + area.height >= clip.top;
}

// Player-colour layers and shadows that cross both edges are drawn past the right one, as in the original.
enum class BothEdges { Clipped, DrawnPastTheRight };

// Goes through the runs of an image's rows inside the clip rectangle and calls
//   draw(to, from, count, column, row)
// for the part of each run between its edges: `from` are its pixels of `pixelBytes` bytes each, `column` and `row` its
// place in the area.
template <std::size_t pixelBytes, typename Draw>
void DrawRuns(const SurfaceDesc& desc, const Area& area, const ClipRect& clip, BothEdges bothEdges,
              const std::uint8_t* rle, Draw draw) {
    const bool pastLeft = area.x < clip.left;
    const bool pastRight = area.x + area.width >= clip.right;
    const int left = pastLeft ? clip.left - area.x : 0;
    const int right = pastRight && (!pastLeft || bothEdges == BothEdges::Clipped)
                          ? clip.right - area.x
                          : std::numeric_limits<std::int32_t>::max();
    const int top = std::max(clip.top - area.y, 0);
    const int bottom = std::min(clip.bottom - area.y, area.height);

    for (int row = -area.hidden; row < bottom; ++row) {
        std::uint16_t* const pixels = static_cast<std::uint16_t*>(desc.surface) +
                                      static_cast<std::ptrdiff_t>(desc.pitch / 2) * (area.y + row) + area.x;
        int column = 0;
        bool last;
        do {
            const int count = rle[0];
            last = (rle[1] & kLastRun) != 0;
            column += rle[1] & kSkipMask;
            rle += 2;
            if (row >= top) {
                const int first = std::clamp(left - column, 0, count);
                const int end = std::clamp(right - column, first, count);
                draw(pixels + column + first, rle + static_cast<std::size_t>(first) * pixelBytes, end - first,
                     column + first, row);
            }
            column += count;
            rle += static_cast<std::size_t>(count) * pixelBytes;
        } while (!last);
    }
}

// Draws a 16-bit sprite; its rows from `dissolveFrom` up to 8 further go through the dither mask's rows, those before
// (above the sprite) don't exist.
void DrawPixels(const SurfaceDesc& desc, const Area& area, const ClipRect& clip, const std::uint8_t* rle,
                std::uint32_t brightness, int dissolveFrom) {
    const Shading shading = ShadingOf(brightness);
    const Shading dissolving = DissolvingShadingOf(brightness);
    DrawRuns<sizeof(std::uint16_t)>(desc, area, clip, BothEdges::Clipped, rle,
                                    [&](std::uint16_t* to, const std::uint8_t* from, int count, int column, int row) {
                                        const int maskRow = row - dissolveFrom;
                                        if (maskRow >= kDissolveRows) {
                                            shading.Draw(to, from, count);
                                            return;
                                        }
                                        const auto& mask = g_ditherMasks[maskRow];
                                        for (int i = 0; i < count; ++i) {
                                            if (mask[static_cast<std::uint32_t>(column + i) % kDitherColumns] != 0) {
                                                dissolving.Draw(to + i, from + 2 * i, 1);
                                            }
                                        }
                                    });
}

}  // namespace

S3RE_METHOD(0x005fadb0, gfx::GfxDword::DrawSprite);

// Draws a 16-bit sprite (buildings, settlers, objects) at a position and brightness, clipped, optionally only partly (a
// building under construction rising from the ground).
void gfx::GfxDword::DrawSprite(const SurfaceDesc* desc, const s3re::game::gfx::Point16* pos, const ClipRect* clip,
                               std::uint32_t brightness, std::uint32_t fraction) {
    Area area = AreaOf(*pos, RecordOf<SpriteStart>(*this)->offset, PointAt4());
    int dissolveFrom = -kDissolveRows;  // nothing dissolves
    if (fraction != 0 && fraction != kWholeSprite) {
        // The rows drawn so far, the dissolving ones included: these start above the sprite when it is nearly done.
        const std::uint32_t rows = (static_cast<std::uint32_t>(area.height + kDissolveRows) * fraction) >> 16;
        HideUpperRows(area, std::min(static_cast<std::uint32_t>(area.height), rows));
        dissolveFrom = area.height - static_cast<int>(rows);
    }
    if (Touches(area, *clip) && fraction != 0) {
        DrawPixels(*desc, area, *clip, SpriteRleData16(), brightness, dissolveFrom);
    }
}

S3RE_METHOD(0x005f64c0, gfx::GfxDword::DrawGuiImage);

// Draws a GUI image (menus, buttons, panels) at a position and brightness, clipped.
void gfx::GfxDword::DrawGuiImage(const SurfaceDesc* desc, s3re::game::gfx::Point16 pos, ClipRect clip,
                                 std::uint32_t brightness) {
    const Area area = AreaOf(pos, PointAt4(), PointAt0());  // (a GUI image has its offset at +4)
    if (Touches(area, clip)) {
        DrawPixels(*desc, area, clip, GuiRleData(), brightness, -kDissolveRows);
    }
}

S3RE_METHOD(0x005fc5f0, gfx::GfxDword::DrawColorIndexed);

// Draws the player-colour layer of a sprite (8-bit indexes into a palette of the player's colours).
void gfx::GfxDword::DrawColorIndexed(const SurfaceDesc* desc, const s3re::game::gfx::Point16* pos, const ClipRect* clip,
                                     const std::uint16_t* palette) {
    const Area area = AreaOf(*pos, RecordOf<SpriteStart>(*this)->offset, PointAt4());
    if (!Touches(area, *clip)) {
        return;
    }
    DrawRuns<sizeof(std::uint8_t)>(
        *desc, area, *clip, BothEdges::DrawnPastTheRight, SpriteRleData(),
        [palette](std::uint16_t* to, const std::uint8_t* from, int count, int, std::int32_t) {
            std::transform(from, from + count, to, [palette](std::uint8_t colour) { return palette[colour]; });
        });
}

S3RE_METHOD(0x005fcdc0, gfx::GfxDword::DrawShadow);

// Draws a sprite's shadow (darkens what is below it), clipped, optionally only its bottom part (construction). `shift`
// moves the checkerboard of dithered shadows.
void gfx::GfxDword::DrawShadow(const SurfaceDesc* desc, const s3re::game::gfx::Point16* pos, const ClipRect* clip,
                               int shift, std::uint32_t fraction) {
    Area area = AreaOf(*pos, RecordOf<SpriteStart>(*this)->offset, PointAt4());
    if (fraction != kWholeSprite && fraction != 0) {
        HideUpperRows(area, (static_cast<std::uint32_t>(area.height) * fraction) >> 16);
    }
    if (!Touches(area, *clip) || fraction == 0) {
        return;
    }
    const int phase = area.x + area.y + shift;
    DrawRuns<0>(*desc, area, *clip, BothEdges::DrawnPastTheRight, SpriteRleData(),
                [phase](std::uint16_t* to, const std::uint8_t*, int count, int column, int row) {
                    DrawShadowSpan(to, count, phase + row + column);
                });
}

}  // namespace s3re::game
