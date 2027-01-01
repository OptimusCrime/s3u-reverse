// The rows of a run-length coded image and the blitters of 16-bit sprites.
//
// A row is a list of runs: a byte `count`, a byte `flags` (bits 0..6: transparent pixels before the run, bit 7: the
// row's last run), then `count` pixels (2 bytes each in 16-bit sprites, 1 byte in player-colour layers, none in
// shadows).
//
// A building under construction dissolves at its top: up to 8 rows are drawn through a dither mask (g_ditherMasks, 8
// rows of 16 bytes) whose place moves with every pixel, drawn or transparent. In the blitters that clip at the right, a
// run starting at or past the edge isn't counted in the row's position: what follows is past the edge anyway.

#include "game/graphics/gfx_rle.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

using gfx::ClipRect;
using gfx::SurfaceDesc;

void Rle16VerticalClip(std::int32_t visible, std::int32_t* skipTop, std::uint32_t pos, std::uint32_t size, std::int32_t,
                       std::int32_t top, std::int32_t, std::int32_t bottom, std::int32_t* rowsAfter,
                       std::int32_t* masked, std::int32_t* maskStart);
// below
void Rle16SkipRows(const gfx::SurfaceDesc* desc, std::int32_t rowsA, std::int32_t rowsB, const std::uint8_t** rle,
                   std::uint16_t** dst);

namespace {

// The run header: count, flags.
constexpr std::uint8_t kLastRun = 0x80;
constexpr std::uint8_t kSkipMask = 0x7f;
constexpr std::uint32_t kMaskPhaseWrap = 15;
constexpr std::uint32_t kDitherRowBytes = 16;
// Dissolving rows at the top of a partly built sprite.
constexpr std::int32_t kMaxMaskedRows = 8;

std::int16_t PointX(std::uint32_t point) { return static_cast<std::int16_t>(point & 0xffff); }
std::int16_t PointY(std::uint32_t point) { return static_cast<std::int16_t>(point >> 16); }
// A 16-bit pixel and two neighbouring ones of the RLE byte stream.
std::uint16_t PixelAt(const std::uint8_t* rle) {
    std::uint16_t pixel;
    std::memcpy(&pixel, rle, sizeof(pixel));
    return pixel;
}

// lpSurface + ((pitch * y) >> 1 + x) * 2 (0x5fc168..0x5fc18f).
std::uint16_t* SpriteRowStart(const SurfaceDesc& desc, std::uint32_t pos) {
    // (signed: a sprite may start above or to the left of the surface)
    const std::ptrdiff_t row = (desc.pitch * PointY(pos)) >> 1;
    return static_cast<std::uint16_t*>(desc.surface) + (row + PointX(pos));
}

// Pixels from one row to the next.
std::uint32_t RowStep(const SurfaceDesc& desc) { return static_cast<std::uint32_t>(desc.pitch) >> 1; }

const std::uint8_t* DitherMaskRow(std::int32_t row) {
    return &g_ditherMasks[0][0] + static_cast<std::uint32_t>(row) * kDitherRowBytes;
}

void MaskedSpan(std::uint16_t** dst, std::uint16_t* end, const std::uint8_t** src, const std::uint8_t* mask,
                std::uint32_t* phase) {
    g_maskedSpan.get()(dst, end, src, mask, phase);
}

// The shade span for `pixels` pixels: pairs, then the odd one.
void ShadeSpan(std::uint16_t** dst, std::uint32_t pixels, const std::uint8_t** src) {
    g_shadeSpan.get()(dst, *dst + (pixels & 0xfe), src, pixels & 1);
}

// The rows of a sprite after vertical clipping (Rle16VerticalClip's outputs).
struct Rows {
    std::int32_t skipTop;
    std::int32_t rowsAfter;
    std::int32_t masked;
    std::int32_t maskStart;
};

// The common start of every blitter: dst row, vertical clip, skipped rows.
Rows StartSprite(std::int32_t visible, std::int32_t hidden, const SurfaceDesc& desc, std::uint32_t pos,
                 std::uint32_t size, const ClipRect& clip, const std::uint8_t** rle, std::uint16_t** dstRow) {
    *dstRow = SpriteRowStart(desc, pos);
    Rows rows{};
    Rle16VerticalClip(visible, &rows.skipTop, pos, size, clip.left, clip.top, clip.right, clip.bottom, &rows.rowsAfter,
                      &rows.masked, &rows.maskStart);
    Rle16SkipRows(&desc, rows.skipTop, hidden, rle, dstRow);
    return rows;
}

// One run's header, read and stepped over.
struct Run {
    std::uint32_t count;
    std::uint32_t skip;
    bool last;
};

Run ReadRun(const std::uint8_t** rle) {
    const Run run{(*rle)[0], static_cast<std::uint32_t>((*rle)[1] & kSkipMask), ((*rle)[1] & kLastRun) != 0};
    *rle += 2;
    return run;
}

// The masked rows: a run is clipped to [left, right) (0 = no edge) and its
// drawn part goes through the masked span; the phase counts every pixel.
// Which pixels are drawn follows the order of the original's branches.
enum class Edges { None, Left, Right, Both };

}  // namespace

