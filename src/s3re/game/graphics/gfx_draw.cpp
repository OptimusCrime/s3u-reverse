// Drawing a sprite: the methods that place and clip it and pick a blitter, and the blitters of player-colour layers and
// shadows. The 16-bit blitters and the row helpers are in gfx_rle.cpp; formats in re/graphics_formats.md.
//
// A sprite's position is the given point plus the image's own offset. Under construction (a fraction of 65536 below the
// whole) only its bottom rows are drawn. Player colours and shadows have no blitter for both edges: one that crosses
// the left and the right edge is drawn past the right one, as in the original.

#include "game/graphics/gfx_rle.h"
#include "game/graphics/gfx_spans.h"
#include "game/graphics/gfx_records.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/graphics/gfx_lookup.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// The blitters the Draw methods choose from (graphics/gfx_rle.cpp and below).
void BlitColorIndexed_Unclipped(const std::uint8_t* rle, const std::uint16_t* palette, gfx::SurfaceDesc desc,
                                std::uint32_t pos, std::uint32_t size, gfx::ClipRect clip);
void BlitColorIndexed_ClipRight(const std::uint8_t* rle, const std::uint16_t* palette, gfx::SurfaceDesc desc,
                                std::uint32_t pos, std::uint32_t size, gfx::ClipRect clip);
void BlitColorIndexed_ClipLeft(const std::uint8_t* rle, const std::uint16_t* palette, gfx::SurfaceDesc desc,
                               std::uint32_t pos, std::uint32_t size, gfx::ClipRect clip);
void BlitShadow_Unclipped(std::int32_t hidden, const std::uint8_t* rle, gfx::SurfaceDesc desc, std::uint32_t pos,
                          std::uint32_t size, gfx::ClipRect clip, std::uint32_t origin);
void BlitShadow_ClipRight(std::int32_t hidden, const std::uint8_t* rle, gfx::SurfaceDesc desc, std::uint32_t pos,
                          std::uint32_t size, gfx::ClipRect clip, std::uint32_t origin);
void BlitShadow_ClipLeft(std::int32_t hidden, const std::uint8_t* rle, gfx::SurfaceDesc desc, std::uint32_t pos,
                         std::uint32_t size, gfx::ClipRect clip, std::uint32_t origin);

namespace {

using gfx::ClipRect;
using gfx::GfxDword;
using gfx::SurfaceDesc;

// Fractions that mean "the whole sprite" (16.16).
constexpr std::uint32_t kWholeSprite = 0x10000;
// Brightness 248..255 draws with plain copies.
constexpr std::uint32_t kFullBrightness = 0xf8;
// The dissolving rows a partly built 16-bit sprite gets in addition.
constexpr std::int32_t kDissolveRows = 8;

constexpr std::uint8_t kLastRun = 0x80;
constexpr std::uint8_t kSkipMask = 0x7f;
constexpr std::uint32_t kShadowPhaseWrap = 31;

using Blit16Fn = void (*)(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                          std::uint32_t size, const std::uint8_t* rle, ClipRect clip);
using ColorBlitFn = void (*)(const std::uint8_t* rle, const std::uint16_t* palette, SurfaceDesc desc, std::uint32_t pos,
                             std::uint32_t size, ClipRect clip);
using ShadowBlitFn = void (*)(std::int32_t hidden, const std::uint8_t* rle, SurfaceDesc desc, std::uint32_t pos,
                              std::uint32_t size, ClipRect clip, std::uint32_t origin);

std::int16_t PointX(std::uint32_t point) { return static_cast<std::int16_t>(point & 0xffff); }
std::int16_t PointY(std::uint32_t point) { return static_cast<std::int16_t>(point >> 16); }
std::uint32_t WithY(std::uint32_t point, std::uint32_t y) { return (point & 0xffff) | (y & 0xffff) << 16; }

std::uint32_t Packed(gfx::Point16 point) { return point.x | static_cast<std::uint32_t>(point.y) << 16; }
gfx::Point16 Unpacked(std::uint32_t point) {
    return {static_cast<std::uint16_t>(point), static_cast<std::uint16_t>(point >> 16)};
}

// Point16::Add (0x5fdb00), the sum as a packed point.
std::uint32_t AddPoints(gfx::Point16 a, gfx::Point16 b) {
    gfx::Point16 sum;
    a.Add(&sum, &b);
    return Packed(sum);
}

// The image's size (PointAt4; PointAt0 for a GUI image) as a packed point.
std::uint32_t SpriteSize(GfxDword* image) {
    gfx::Point16 size;
    image->PointAt4(&size);
    return Packed(size);
}
std::uint32_t GuiSize(GfxDword* image) {
    gfx::Point16 size;
    image->PointAt0(&size);
    return Packed(size);
}

// The sprite's top-left pixel (as gfx_rle.cpp's blitters).
std::uint16_t* SpriteRowStart(const SurfaceDesc& desc, std::uint32_t pos) {
    // (signed: a sprite may start above or to the left of the surface)
    const std::ptrdiff_t row = (desc.pitch * PointY(pos)) >> 1;
    return static_cast<std::uint16_t*>(desc.surface) + (row + PointX(pos));
}

// Pixels from one row to the next.
std::uint32_t RowStep(const SurfaceDesc& desc) { return static_cast<std::uint32_t>(desc.pitch) >> 1; }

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

// Whether a sprite at x/y of size w/h touches the clip rectangle.
bool OverlapsClip(std::int32_t x, std::int32_t y, std::int32_t width, std::int32_t height, const ClipRect& clip) {
    return x < clip.right && x + width >= clip.left && y < clip.bottom && y + height >= clip.top;
}

}  // namespace

