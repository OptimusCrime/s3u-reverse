// RLE row handling and the 16-bit sprite blitters (Dirk\graphicsdata.cpp).
//
// RLE rows (re/graphics_formats.md): each row is a list of runs, a byte
// `count`, a byte `flags` (bits 0..6: transparent pixels before the run,
// bit 7: last run of the row), then `count` pixels (2 bytes each for 16-bit
// sprites, 1 byte for colour-indexed ones, none for shadows).
//
// The surface is a DDSURFACEDESC copied by value (0x6c bytes; lPitch +0x10,
// lpSurface +0x24). A sprite's top-left pixel is at lpSurface +
// (((pitch * y) >> 1) + x) * 2 (32-bit product, logical shift; x and y the
// signed 16-bit position); each row adds (pitch >> 1) * 2.
//
// Rle16VerticalClip (0x5fb050): fastcall (ECX = visible, EDX = &skipTop,
//   stack: pos, size (Point16 by value), clip rect (4 ints), &rowsAfter,
//   &masked, &maskStart), ret 0x24. Splits the sprite's rows into `masked`
//   dissolving rows at the top (up to 8, drawn through the dither mask
//   rows maskStart.., for a building under construction: visible < height)
//   and `rowsAfter` normal rows, after clipping `skipTop` rows at the clip
//   top and the rows below the clip bottom. Memory is read back where the
//   original reads it (the out pointers may alias).
// ColorIndexedVerticalClip (0x5fc7d0) / ShadowVerticalClip (0x5fcff0):
//   fastcall (ECX = &skipTop, EDX = &rows, stack: pos, size, clip rect),
//   ret 0x18: rows = height minus the rows above the clip top and below
//   the clip bottom (the shadow version adds to *skipTop after zeroing it
//   and subtracts the new value: the same unless the pointers alias).
// Rle16SkipRows (0x5fb130): fastcall (ECX = surface desc*, EDX = rowsA,
//   stack: rowsB, &rle, &dst), ret 0xc: skips rowsA + rowsB RLE rows
//   (unsigned count, 0 = none) and moves dst down by rowsA rows only
//   ((pitch * rowsA) >> 1) * 2; dst stored first, then rle.
// ColorIndexedSkipRows (0x5fc810): fastcall (ECX = desc*, EDX = rows,
//   stack: &rle, &dst), ret 8: the same for 1-byte pixels (signed count).
// ShadowSkipRows (0x5fd040): like Rle16SkipRows for shadow runs (2 bytes).
//
// The blitters (fastcall ECX = visible rows, EDX = hidden rows (skipped at
// the top, not moving dst), stack: surface desc by value, pos, size, RLE
// rows, clip rect by value), ret 0x88. Each calls Rle16VerticalClip and
// Rle16SkipRows, then draws the masked rows (dither mask row maskStart +
// row, phase reset per row and advanced by every transparent and drawn
// pixel) with g_maskedSpan and the normal rows with g_shadeSpan (pairs of
// pixels plus an odd one), both chosen by SelectBrightnessSpans:
//   BlitRle16_Shaded (0x5fc160): the sprite lies inside the clip's columns.
//   BlitRle16_FullBright (0x5fc350): the same with the spans inlined as
//     copies (brightness 248..255).
//   BlitRle16_ClipLeft (0x5fb4f0), ClipRight (0x5fbdf0), ClipBoth
//     (0x5fb850): runs are cut at clip left / right (edge = row +
//     (clip - x) * 2). Partly visible runs skip (pixels) or stop at the
//     edge. Quirk kept: in ClipRight a run starting at or past the right
//     edge advances the RLE pointer but not dst (the next runs are past the
//     edge anyway).
// The dither masks: g_ditherMasks (0x7a2b58), 8 rows of 16 bytes.

#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/tables.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace s3re::game {

using gfx::ClipRect;
using gfx::SurfaceDesc;

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Rle16VerticalClip(std::int32_t visible, std::int32_t* skipTop, std::uint32_t pos, std::uint32_t size, std::int32_t, std::int32_t top, std::int32_t, std::int32_t bottom, std::int32_t* rowsAfter, std::int32_t* masked, std::int32_t* maskStart);  // below
void __fastcall Rle16SkipRows(const gfx::SurfaceDesc* desc, std::int32_t rowsA, std::int32_t rowsB, const std::uint8_t** rle, std::uint16_t** dst);  // below
void __fastcall SelectBrightnessSpans(std::uint32_t brightness);  // graphics/gfx_spans.cpp