void BlitRle16_ClipLeft(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                        std::uint32_t size, const std::uint8_t* rle, ClipRect clip);
void BlitRle16_ClipBoth(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                        std::uint32_t size, const std::uint8_t* rle, ClipRect clip);
void BlitRle16_ClipRight(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                         std::uint32_t size, const std::uint8_t* rle, ClipRect clip);
void BlitRle16_Shaded(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                      std::uint32_t size, const std::uint8_t* rle, ClipRect clip);
void BlitRle16_FullBright(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                          std::uint32_t size, const std::uint8_t* rle, ClipRect clip);

S3RE_FUNCTION(0x005fc160, BlitRle16_Shaded);

// Draws a 16-bit sprite that lies inside the clip rectangle's columns, at a brightness below full.
void BlitRle16_Shaded(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                      std::uint32_t size, const std::uint8_t* rle, ClipRect clip) {
    std::uint16_t* dstRow = nullptr;
    const Rows rows = StartSprite(visible, hidden, desc, pos, size, clip, &rle, &dstRow);
    for (std::int32_t row = 0; row < rows.masked; ++row) {
        std::uint16_t* dst = dstRow;
        std::uint32_t phase = 0;
        Run run;
        do {
            run = ReadRun(&rle);
            dst += run.skip;
            phase = (phase + run.skip) & kMaskPhaseWrap;
            MaskedSpan(&dst, dst + run.count, &rle, DitherMaskRow(rows.maskStart + row), &phase);
        } while (!run.last);
        dstRow += RowStep(desc);
    }
    for (std::int32_t row = 0; row < rows.rowsAfter; ++row) {
        std::uint16_t* dst = dstRow;
        Run run;
        do {
            run = ReadRun(&rle);
            dst += run.skip;
            ShadeSpan(&dst, run.count, &rle);
        } while (!run.last);
        dstRow += RowStep(desc);
    }
}

S3RE_FUNCTION(0x005fc350, BlitRle16_FullBright);