// ---- Draw methods ----

S3RE_METHOD(0x005fadb0, gfx::GfxDword::DrawSprite);

// Draws a 16-bit sprite (buildings, settlers, objects) at a position and brightness, clipped, optionally only partly (a
// building under construction rising from the ground).
void gfx::GfxDword::DrawSprite(const SurfaceDesc* desc, const s3re::game::gfx::Point16* pos, const ClipRect* clip,
                               std::uint32_t brightness, std::uint32_t fraction) {
    SelectBrightnessSpans(brightness);
    const auto offset = gfx::RecordOf<gfx::SpriteStart>(*this)->offset;
    std::uint32_t position = AddPoints(*pos, offset);
    std::uint32_t size = SpriteSize(this);
    const std::int32_t height = PointY(size);
    std::int32_t visible;
    std::int32_t hidden;
    if (fraction != 0 && fraction != kWholeSprite) {
        const std::uint32_t scaled = (static_cast<std::uint32_t>(height + kDissolveRows) * fraction) >> 16;
        const std::uint32_t kept =
            static_cast<std::uint32_t>(height) < scaled ? static_cast<std::uint32_t>(height) : scaled;
        const std::uint32_t hiddenRows = static_cast<std::uint32_t>(height) - kept;
        size = WithY(size, kept);
        position = WithY(position, static_cast<std::uint32_t>(PointY(position)) + hiddenRows);
        visible = static_cast<std::int32_t>(scaled);
        hidden = static_cast<std::int16_t>(hiddenRows & 0xffff);
    } else {
        visible = height + kDissolveRows;
        hidden = 0;
    }
    const std::int32_t x = PointX(position);
    const std::int32_t width = PointX(size);
    if (!OverlapsClip(x, PointY(position), width, PointY(size), *clip) || fraction == 0) {
        return;
    }
    Blit16Fn blitter;
    if (x < clip->left) {
        blitter = x + width < clip->right ? &BlitRle16_ClipLeft : &BlitRle16_ClipBoth;
    } else if (x + width >= clip->right) {
        blitter = &BlitRle16_ClipRight;
    } else {
        blitter = (brightness & ~7u) == kFullBrightness ? &BlitRle16_FullBright : &BlitRle16_Shaded;
    }
    const ClipRect clipCopy = *clip;
    const std::uint8_t* const rle = SpriteRleData16();
    blitter(visible, hidden, *desc, position, size, rle, clipCopy);
}

S3RE_METHOD(0x005f64c0, gfx::GfxDword::DrawGuiImage);