namespace {

constexpr std::uintptr_t kRle16VerticalClip = 0x005fb050;
constexpr std::uintptr_t kRle16SkipRows = 0x005fb130;

// The run header: count, flags.
constexpr std::uint8_t kLastRun = 0x80;
constexpr std::uint8_t kSkipMask = 0x7f;
constexpr std::uint32_t kMaskPhaseWrap = 15;
constexpr std::uint32_t kDitherRowBytes = 16;
// Dissolving rows at the top of a partly built sprite.
constexpr std::int32_t kMaxMaskedRows = 8;

std::int16_t PointX(std::uint32_t point) {
    return static_cast<std::int16_t>(point & 0xffff);
}
std::int16_t PointY(std::uint32_t point) {
    return static_cast<std::int16_t>(point >> 16);
}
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
std::uint32_t RowStep(const SurfaceDesc& desc) {
    return static_cast<std::uint32_t>(desc.pitch) >> 1;
}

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

using SkipRowsFn = void(__fastcall*)(const SurfaceDesc* desc, std::int32_t rowsA, std::int32_t rowsB,
                                     const std::uint8_t** rle, std::uint16_t** dst);

// The common start of every blitter: dst row, vertical clip, skipped rows.
Rows StartSprite(std::int32_t visible, std::int32_t hidden, const SurfaceDesc& desc, std::uint32_t pos,
                 std::uint32_t size, const ClipRect& clip, const std::uint8_t** rle, std::uint16_t** dstRow) {
    *dstRow = SpriteRowStart(desc, pos);
    Rows rows{};
    S3RE_CALL(kRle16VerticalClip, Rle16VerticalClip)(visible, &rows.skipTop, pos, size, clip.left, clip.top,
                                                          clip.right, clip.bottom, &rows.rowsAfter, &rows.masked,
                                                          &rows.maskStart);
    S3RE_CALL(kRle16SkipRows, Rle16SkipRows)(&desc, rows.skipTop, hidden, rle, dstRow);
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

void __fastcall BlitRle16_ClipLeft(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                                   std::uint32_t size, const std::uint8_t* rle, ClipRect clip);
void __fastcall BlitRle16_ClipBoth(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                                   std::uint32_t size, const std::uint8_t* rle, ClipRect clip);
void __fastcall BlitRle16_ClipRight(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                                    std::uint32_t size, const std::uint8_t* rle, ClipRect clip);
void __fastcall BlitRle16_Shaded(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                                 std::uint32_t size, const std::uint8_t* rle, ClipRect clip);
void __fastcall BlitRle16_FullBright(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                                     std::uint32_t size, const std::uint8_t* rle, ClipRect clip);

using BlitFn = void(__fastcall*)(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                                 std::uint32_t size, const std::uint8_t* rle, ClipRect clip);

S3RE_HOOK(0x005fc160, BlitRle16_Shaded, decltype(&BlitRle16_Shaded), Original_BlitRle16_Shaded, BlitRle16_Shaded);

// Purpose: draws a 16-bit sprite that lies inside the clip rectangle's
// columns, at a brightness below full.
void __fastcall BlitRle16_Shaded(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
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

S3RE_HOOK(0x005fc350, BlitRle16_FullBright, decltype(&BlitRle16_FullBright), Original_BlitRle16_FullBright, BlitRle16_FullBright);

// Purpose: draws a 16-bit sprite inside the clip's columns at full
// brightness (plain copies).
void __fastcall BlitRle16_FullBright(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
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
            // 0x5fc457: the inlined level-7 masked span.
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
            // 0x5fc4e9: the inlined copy span (pairs, then the odd pixel).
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
                      const std::uint8_t* mask, bool clipLeft, const std::uint16_t* left, bool clipRight, const std::uint16_t* right) {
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
void ShadeClippedRun(const Run& run, std::uint16_t** dst, const std::uint8_t** rle, bool clipLeft, const std::uint16_t* left,
                     bool clipRight, const std::uint16_t* right) {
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

S3RE_HOOK(0x005fb4f0, BlitRle16_ClipLeft, decltype(&BlitRle16_ClipLeft), Original_BlitRle16_ClipLeft, BlitRle16_ClipLeft);

// Purpose: draws a 16-bit sprite cut off by the clip rectangle's left edge.
void __fastcall BlitRle16_ClipLeft(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                                   std::uint32_t size, const std::uint8_t* rle, ClipRect clip) {
    BlitClipped(visible, hidden, desc, pos, size, rle, clip, true, false);
}

S3RE_HOOK(0x005fb850, BlitRle16_ClipBoth, decltype(&BlitRle16_ClipBoth), Original_BlitRle16_ClipBoth, BlitRle16_ClipBoth);

// Purpose: draws a 16-bit sprite cut off at both sides of the clip rectangle.
void __fastcall BlitRle16_ClipBoth(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                                   std::uint32_t size, const std::uint8_t* rle, ClipRect clip) {
    BlitClipped(visible, hidden, desc, pos, size, rle, clip, true, true);
}

S3RE_HOOK(0x005fbdf0, BlitRle16_ClipRight, decltype(&BlitRle16_ClipRight), Original_BlitRle16_ClipRight, BlitRle16_ClipRight);

// Purpose: draws a 16-bit sprite cut off by the clip rectangle's right edge.
void __fastcall BlitRle16_ClipRight(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                                    std::uint32_t size, const std::uint8_t* rle, ClipRect clip) {
    BlitClipped(visible, hidden, desc, pos, size, rle, clip, false, true);
}

// ---------------------------------------------------------------------------
// Row helpers
// ---------------------------------------------------------------------------

void __fastcall Rle16VerticalClip(std::int32_t visible, std::int32_t* skipTop, std::uint32_t pos, std::uint32_t size,
                                  std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom,
                                  std::int32_t* rowsAfter, std::int32_t* masked, std::int32_t* maskStart);
void __fastcall Rle16SkipRows(const SurfaceDesc* desc, std::int32_t rowsA, std::int32_t rowsB, const std::uint8_t** rle,
                              std::uint16_t** dst);

using ClipFn = void(__fastcall*)(std::int32_t* skipTop, std::int32_t* rows, std::uint32_t pos, std::uint32_t size,
                                 std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom);

void __fastcall ColorIndexedVerticalClip(std::int32_t* skipTop, std::int32_t* rows, std::uint32_t pos,
                                         std::uint32_t size, std::int32_t left, std::int32_t top, std::int32_t right,
                                         std::int32_t bottom);
void __fastcall ShadowVerticalClip(std::int32_t* skipTop, std::int32_t* rows, std::uint32_t pos, std::uint32_t size,
                                   std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom);
void __fastcall ColorIndexedSkipRows(const SurfaceDesc* desc, std::int32_t rows, const std::uint8_t** rle,
                                     std::uint16_t** dst);
void __fastcall ShadowSkipRows(const SurfaceDesc* desc, std::int32_t rowsA, std::int32_t rowsB, const std::uint8_t** rle,
                               std::uint16_t** dst);

using VerticalClipFn = decltype(&Rle16VerticalClip);
S3RE_HOOK(0x005fb050, Rle16VerticalClip, VerticalClipFn, Original_Rle16VerticalClip, Rle16VerticalClip);

// Purpose: works out which rows of a sprite to draw: the rows cut by the
// clip rectangle's top and bottom, and the dissolving rows at the top of a
// building that is still being built.
void __fastcall Rle16VerticalClip(std::int32_t visible, std::int32_t* skipTop, std::uint32_t pos, std::uint32_t size,
                                  std::int32_t /*left*/, std::int32_t top, std::int32_t /*right*/,
                                  std::int32_t bottom, std::int32_t* rowsAfter, std::int32_t* masked,
                                  std::int32_t* maskStart) {
    const std::int32_t height = PointY(size);
    const std::int32_t y = PointY(pos);
    *skipTop = 0;
    if (visible == height) {
        *masked = static_cast<std::uint32_t>(visible) < static_cast<std::uint32_t>(kMaxMaskedRows) ? visible
                                                                                                    : kMaxMaskedRows;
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

S3RE_HOOK(0x005fb130, Rle16SkipRows, decltype(&Rle16SkipRows), Original_Rle16SkipRows, Rle16SkipRows);

// Purpose: steps over the RLE rows of a 16-bit sprite that aren't drawn.
void __fastcall Rle16SkipRows(const SurfaceDesc* desc, std::int32_t rowsA, std::int32_t rowsB, const std::uint8_t** rle,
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

S3RE_HOOK(0x005fc7d0, ColorIndexedVerticalClip, decltype(&ColorIndexedVerticalClip), Original_ColorIndexedVerticalClip, ColorIndexedVerticalClip);

// Purpose: the rows of a player-colour sprite inside the clip rectangle.
void __fastcall ColorIndexedVerticalClip(std::int32_t* skipTop, std::int32_t* rows, std::uint32_t pos,
                                         std::uint32_t size, std::int32_t /*left*/, std::int32_t top,
                                         std::int32_t /*right*/, std::int32_t bottom) {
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

S3RE_HOOK(0x005fcff0, ShadowVerticalClip, decltype(&ShadowVerticalClip), Original_ShadowVerticalClip, ShadowVerticalClip);

// Purpose: the rows of a shadow inside the clip rectangle.
void __fastcall ShadowVerticalClip(std::int32_t* skipTop, std::int32_t* rows, std::uint32_t pos, std::uint32_t size,
                                   std::int32_t /*left*/, std::int32_t top, std::int32_t /*right*/,
                                   std::int32_t bottom) {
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

using SkipRows8Fn = decltype(&ColorIndexedSkipRows);
S3RE_HOOK(0x005fc810, ColorIndexedSkipRows, SkipRows8Fn, Original_ColorIndexedSkipRows, ColorIndexedSkipRows);

// Purpose: steps over the RLE rows of a player-colour sprite that aren't drawn.
void __fastcall ColorIndexedSkipRows(const SurfaceDesc* desc, std::int32_t rows, const std::uint8_t** rle,
                                     std::uint16_t** dst) {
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

S3RE_HOOK(0x005fd040, ShadowSkipRows, decltype(&ShadowSkipRows), Original_ShadowSkipRows, ShadowSkipRows);

// Purpose: steps over the rows of a shadow that aren't drawn.
void __fastcall ShadowSkipRows(const SurfaceDesc* desc, std::int32_t rowsA, std::int32_t rowsB, const std::uint8_t** rle,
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