// Draws a 16-bit sprite inside the clip's columns at full brightness (plain copies).
void BlitRle16_FullBright(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                          std::uint32_t size, const std::uint8_t* rle, ClipRect clip) {
    std::uint16_t* dstRow = nullptr;
    const Rows rows = StartSprite(visible, hidden, desc, pos, size, clip, &rle, &dstRow);
    const std::uint8_t* src = rle;
    for (std::int32_t row = 0; row < rows.masked; ++row) {
        std::uint16_t* dst = dstRow;
        std::uint32_t phase = 0;
        const std::uint8_t* const mask = DitherMaskRow(rows.maskStart + row);
        Run run;
        do {
            run = ReadRun(&src);
            phase = (phase + run.skip) & kMaskPhaseWrap;
            dst += run.skip;
            for (const std::uint16_t* const end = dst + run.count; dst != end; ++dst, src += 2) {
                if (mask[phase] != 0) {
                    *dst = PixelAt(src);
                }
                phase = (phase + 1) & kMaskPhaseWrap;
            }
        } while (!run.last);
        dstRow += RowStep(desc);
    }
    for (std::int32_t row = 0; row < rows.rowsAfter; ++row) {
        std::uint16_t* dst = dstRow;
        Run run;
        do {
            run = ReadRun(&src);
            dst += run.skip;
            // Pairs, then the odd pixel.
            for (const std::uint16_t* const end = dst + (run.count & 0xfe); dst != end; dst += 2, src += 4) {
                std::memcpy(dst, src, 2 * sizeof(*dst));
            }
            if (run.count & 1) {
                *dst = PixelAt(src);
                ++dst;
                src += 2;
            }
        } while (!run.last);
        dstRow += RowStep(desc);
    }
}