// Draws a GUI image (menus, buttons, panels) at a position and brightness, clipped.
void gfx::GfxDword::DrawGuiImage(const SurfaceDesc* desc, s3re::game::gfx::Point16 pos, ClipRect clip,
                                 std::uint32_t brightness) {
    MakePoint(0, 0);
    gfx::Point16 offset;
    PointAt4(&offset);  // (a GUI image has its offset there)
    const std::uint32_t position = AddPoints(pos, offset);
    SelectBrightnessSpans(brightness);
    const std::int32_t x = PointX(position);
    const std::int32_t y = PointY(position);
    if (x >= clip.right || x + PointX(GuiSize(this)) < clip.left || y >= clip.bottom ||
        y + PointY(GuiSize(this)) < clip.top) {
        return;
    }
    Blit16Fn blitter;
    const std::int32_t width = PointX(GuiSize(this));
    if (x < clip.left) {
        blitter = x + width < clip.right ? &BlitRle16_ClipLeft : &BlitRle16_ClipBoth;
    } else if (x + width >= clip.right) {
        blitter = &BlitRle16_ClipRight;
    } else {
        blitter = (brightness & ~7u) == kFullBrightness ? &BlitRle16_FullBright : &BlitRle16_Shaded;
    }
    const ClipRect clipCopy = clip;
    const std::uint8_t* const rle = GuiRleData();
    const std::int32_t visible = PointY(GuiSize(this)) + kDissolveRows;
    const std::uint32_t size = GuiSize(this);
    blitter(visible, 0, *desc, position, size, rle, clipCopy);
}

S3RE_METHOD(0x005fc5f0, gfx::GfxDword::DrawColorIndexed);

// Draws the player-colour layer of a sprite (8-bit indexes into a palette of the player's colours).
void gfx::GfxDword::DrawColorIndexed(const SurfaceDesc* desc, const s3re::game::gfx::Point16* pos, const ClipRect* clip,
                                     const std::uint16_t* palette) {
    MakePoint(0, 0);
    const auto offset = gfx::RecordOf<gfx::SpriteStart>(*this)->offset;
    std::uint32_t position = AddPoints(*pos, offset);
    const std::int32_t x = PointX(position);
    const std::int32_t y = PointY(position);
    if (x >= clip->right || PointX(SpriteSize(this)) + x < clip->left || y >= clip->bottom ||
        PointY(SpriteSize(this)) + y < clip->top) {
        return;
    }
    ColorBlitFn blitter;
    if (x < clip->left) {
        blitter = &BlitColorIndexed_ClipLeft;
    } else if (PointX(SpriteSize(this)) + x >= clip->right) {
        blitter = &BlitColorIndexed_ClipRight;
    } else {
        blitter = &BlitColorIndexed_Unclipped;
    }
    const ClipRect clipCopy = *clip;
    const std::uint8_t* const rle = SpriteRleData();
    const std::uint32_t size = SpriteSize(this);
    blitter(rle, palette, *desc, position, size, clipCopy);
}

S3RE_METHOD(0x005fcdc0, gfx::GfxDword::DrawShadow);

// Draws a sprite's shadow (darkens what is below it), clipped, optionally only its bottom part (construction).
void gfx::GfxDword::DrawShadow(const SurfaceDesc* desc, const s3re::game::gfx::Point16* pos, const ClipRect* clip,
                               std::int32_t shift, std::uint32_t fraction) {
    MakePoint(0, 0);
    MakePoint(0, 0);
    MakePoint(0, 0);
    const auto offset = gfx::RecordOf<gfx::SpriteStart>(*this)->offset;
    std::uint32_t position = AddPoints(*pos, offset);
    std::uint32_t size = SpriteSize(this);
    std::int32_t hidden = 0;
    if (fraction != kWholeSprite && fraction != 0) {
        const std::uint32_t kept =
            (static_cast<std::uint32_t>(static_cast<std::int32_t>(PointY(size))) * fraction) >> 16;
        const std::uint32_t hiddenRows = static_cast<std::uint32_t>(PointY(size)) - kept;
        position = WithY(position, static_cast<std::uint32_t>(PointY(position)) + hiddenRows);
        size = WithY(size, kept);
        hidden = static_cast<std::int16_t>(hiddenRows & 0xffff);
    }
    const std::uint32_t origin = AddPoints(Unpacked(position), MakePoint(static_cast<std::uint32_t>(shift), 0));
    const std::int32_t x = PointX(position);
    const std::int32_t width = PointX(size);
    if (!OverlapsClip(x, PointY(position), width, PointY(size), *clip) || fraction == 0) {
        return;
    }
    ShadowBlitFn blitter;
    if (x < clip->left) {
        blitter = &BlitShadow_ClipLeft;
    } else if (x + width >= clip->right) {
        blitter = &BlitShadow_ClipRight;
    } else {
        blitter = &BlitShadow_Unclipped;
    }
    const ClipRect clipCopy = *clip;
    const std::uint8_t* const rle = SpriteRleData();
    blitter(hidden, rle, *desc, position, size, clipCopy, origin);
}