namespace {

// Masked rows of the clipping blitters: per run, the part between the
// edges (left / right = 0 means that edge isn't clipped).
void MaskedClippedRun(const Run& run, std::uint16_t** dst, const std::uint8_t** rle, std::uint32_t* phase,
                      const std::uint8_t* mask, bool clipLeft, const std::uint16_t* left, bool clipRight,
                      const std::uint16_t* right) {
    std::uint16_t* const end = *dst + run.count;
    const bool beforeLeft = clipLeft && end <= left;
    const bool pastRight = clipRight && *dst >= right;
    if (clipLeft && clipRight) {
        // ClipBoth 0x5fb994..
        if (beforeLeft || pastRight) {
            *dst = end;
            *rle += run.count * 2;
            *phase = (*phase + run.count) & kMaskPhaseWrap;
        } else if (*dst >= left) {
            if (end <= right) {
                MaskedSpan(dst, end, rle, mask, phase);
            } else {
                const std::uint32_t cut = static_cast<std::uint32_t>(right - *dst);
                MaskedSpan(dst, *dst + cut, rle, mask, phase);
                *rle += (run.count - cut) * 2;
                *phase = (*phase + run.count - cut) & kMaskPhaseWrap;
            }
        } else if (end <= right) {
            const std::uint32_t cut = static_cast<std::uint32_t>(end - left);
            const std::uint32_t hiddenPixels = run.count - cut;
            *phase = (hiddenPixels + *phase) & kMaskPhaseWrap;
            *dst += hiddenPixels;
            *rle += hiddenPixels * 2;
            MaskedSpan(dst, *dst + cut, rle, mask, phase);
        } else {
            const std::uint32_t leftCut = static_cast<std::uint32_t>(left - *dst);
            const std::uint32_t rightCut = static_cast<std::uint32_t>(end - right);
            *dst += leftCut;
            *rle += leftCut * 2;
            *phase = (leftCut + *phase) & kMaskPhaseWrap;
            const std::uint32_t width = static_cast<std::uint32_t>(right - left);
            MaskedSpan(dst, *dst + width, rle, mask, phase);
            *rle += rightCut * 2;
            *phase = (rightCut + *phase) & kMaskPhaseWrap;
        }
    } else if (clipLeft) {
        // ClipLeft 0x5fb623..
        if (end <= left) {
            *rle += run.count * 2;
            *dst = end;
            *phase = (*phase + run.count) & kMaskPhaseWrap;
        } else if (*dst >= left) {
            MaskedSpan(dst, end, rle, mask, phase);
        } else {
            const std::uint32_t cut = static_cast<std::uint32_t>(end - left);
            const std::uint32_t hiddenPixels = run.count - cut;
            *phase = (hiddenPixels + *phase) & kMaskPhaseWrap;
            *dst += hiddenPixels;
            *rle += hiddenPixels * 2;
            MaskedSpan(dst, *dst + cut, rle, mask, phase);
        }
    } else {
        // ClipRight 0x5fbf15..
        if (end < right) {
            MaskedSpan(dst, end, rle, mask, phase);
        } else if (*dst >= right) {
            *rle += run.count * 2;  // dst is not advanced (quirk)
            *phase = (*phase + run.count) & kMaskPhaseWrap;
        } else {
            const std::uint32_t cut = static_cast<std::uint32_t>(right - *dst);
            MaskedSpan(dst, *dst + cut, rle, mask, phase);
            *phase = (run.count - cut + *phase) & kMaskPhaseWrap;
            *rle += (run.count - cut) * 2;
        }
    }
}

// Normal rows of the clipping blitters (shade spans, no phase).
void ShadeClippedRun(const Run& run, std::uint16_t** dst, const std::uint8_t** rle, bool clipLeft,
                     const std::uint16_t* left, bool clipRight, const std::uint16_t* right) {
    std::uint16_t* const end = *dst + run.count;
    if (clipLeft && clipRight) {
        // ClipBoth 0x5fbbff..
        if (end <= left || *dst >= right) {
            *dst = end;
            *rle += run.count * 2;
        } else if (*dst >= left) {
            if (end <= right) {
                ShadeSpan(dst, run.count, rle);
            } else {
                const std::uint32_t cut = static_cast<std::uint32_t>(right - *dst);
                ShadeSpan(dst, cut, rle);
                *rle += (run.count - cut) * 2;
            }
        } else if (end <= right) {
            const std::uint32_t cut = static_cast<std::uint32_t>(end - left);
            const std::uint32_t hiddenPixels = run.count - cut;
            *dst += hiddenPixels;
            *rle += hiddenPixels * 2;
            ShadeSpan(dst, cut, rle);
        } else {
            const std::uint32_t rightCut = static_cast<std::uint32_t>(end - right);
            const std::uint32_t leftCut = static_cast<std::uint32_t>(left - *dst);
            const std::uint32_t width = static_cast<std::uint32_t>(right - left);
            *dst += leftCut;
            *rle += leftCut * 2;
            ShadeSpan(dst, width, rle);
            *rle += rightCut * 2;
        }
    } else if (clipLeft) {
        // ClipLeft 0x5fb793..
        if (end <= left) {
            *rle += run.count * 2;
            *dst = end;
        } else if (*dst >= left) {
            ShadeSpan(dst, run.count, rle);
        } else {
            const std::uint32_t cut = static_cast<std::uint32_t>(end - left);
            const std::uint32_t hiddenPixels = run.count - cut;
            *dst += hiddenPixels;
            *rle += hiddenPixels * 2;
            ShadeSpan(dst, cut, rle);
        }
    } else {
        // ClipRight 0x5fc081..
        if (end < right) {
            ShadeSpan(dst, run.count, rle);
        } else if (*dst >= right) {
            *rle += run.count * 2;  // dst is not advanced (quirk)
        } else {
            const std::uint32_t cut = static_cast<std::uint32_t>(right - *dst);
            ShadeSpan(dst, cut, rle);
            *rle += (run.count - cut) * 2;
        }
    }
}

void BlitClipped(std::int32_t visible, std::int32_t hidden, const SurfaceDesc& desc, std::uint32_t pos,
                 std::uint32_t size, const std::uint8_t* rle, const ClipRect& clip, bool clipLeft, bool clipRight) {
    std::uint16_t* dstRow = nullptr;
    const Rows rows = StartSprite(visible, hidden, desc, pos, size, clip, &rle, &dstRow);
    const std::int32_t x = PointX(pos);
    const std::ptrdiff_t leftOffset = clip.left - x;  // (negative when the sprite starts inside)
    const std::ptrdiff_t rightOffset = clip.right - x;
    for (std::int32_t row = 0; row < rows.masked; ++row) {
        std::uint16_t* dst = dstRow;
        std::uint32_t phase = 0;
        const std::uint8_t* const mask = DitherMaskRow(rows.maskStart + row);
        Run run;
        do {
            run = ReadRun(&rle);
            phase = (phase + run.skip) & kMaskPhaseWrap;
            dst += run.skip;
            MaskedClippedRun(run, &dst, &rle, &phase, mask, clipLeft, dstRow + leftOffset, clipRight,
                             dstRow + rightOffset);
        } while (!run.last);
        dstRow += RowStep(desc);
    }
    for (std::int32_t row = 0; row < rows.rowsAfter; ++row) {
        std::uint16_t* dst = dstRow;
        Run run;
        do {
            run = ReadRun(&rle);
            dst += run.skip;
            ShadeClippedRun(run, &dst, &rle, clipLeft, dstRow + leftOffset, clipRight, dstRow + rightOffset);
        } while (!run.last);
        dstRow += RowStep(desc);
    }
}

}  // namespace

S3RE_FUNCTION(0x005fb4f0, BlitRle16_ClipLeft);

// Draws a 16-bit sprite cut off by the clip rectangle's left edge.
void BlitRle16_ClipLeft(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                        std::uint32_t size, const std::uint8_t* rle, ClipRect clip) {
    BlitClipped(visible, hidden, desc, pos, size, rle, clip, true, false);
}

S3RE_FUNCTION(0x005fb850, BlitRle16_ClipBoth);

// Draws a 16-bit sprite cut off at both sides of the clip rectangle.
void BlitRle16_ClipBoth(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                        std::uint32_t size, const std::uint8_t* rle, ClipRect clip) {
    BlitClipped(visible, hidden, desc, pos, size, rle, clip, true, true);
}

S3RE_FUNCTION(0x005fbdf0, BlitRle16_ClipRight);

// Draws a 16-bit sprite cut off by the clip rectangle's right edge.
void BlitRle16_ClipRight(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                         std::uint32_t size, const std::uint8_t* rle, ClipRect clip) {
    BlitClipped(visible, hidden, desc, pos, size, rle, clip, false, true);
}

// ---- Row helpers ----

void ColorIndexedVerticalClip(std::int32_t* skipTop, std::int32_t* rows, std::uint32_t pos, std::uint32_t size,
                              std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom);
void ShadowVerticalClip(std::int32_t* skipTop, std::int32_t* rows, std::uint32_t pos, std::uint32_t size,
                        std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom);
void ColorIndexedSkipRows(const SurfaceDesc* desc, std::int32_t rows, const std::uint8_t** rle, std::uint16_t** dst);
void ShadowSkipRows(const SurfaceDesc* desc, std::int32_t rowsA, std::int32_t rowsB, const std::uint8_t** rle,
                    std::uint16_t** dst);

S3RE_FUNCTION(0x005fb050, Rle16VerticalClip);

// Works out which rows of a sprite to draw: the rows cut by the clip rectangle's top and bottom, and the dissolving
// rows at the top of a building that is still being built.
void Rle16VerticalClip(std::int32_t visible, std::int32_t* skipTop, std::uint32_t pos, std::uint32_t size,
                       std::int32_t /*left*/, std::int32_t top, std::int32_t /*right*/, std::int32_t bottom,
                       std::int32_t* rowsAfter, std::int32_t* masked, std::int32_t* maskStart) {
    const std::int32_t height = PointY(size);
    const std::int32_t y = PointY(pos);
    *skipTop = 0;
    if (visible == height) {
        *masked =
            static_cast<std::uint32_t>(visible) < static_cast<std::uint32_t>(kMaxMaskedRows) ? visible : kMaxMaskedRows;
        *maskStart = 0;
    } else {
        const std::int32_t dissolving = height - visible + kMaxMaskedRows;
        *masked = dissolving;
        *maskStart = kMaxMaskedRows - dissolving;
        const std::int32_t current = *masked;
        *masked = current < height ? current : height;
    }
    *rowsAfter = height - *masked;
    if (y < top) {
        const std::int32_t above = top - y;
        *skipTop = above;
        const std::int32_t maskedNow = *masked;
        if (above < maskedNow) {
            *masked = maskedNow - above;
            *maskStart = *maskStart + *skipTop;
        } else {
            *rowsAfter = *rowsAfter + (maskedNow - above);
            *masked = 0;
            *maskStart = 0;
        }
    }
    if (y + height >= bottom) {
        const std::int32_t below = y - bottom + height;
        const std::int32_t after = *rowsAfter;
        if (below >= after) {
            *masked = *masked + (after - below);
            *rowsAfter = 0;
        } else {
            *rowsAfter = after - below;
        }
    }
}