// ---- Colour-indexed blitters ----

namespace {

enum class Clip { None, Left, Right };

void BlitColorIndexed(const std::uint8_t* rle, const std::uint16_t* palette, const SurfaceDesc& desc, std::uint32_t pos,
                      std::uint32_t size, const ClipRect& clip, Clip side) {
    std::uint16_t* dstRow = SpriteRowStart(desc, pos);
    std::int32_t skipTop;
    std::int32_t rows;
    ColorIndexedVerticalClip(&skipTop, &rows, pos, size, clip.left, clip.top, clip.right, clip.bottom);
    ColorIndexedSkipRows(&desc, skipTop, &rle, &dstRow);
    const std::int32_t x = PointX(pos);
    const std::ptrdiff_t edgeOffset = (side == Clip::Left ? clip.left : clip.right) - x;
    const auto copy = [palette, &rle](std::uint16_t*& dst, std::uint32_t pixels) {
        for (std::uint32_t i = 0; i < pixels; ++i, ++dst, ++rle) {
            *dst = palette[*rle];
        }
    };
    for (std::int32_t row = 0; row < rows; ++row) {
        std::uint16_t* dst = dstRow;
        const std::uint16_t* const edge = dstRow + edgeOffset;
        Run run;
        do {
            run = ReadRun(&rle);
            dst += run.skip;
            std::uint16_t* const end = dst + run.count;
            if (side == Clip::None) {
                copy(dst, run.count);
            } else if (side == Clip::Right) {
                // 0x5fca8a..
                if (end < edge) {
                    copy(dst, run.count);
                } else if (dst >= edge) {
                    rle += run.count;  // dst is not advanced (quirk)
                } else {
                    const std::uint32_t cut = static_cast<std::uint32_t>(edge - dst);
                    copy(dst, cut);
                    rle += run.count - cut;
                }
            } else {
                // 0x5fcc1e..
                if (end <= edge) {
                    rle += run.count;
                    dst = end;
                } else if (dst >= edge) {
                    copy(dst, run.count);
                } else {
                    const std::uint32_t cut = static_cast<std::uint32_t>(end - edge);
                    const std::uint32_t hiddenPixels = run.count - cut;
                    rle += hiddenPixels;
                    dst += hiddenPixels;
                    copy(dst, cut);
                }
            }
        } while (!run.last);
        dstRow += RowStep(desc);
    }
}

}  // namespace

S3RE_FUNCTION(0x005fc860, BlitColorIndexed_Unclipped);

// Draws a player-colour layer that lies inside the clip's columns.
void BlitColorIndexed_Unclipped(const std::uint8_t* rle, const std::uint16_t* palette, SurfaceDesc desc,
                                std::uint32_t pos, std::uint32_t size, ClipRect clip) {
    BlitColorIndexed(rle, palette, desc, pos, size, clip, Clip::None);
}

S3RE_FUNCTION(0x005fc9a0, BlitColorIndexed_ClipRight);

// Draws a player-colour layer cut off by the clip's right edge.
void BlitColorIndexed_ClipRight(const std::uint8_t* rle, const std::uint16_t* palette, SurfaceDesc desc,
                                std::uint32_t pos, std::uint32_t size, ClipRect clip) {
    BlitColorIndexed(rle, palette, desc, pos, size, clip, Clip::Right);
}

S3RE_FUNCTION(0x005fcb30, BlitColorIndexed_ClipLeft);

// Draws a player-colour layer cut off by the clip's left edge.
void BlitColorIndexed_ClipLeft(const std::uint8_t* rle, const std::uint16_t* palette, SurfaceDesc desc,
                               std::uint32_t pos, std::uint32_t size, ClipRect clip) {
    BlitColorIndexed(rle, palette, desc, pos, size, clip, Clip::Left);
}

// ---- Shadow blitters ----

namespace {

// C's x % 32, made non-negative (0x5fd1bb..0x5fd21c).
std::int32_t PositiveMod32(std::int32_t value) {
    std::int32_t rest = value % 32;
    if (rest < 0) {
        rest += 32;
    }
    return rest % 32;
}

void ShadowSpan(std::uint16_t** dst, std::uint16_t* end, std::uint32_t* phase, std::uint32_t parity) {
    g_shadowSpan->span(dst, end, phase, parity);
}

void BlitShadow(std::int32_t hidden, const std::uint8_t* rle, const SurfaceDesc& desc, std::uint32_t pos,
                std::uint32_t size, const ClipRect& clip, std::uint32_t origin, Clip side) {
    std::uint16_t* dstRow = SpriteRowStart(desc, pos);
    std::int32_t skipTop;
    std::int32_t rows;
    ShadowVerticalClip(&skipTop, &rows, pos, size, clip.left, clip.top, clip.right, clip.bottom);
    ShadowSkipRows(&desc, skipTop, hidden, &rle, &dstRow);
    const std::int32_t rowPhase = PositiveMod32(PointY(origin));
    const std::uint32_t startPhase = static_cast<std::uint32_t>(PositiveMod32(PointX(origin)));
    std::int32_t parity = (rowPhase + skipTop) % 32;
    const std::int32_t x = PointX(pos);
    const std::ptrdiff_t edgeOffset = (side == Clip::Left ? clip.left : clip.right) - x;
    for (std::int32_t row = 0; row < rows; ++row) {
        std::uint16_t* dst = dstRow;
        std::uint32_t phase = startPhase;
        const std::uint16_t* const edge = dstRow + edgeOffset;
        const std::uint32_t parityArg = static_cast<std::uint32_t>(parity);
        Run run;
        do {
            run = ReadRun(&rle);
            dst += run.skip;
            phase = (run.skip + phase) & kShadowPhaseWrap;
            std::uint16_t* const end = dst + run.count;
            if (side == Clip::None) {
                ShadowSpan(&dst, end, &phase, parityArg);
            } else if (side == Clip::Right) {
                // 0x5fd487..
                if (end < edge) {
                    ShadowSpan(&dst, end, &phase, parityArg);
                } else if (dst >= edge) {
                    phase = (run.count + phase) & kShadowPhaseWrap;  // dst is not advanced (quirk)
                } else {
                    const std::uint32_t cut = static_cast<std::uint32_t>(edge - dst);
                    ShadowSpan(&dst, dst + cut, &phase, parityArg);
                    phase = (run.count - cut + phase) & kShadowPhaseWrap;
                }
            } else {
                // 0x5fd6ee..
                if (end <= edge) {
                    dst = end;
                    phase = (phase + run.count) & kShadowPhaseWrap;
                } else if (dst >= edge) {
                    ShadowSpan(&dst, end, &phase, parityArg);
                } else {
                    const std::uint32_t cut = static_cast<std::uint32_t>(end - edge);
                    const std::uint32_t hiddenPixels = run.count - cut;
                    phase = (hiddenPixels + phase) & kShadowPhaseWrap;
                    dst += hiddenPixels;
                    ShadowSpan(&dst, dst + cut, &phase, parityArg);
                }
            }
        } while (!run.last);
        dstRow += RowStep(desc);
        parity = (parity + 1) % 32;
    }
}

}  // namespace

S3RE_FUNCTION(0x005fd120, BlitShadow_Unclipped);

// Draws a shadow that lies inside the clip's columns.
void BlitShadow_Unclipped(std::int32_t hidden, const std::uint8_t* rle, SurfaceDesc desc, std::uint32_t pos,
                          std::uint32_t size, ClipRect clip, std::uint32_t origin) {
    BlitShadow(hidden, rle, desc, pos, size, clip, origin, Clip::None);
}

S3RE_FUNCTION(0x005fd310, BlitShadow_ClipRight);

// Draws a shadow cut off by the clip's right edge.
void BlitShadow_ClipRight(std::int32_t hidden, const std::uint8_t* rle, SurfaceDesc desc, std::uint32_t pos,
                          std::uint32_t size, ClipRect clip, std::uint32_t origin) {
    BlitShadow(hidden, rle, desc, pos, size, clip, origin, Clip::Right);
}

S3RE_FUNCTION(0x005fd570, BlitShadow_ClipLeft);

// Draws a shadow cut off by the clip's left edge.
void BlitShadow_ClipLeft(std::int32_t hidden, const std::uint8_t* rle, SurfaceDesc desc, std::uint32_t pos,
                         std::uint32_t size, ClipRect clip, std::uint32_t origin) {
    BlitShadow(hidden, rle, desc, pos, size, clip, origin, Clip::Left);
}

}  // namespace s3re::game