S3RE_FUNCTION(0x005fb130, Rle16SkipRows);

// Steps over the RLE rows of a 16-bit sprite that aren't drawn.
void Rle16SkipRows(const SurfaceDesc* desc, std::int32_t rowsA, std::int32_t rowsB, const std::uint8_t** rle,
                   std::uint16_t** dst) {
    const std::uint8_t* p = *rle;
    for (std::uint32_t rows = static_cast<std::uint32_t>(rowsA + rowsB); rows != 0; --rows) {
        std::uint8_t flags;
        do {
            flags = p[1];
            p += p[0] * 2 + 2;
        } while (!(flags & kLastRun));
    }
    *dst += (desc->pitch * rowsA) >> 1;
    *rle = p;
}

S3RE_FUNCTION(0x005fc7d0, ColorIndexedVerticalClip);

// The rows of a player-colour sprite inside the clip rectangle.
void ColorIndexedVerticalClip(std::int32_t* skipTop, std::int32_t* rows, std::uint32_t pos, std::uint32_t size,
                              std::int32_t /*left*/, std::int32_t top, std::int32_t /*right*/, std::int32_t bottom) {
    const std::int32_t y = PointY(pos);
    const std::int32_t height = PointY(size);
    *skipTop = 0;
    *rows = height;
    if (y < top) {
        const std::int32_t above = top - y;
        *skipTop = above;
        *rows = *rows - above;
    }
    if (y + height >= bottom) {
        *rows = *rows + (bottom - y - height);
    }
}

S3RE_FUNCTION(0x005fcff0, ShadowVerticalClip);

// The rows of a shadow inside the clip rectangle.
void ShadowVerticalClip(std::int32_t* skipTop, std::int32_t* rows, std::uint32_t pos, std::uint32_t size,
                        std::int32_t /*left*/, std::int32_t top, std::int32_t /*right*/, std::int32_t bottom) {
    const std::int32_t y = PointY(pos);
    const std::int32_t height = PointY(size);
    *skipTop = 0;
    *rows = height;
    if (y < top) {
        const std::int32_t skip = *skipTop + (top - y);
        *skipTop = skip;
        *rows = *rows - skip;
    }
    if (y + height >= bottom) {
        *rows = *rows + (bottom - y - height);
    }
}

S3RE_FUNCTION(0x005fc810, ColorIndexedSkipRows);

// Steps over the RLE rows of a player-colour sprite that aren't drawn.
void ColorIndexedSkipRows(const SurfaceDesc* desc, std::int32_t rows, const std::uint8_t** rle, std::uint16_t** dst) {
    const std::uint8_t* p = *rle;
    for (std::int32_t left = rows; left > 0; --left) {
        std::uint8_t flags;
        do {
            flags = p[1];
            p += p[0] + 2;
        } while (!(flags & kLastRun));
    }
    *dst += (desc->pitch * rows) >> 1;
    *rle = p;
}

S3RE_FUNCTION(0x005fd040, ShadowSkipRows);

// Steps over the rows of a shadow that aren't drawn.
void ShadowSkipRows(const SurfaceDesc* desc, std::int32_t rowsA, std::int32_t rowsB, const std::uint8_t** rle,
                    std::uint16_t** dst) {
    const std::uint8_t* p = *rle;
    for (std::uint32_t rows = static_cast<std::uint32_t>(rowsB + rowsA); rows != 0; --rows) {
        std::uint8_t flags;
        do {
            flags = p[1];
            p += 2;
        } while (!(flags & kLastRun));
    }
    *dst += (desc->pitch * rowsA) >> 1;
    *rle = p;
}

}  // namespace s3re::game
