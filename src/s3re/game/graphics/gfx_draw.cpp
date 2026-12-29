// Drawing a sprite (Dirk\graphicsdata.cpp): the GfxDword draw methods that
// position, clip and pick a blitter, and the blitters of the colour-indexed
// (player colour) and shadow sprites. The 16-bit blitters and the row
// helpers are in gfx_rle.cpp; formats in re/graphics_formats.md.
//
// GfxDword::DrawSprite (0x5fadb0): thiscall (desc*, pos*, clip*, brightness,
//   fraction), ret 0x14. SelectBrightnessSpans(brightness); the position is
//   pos + the sprite's offset (Point16::Add); size from PointAt4. A fraction
//   other than 0 and 0x10000 (16.16, construction progress) keeps the
//   bottom rows only: visible = ((h + 8) * fraction) >> 16 (signed 32-bit
//   product, logical shift), kept = min(h, visible) (unsigned compare),
//   hidden = h - kept (16 bits, sign-extended), y += hidden, h = kept;
//   otherwise visible = h + 8, hidden 0. Nothing is drawn if x >= right,
//   x + w < left, y >= bottom, y + h < top or the fraction is 0. Blitter:
//   x < left: ClipLeft (x + w < right) or ClipBoth; x + w >= right:
//   ClipRight; else FullBright for brightness 248..255 (the whole dword
//   & ~7 == 0xf8), Shaded otherwise. Arguments (visible, hidden, *desc,
//   pos, size, SpriteRleData16(), *clip).
// GfxDword::DrawGuiImage (0x5f64c0): thiscall (desc*, pos, clip (by
//   value), brightness), ret 0x1c: the same for a GUI image (offset +4,
//   size PointAt0, rows GuiRleData), visible = h + 8, hidden 0, no
//   fraction.
// GfxDword::DrawColorIndexed (0x5fc5f0): thiscall (desc*, pos*, clip*,
//   palette), ret 0x10: position and rejection as DrawSprite (no fraction);
//   x < left: BlitColorIndexed_ClipLeft (even when the sprite also crosses
//   the right edge: no ClipBoth, so such a sprite is drawn past the clip's
//   right edge; kept), x + w >= right: ClipRight, else Unclipped.
//   Arguments (SpriteRleData(), palette, *desc, pos, size, *clip).
// GfxDword::DrawShadow (0x5fcdc0): thiscall (desc*, pos*, clip*, shift,
//   fraction), ret 0x14: position pos + offset; a fraction other than 0 and
//   0x10000 keeps kept = (h * fraction) >> 16 rows (no +8), hidden = h -
//   kept, y += hidden; rejection as above (and fraction 0); the dither
//   origin is the position + (shift, 0). Blitter by x as DrawColorIndexed:
//   (hidden, SpriteRleData(), *desc, pos, size, *clip, dither origin).
//
// Colour-indexed blitters: fastcall (ECX = rle, EDX = palette (256 16-bit
//   colours), stack: desc, pos, size, clip), ret 0x84; vertical clip and
//   skipped rows by ColorIndexedVerticalClip / ColorIndexedSkipRows; each
//   pixel byte is looked up in the palette.
//   BlitColorIndexed_Unclipped (0x5fc860), _ClipRight (0x5fc9a0), _ClipLeft
//   (0x5fcb30). In ClipRight a run starting at or past the edge doesn't
//   advance dst (as in the 16-bit ClipRight).
// Shadow blitters: fastcall (ECX = hidden, EDX = rle, stack: desc, pos,
//   size, clip, dither origin), ret 0x88: ShadowVerticalClip /
//   ShadowSkipRows, then per run g_shadowSpan.span(&dst, end, &phase,
//   parity) with phase = origin.x mod 32 at each row start (+ every pixel
//   passed) and parity = (origin.y mod 32 + skipTop) % 32, + 1 per row (C
//   remainders; negative origins made positive).
//   BlitShadow_Unclipped (0x5fd120), _ClipRight (0x5fd310), _ClipLeft
//   (0x5fd570).

#include "game/graphics/gfx_records.h"
#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/gfx_layout.h"
#include "game/graphics/gfx_lookup.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
s3re::game::gfx::Point16* __fastcall Point16_Add(s3re::game::gfx::Point16* self, void*, s3re::game::gfx::Point16* out, const s3re::game::gfx::Point16* otherAddress);  // graphics/gfx_images.cpp
void __fastcall SelectBrightnessSpans(std::uint32_t brightness);  // graphics/gfx_spans.cpp
void __fastcall ShadowSpan_Dither(std::uint16_t** dst, std::uint16_t* dstEnd, std::uint32_t* phase, std::uint32_t parity);  // graphics/gfx_spans.cpp
void __fastcall ShadowSpan_Halve(std::uint16_t** dst, std::uint16_t* dstEnd, std::uint32_t* phase, std::uint32_t parity);  // graphics/gfx_spans.cpp
void __fastcall ColorIndexedVerticalClip(std::int32_t* skipTop, std::int32_t* rows, std::uint32_t pos, std::uint32_t size, std::int32_t, std::int32_t top, std::int32_t, std::int32_t bottom);  // graphics/gfx_rle.cpp
void __fastcall ColorIndexedSkipRows(const gfx::SurfaceDesc* desc, std::int32_t rows, const std::uint8_t** rle, std::uint16_t** dst);  // graphics/gfx_rle.cpp
void __fastcall ShadowVerticalClip(std::int32_t* skipTop, std::int32_t* rows, std::uint32_t pos, std::uint32_t size, std::int32_t, std::int32_t top, std::int32_t, std::int32_t bottom);  // graphics/gfx_rle.cpp
void __fastcall ShadowSkipRows(const gfx::SurfaceDesc* desc, std::int32_t rowsA, std::int32_t rowsB, const std::uint8_t** rle, std::uint16_t** dst);  // graphics/gfx_rle.cpp
s3re::game::gfx::Point16* __fastcall GfxDword_PointAt4(s3re::game::gfx::GfxDword* self, void*, s3re::game::gfx::Point16* out);  // graphics/gfx_images.cpp
const std::uint8_t* __fastcall GfxDword_SpriteRleData16(s3re::game::gfx::GfxDword* self, void*);  // graphics/gfx_images.cpp
s3re::game::gfx::Point16* __fastcall GfxDword_PointAt0(s3re::game::gfx::GfxDword* self, void*, s3re::game::gfx::Point16* out);  // graphics/gfx_images.cpp
const std::uint8_t* __fastcall GfxDword_GuiRleData(s3re::game::gfx::GfxDword* self, void*);  // graphics/gfx_images.cpp
const std::uint8_t* __fastcall GfxDword_SpriteRleData(s3re::game::gfx::GfxDword* self, void*);  // graphics/gfx_images.cpp

// The blitters the Draw methods choose from (graphics/gfx_rle.cpp and below).
void __fastcall BlitRle16_ClipLeft(std::int32_t visible, std::int32_t hidden, gfx::SurfaceDesc desc, std::uint32_t pos,
    std::uint32_t size, const std::uint8_t* rle, gfx::ClipRect clip);
void __fastcall BlitRle16_ClipBoth(std::int32_t visible, std::int32_t hidden, gfx::SurfaceDesc desc, std::uint32_t pos,
    std::uint32_t size, const std::uint8_t* rle, gfx::ClipRect clip);
void __fastcall BlitRle16_ClipRight(std::int32_t visible, std::int32_t hidden, gfx::SurfaceDesc desc, std::uint32_t pos,
    std::uint32_t size, const std::uint8_t* rle, gfx::ClipRect clip);
void __fastcall BlitRle16_Shaded(std::int32_t visible, std::int32_t hidden, gfx::SurfaceDesc desc, std::uint32_t pos,
    std::uint32_t size, const std::uint8_t* rle, gfx::ClipRect clip);
void __fastcall BlitRle16_FullBright(std::int32_t visible, std::int32_t hidden, gfx::SurfaceDesc desc, std::uint32_t pos,
    std::uint32_t size, const std::uint8_t* rle, gfx::ClipRect clip);
void __fastcall BlitColorIndexed_Unclipped(const std::uint8_t* rle, const std::uint16_t* palette, gfx::SurfaceDesc desc,
    std::uint32_t pos, std::uint32_t size, gfx::ClipRect clip);
void __fastcall BlitColorIndexed_ClipRight(const std::uint8_t* rle, const std::uint16_t* palette, gfx::SurfaceDesc desc,
    std::uint32_t pos, std::uint32_t size, gfx::ClipRect clip);
void __fastcall BlitColorIndexed_ClipLeft(const std::uint8_t* rle, const std::uint16_t* palette, gfx::SurfaceDesc desc,
    std::uint32_t pos, std::uint32_t size, gfx::ClipRect clip);
void __fastcall BlitShadow_Unclipped(std::int32_t hidden, const std::uint8_t* rle, gfx::SurfaceDesc desc, std::uint32_t pos,
    std::uint32_t size, gfx::ClipRect clip, std::uint32_t origin);
void __fastcall BlitShadow_ClipRight(std::int32_t hidden, const std::uint8_t* rle, gfx::SurfaceDesc desc, std::uint32_t pos,
    std::uint32_t size, gfx::ClipRect clip, std::uint32_t origin);
void __fastcall BlitShadow_ClipLeft(std::int32_t hidden, const std::uint8_t* rle, gfx::SurfaceDesc desc, std::uint32_t pos,
    std::uint32_t size, gfx::ClipRect clip, std::uint32_t origin);

namespace {

using gfx::GfxDword;
using gfx::ClipRect;
using gfx::SurfaceDesc;

constexpr std::uintptr_t kSelectBrightnessSpans = 0x005fb4c0;
constexpr std::uintptr_t kColorIndexedVerticalClip = 0x005fc7d0;
constexpr std::uintptr_t kColorIndexedSkipRows = 0x005fc810;
constexpr std::uintptr_t kShadowVerticalClip = 0x005fcff0;
constexpr std::uintptr_t kShadowSkipRows = 0x005fd040;

// Fractions that mean "the whole sprite" (16.16).
constexpr std::uint32_t kWholeSprite = 0x10000;
// Brightness 248..255 draws with plain copies.
constexpr std::uint32_t kFullBrightness = 0xf8;
// The dissolving rows a partly built 16-bit sprite gets in addition.
constexpr std::int32_t kDissolveRows = 8;

constexpr std::uint8_t kLastRun = 0x80;
constexpr std::uint8_t kSkipMask = 0x7f;
constexpr std::uint32_t kShadowPhaseWrap = 31;

using Blit16Fn = void(__fastcall*)(std::int32_t visible, std::int32_t hidden, SurfaceDesc desc, std::uint32_t pos,
                                   std::uint32_t size, const std::uint8_t* rle, ClipRect clip);
using ColorBlitFn = void(__fastcall*)(const std::uint8_t* rle, const std::uint16_t* palette, SurfaceDesc desc, std::uint32_t pos,
                                      std::uint32_t size, ClipRect clip);
using ShadowBlitFn = void(__fastcall*)(std::int32_t hidden, const std::uint8_t* rle, SurfaceDesc desc, std::uint32_t pos,
                                       std::uint32_t size, ClipRect clip, std::uint32_t origin);

std::int16_t PointX(std::uint32_t point) {
    return static_cast<std::int16_t>(point & 0xffff);
}
std::int16_t PointY(std::uint32_t point) {
    return static_cast<std::int16_t>(point >> 16);
}
std::uint32_t WithY(std::uint32_t point, std::uint32_t y) {
    return (point & 0xffff) | (y & 0xffff) << 16;
}

std::uint32_t Packed(gfx::Point16 point) {
    return point.x | static_cast<std::uint32_t>(point.y) << 16;
}
gfx::Point16 Unpacked(std::uint32_t point) {
    return {static_cast<std::uint16_t>(point), static_cast<std::uint16_t>(point >> 16)};
}

// Point16::Point16 (0x5fdab0) into a local.
gfx::Point16 MakePoint(std::uint32_t x, std::uint32_t y) {
    gfx::Point16 point;
    point.Construct(x, y);
    return point;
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
std::uint32_t RowStep(const SurfaceDesc& desc) {
    return static_cast<std::uint32_t>(desc.pitch) >> 1;
}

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

// ---------------------------------------------------------------------------
// Draw methods
// ---------------------------------------------------------------------------

void __fastcall GfxDword_DrawSprite(s3re::game::gfx::GfxDword* self, void* edx, const SurfaceDesc* desc, const s3re::game::gfx::Point16* pos,
                                    const ClipRect* clip, std::uint32_t brightness, std::uint32_t fraction);
void __fastcall GfxDword_DrawGuiImage(s3re::game::gfx::GfxDword* self, void* edx, const SurfaceDesc* desc, s3re::game::gfx::Point16 pos,
                                      ClipRect clip, std::uint32_t brightness);
void __fastcall GfxDword_DrawColorIndexed(s3re::game::gfx::GfxDword* self, void* edx, const SurfaceDesc* desc,
                                          const s3re::game::gfx::Point16* pos, const ClipRect* clip, const std::uint16_t* palette);
void __fastcall GfxDword_DrawShadow(s3re::game::gfx::GfxDword* self, void* edx, const SurfaceDesc* desc, const s3re::game::gfx::Point16* pos,
                                    const ClipRect* clip, std::int32_t shift, std::uint32_t fraction);

using DrawSpriteFn = decltype(&GfxDword_DrawSprite);
S3RE_HOOK(0x005fadb0, GfxDword_DrawSprite, DrawSpriteFn, Original_GfxDword_DrawSprite, GfxDword_DrawSprite);

// Purpose: draws a 16-bit sprite (buildings, settlers, objects) at a
// position and brightness, clipped, optionally only partly (a building
// under construction rising from the ground).
void __fastcall GfxDword_DrawSprite(s3re::game::gfx::GfxDword* self, void* /*edx*/, const SurfaceDesc* desc, const s3re::game::gfx::Point16* pos,
                                    const ClipRect* clip, std::uint32_t brightness, std::uint32_t fraction) {
    S3RE_CALL(kSelectBrightnessSpans, SelectBrightnessSpans)(brightness);
    const auto offset = gfx::RecordOf<gfx::SpriteStart>(*self)->offset;
    std::uint32_t position = AddPoints(*pos, offset);
    std::uint32_t size = SpriteSize(self);
    const std::int32_t height = PointY(size);
    std::int32_t visible;
    std::int32_t hidden;
    if (fraction != 0 && fraction != kWholeSprite) {
        // The signed 32-bit product's low bits, logically shifted (0x5fae0d).
        const std::uint32_t scaled = (static_cast<std::uint32_t>(height + kDissolveRows) * fraction) >> 16;
        const std::uint32_t kept = static_cast<std::uint32_t>(height) < scaled ? static_cast<std::uint32_t>(height) : scaled;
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
        blitter = x + width < clip->right ? S3RE_CALL(0x005fb4f0, BlitRle16_ClipLeft)
                                          : S3RE_CALL(0x005fb850, BlitRle16_ClipBoth);
    } else if (x + width >= clip->right) {
        blitter = S3RE_CALL(0x005fbdf0, BlitRle16_ClipRight);
    } else {
        blitter = (brightness & ~7u) == kFullBrightness ? S3RE_CALL(0x005fc350, BlitRle16_FullBright) : S3RE_CALL(0x005fc160, BlitRle16_Shaded);
    }
    const ClipRect clipCopy = *clip;
    const std::uint8_t* const rle = self->SpriteRleData16();
    blitter(visible, hidden, *desc, position, size, rle, clipCopy);
}

using DrawGuiFn = decltype(&GfxDword_DrawGuiImage);
S3RE_HOOK(0x005f64c0, GfxDword_DrawGuiImage, DrawGuiFn, Original_GfxDword_DrawGuiImage, GfxDword_DrawGuiImage);

// Purpose: draws a GUI image (menus, buttons, panels) at a position and
// brightness, clipped.
void __fastcall GfxDword_DrawGuiImage(s3re::game::gfx::GfxDword* self, void* /*edx*/, const SurfaceDesc* desc, s3re::game::gfx::Point16 pos,
                                      ClipRect clip, std::uint32_t brightness) {
    MakePoint(0, 0);
    gfx::Point16 offset;
    self->PointAt4(&offset);  // (a GUI image has its offset there)
    const std::uint32_t position = AddPoints(pos, offset);
    S3RE_CALL(kSelectBrightnessSpans, SelectBrightnessSpans)(brightness);
    const std::int32_t x = PointX(position);
    const std::int32_t y = PointY(position);
    if (x >= clip.right || x + PointX(GuiSize(self)) < clip.left || y >= clip.bottom ||
        y + PointY(GuiSize(self)) < clip.top) {
        return;
    }
    Blit16Fn blitter;
    const std::int32_t width = PointX(GuiSize(self));
    if (x < clip.left) {
        blitter = x + width < clip.right ? S3RE_CALL(0x005fb4f0, BlitRle16_ClipLeft) : S3RE_CALL(0x005fb850, BlitRle16_ClipBoth);
    } else if (x + width >= clip.right) {
        blitter = S3RE_CALL(0x005fbdf0, BlitRle16_ClipRight);
    } else {
        blitter = (brightness & ~7u) == kFullBrightness ? S3RE_CALL(0x005fc350, BlitRle16_FullBright) : S3RE_CALL(0x005fc160, BlitRle16_Shaded);
    }
    const ClipRect clipCopy = clip;
    const std::uint8_t* const rle = self->GuiRleData();
    const std::int32_t visible = PointY(GuiSize(self)) + kDissolveRows;
    const std::uint32_t size = GuiSize(self);
    blitter(visible, 0, *desc, position, size, rle, clipCopy);
}

using DrawColorFn = decltype(&GfxDword_DrawColorIndexed);
S3RE_HOOK(0x005fc5f0, GfxDword_DrawColorIndexed, DrawColorFn, Original_GfxDword_DrawColorIndexed,
          GfxDword_DrawColorIndexed);

// Purpose: draws the player-colour layer of a sprite (8-bit indexes into a
// palette of the player's colours).
void __fastcall GfxDword_DrawColorIndexed(s3re::game::gfx::GfxDword* self, void* /*edx*/, const SurfaceDesc* desc,
                                          const s3re::game::gfx::Point16* pos, const ClipRect* clip, const std::uint16_t* palette) {
    MakePoint(0, 0);
    const auto offset = gfx::RecordOf<gfx::SpriteStart>(*self)->offset;
    std::uint32_t position = AddPoints(*pos, offset);
    const std::int32_t x = PointX(position);
    const std::int32_t y = PointY(position);
    if (x >= clip->right || PointX(SpriteSize(self)) + x < clip->left || y >= clip->bottom ||
        PointY(SpriteSize(self)) + y < clip->top) {
        return;
    }
    ColorBlitFn blitter;
    if (x < clip->left) {
        blitter = S3RE_CALL(0x005fcb30, BlitColorIndexed_ClipLeft);
    } else if (PointX(SpriteSize(self)) + x >= clip->right) {
        blitter = S3RE_CALL(0x005fc9a0, BlitColorIndexed_ClipRight);
    } else {
        blitter = S3RE_CALL(0x005fc860, BlitColorIndexed_Unclipped);
    }
    const ClipRect clipCopy = *clip;
    const std::uint8_t* const rle = self->SpriteRleData();
    const std::uint32_t size = SpriteSize(self);
    blitter(rle, palette, *desc, position, size, clipCopy);
}

using DrawShadowFn = decltype(&GfxDword_DrawShadow);
S3RE_HOOK(0x005fcdc0, GfxDword_DrawShadow, DrawShadowFn, Original_GfxDword_DrawShadow, GfxDword_DrawShadow);

// Purpose: draws a sprite's shadow (darkens what is below it), clipped,
// optionally only its bottom part (construction).
void __fastcall GfxDword_DrawShadow(s3re::game::gfx::GfxDword* self, void* /*edx*/, const SurfaceDesc* desc, const s3re::game::gfx::Point16* pos,
                                    const ClipRect* clip, std::int32_t shift, std::uint32_t fraction) {
    MakePoint(0, 0);
    MakePoint(0, 0);
    MakePoint(0, 0);
    const auto offset = gfx::RecordOf<gfx::SpriteStart>(*self)->offset;
    std::uint32_t position = AddPoints(*pos, offset);
    std::uint32_t size = SpriteSize(self);
    std::int32_t hidden = 0;
    if (fraction != kWholeSprite && fraction != 0) {
        const std::uint32_t kept = (static_cast<std::uint32_t>(static_cast<std::int32_t>(PointY(size))) * fraction) >> 16;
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
        blitter = S3RE_CALL(0x005fd570, BlitShadow_ClipLeft);
    } else if (x + width >= clip->right) {
        blitter = S3RE_CALL(0x005fd310, BlitShadow_ClipRight);
    } else {
        blitter = S3RE_CALL(0x005fd120, BlitShadow_Unclipped);
    }
    const ClipRect clipCopy = *clip;
    const std::uint8_t* const rle = self->SpriteRleData();
    blitter(hidden, rle, *desc, position, size, clipCopy, origin);
}

// ---------------------------------------------------------------------------
// Colour-indexed blitters
// ---------------------------------------------------------------------------

namespace {

enum class Clip { None, Left, Right };

void BlitColorIndexed(const std::uint8_t* rle, const std::uint16_t* palette, const SurfaceDesc& desc, std::uint32_t pos,
                      std::uint32_t size, const ClipRect& clip, Clip side) {
    std::uint16_t* dstRow = SpriteRowStart(desc, pos);
    std::int32_t skipTop;
    std::int32_t rows;
    S3RE_CALL(kColorIndexedVerticalClip, ColorIndexedVerticalClip)(&skipTop, &rows, pos, size, clip.left, clip.top, clip.right,
                                                        clip.bottom);
    S3RE_CALL(kColorIndexedSkipRows, ColorIndexedSkipRows)(&desc, skipTop, &rle, &dstRow);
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

void __fastcall BlitColorIndexed_Unclipped(const std::uint8_t* rle, const std::uint16_t* palette, SurfaceDesc desc,
                                           std::uint32_t pos, std::uint32_t size, ClipRect clip);
void __fastcall BlitColorIndexed_ClipRight(const std::uint8_t* rle, const std::uint16_t* palette, SurfaceDesc desc,
                                           std::uint32_t pos, std::uint32_t size, ClipRect clip);
void __fastcall BlitColorIndexed_ClipLeft(const std::uint8_t* rle, const std::uint16_t* palette, SurfaceDesc desc,
                                          std::uint32_t pos, std::uint32_t size, ClipRect clip);

S3RE_HOOK(0x005fc860, BlitColorIndexed_Unclipped, decltype(&BlitColorIndexed_Unclipped), Original_BlitColorIndexed_Unclipped,
          BlitColorIndexed_Unclipped);

// Purpose: draws a player-colour layer that lies inside the clip's columns.
void __fastcall BlitColorIndexed_Unclipped(const std::uint8_t* rle, const std::uint16_t* palette, SurfaceDesc desc,
                                           std::uint32_t pos, std::uint32_t size, ClipRect clip) {
    BlitColorIndexed(rle, palette, desc, pos, size, clip, Clip::None);
}

S3RE_HOOK(0x005fc9a0, BlitColorIndexed_ClipRight, decltype(&BlitColorIndexed_ClipRight), Original_BlitColorIndexed_ClipRight,
          BlitColorIndexed_ClipRight);

// Purpose: draws a player-colour layer cut off by the clip's right edge.
void __fastcall BlitColorIndexed_ClipRight(const std::uint8_t* rle, const std::uint16_t* palette, SurfaceDesc desc,
                                           std::uint32_t pos, std::uint32_t size, ClipRect clip) {
    BlitColorIndexed(rle, palette, desc, pos, size, clip, Clip::Right);
}

S3RE_HOOK(0x005fcb30, BlitColorIndexed_ClipLeft, decltype(&BlitColorIndexed_ClipLeft), Original_BlitColorIndexed_ClipLeft,
          BlitColorIndexed_ClipLeft);

// Purpose: draws a player-colour layer cut off by the clip's left edge.
void __fastcall BlitColorIndexed_ClipLeft(const std::uint8_t* rle, const std::uint16_t* palette, SurfaceDesc desc,
                                          std::uint32_t pos, std::uint32_t size, ClipRect clip) {
    BlitColorIndexed(rle, palette, desc, pos, size, clip, Clip::Left);
}

// ---------------------------------------------------------------------------
// Shadow blitters
// ---------------------------------------------------------------------------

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

void BlitShadow(std::int32_t hidden, const std::uint8_t* rle, const SurfaceDesc& desc, std::uint32_t pos, std::uint32_t size,
                const ClipRect& clip, std::uint32_t origin, Clip side) {
    std::uint16_t* dstRow = SpriteRowStart(desc, pos);
    std::int32_t skipTop;
    std::int32_t rows;
    S3RE_CALL(kShadowVerticalClip, ShadowVerticalClip)(&skipTop, &rows, pos, size, clip.left, clip.top, clip.right,
                                                  clip.bottom);
    S3RE_CALL(kShadowSkipRows, ShadowSkipRows)(&desc, skipTop, hidden, &rle, &dstRow);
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

void __fastcall BlitShadow_Unclipped(std::int32_t hidden, const std::uint8_t* rle, SurfaceDesc desc, std::uint32_t pos,
                                     std::uint32_t size, ClipRect clip, std::uint32_t origin);
void __fastcall BlitShadow_ClipRight(std::int32_t hidden, const std::uint8_t* rle, SurfaceDesc desc, std::uint32_t pos,
                                     std::uint32_t size, ClipRect clip, std::uint32_t origin);
void __fastcall BlitShadow_ClipLeft(std::int32_t hidden, const std::uint8_t* rle, SurfaceDesc desc, std::uint32_t pos,
                                    std::uint32_t size, ClipRect clip, std::uint32_t origin);

S3RE_HOOK(0x005fd120, BlitShadow_Unclipped, decltype(&BlitShadow_Unclipped), Original_BlitShadow_Unclipped, BlitShadow_Unclipped);

// Purpose: draws a shadow that lies inside the clip's columns.
void __fastcall BlitShadow_Unclipped(std::int32_t hidden, const std::uint8_t* rle, SurfaceDesc desc, std::uint32_t pos,
                                     std::uint32_t size, ClipRect clip, std::uint32_t origin) {
    BlitShadow(hidden, rle, desc, pos, size, clip, origin, Clip::None);
}

S3RE_HOOK(0x005fd310, BlitShadow_ClipRight, decltype(&BlitShadow_ClipRight), Original_BlitShadow_ClipRight, BlitShadow_ClipRight);

// Purpose: draws a shadow cut off by the clip's right edge.
void __fastcall BlitShadow_ClipRight(std::int32_t hidden, const std::uint8_t* rle, SurfaceDesc desc, std::uint32_t pos,
                                     std::uint32_t size, ClipRect clip, std::uint32_t origin) {
    BlitShadow(hidden, rle, desc, pos, size, clip, origin, Clip::Right);
}

S3RE_HOOK(0x005fd570, BlitShadow_ClipLeft, decltype(&BlitShadow_ClipLeft), Original_BlitShadow_ClipLeft, BlitShadow_ClipLeft);

// Purpose: draws a shadow cut off by the clip's left edge.
void __fastcall BlitShadow_ClipLeft(std::int32_t hidden, const std::uint8_t* rle, SurfaceDesc desc, std::uint32_t pos,
                                    std::uint32_t size, ClipRect clip, std::uint32_t origin) {
    BlitShadow(hidden, rle, desc, pos, size, clip, origin, Clip::Left);
}

}  // namespace s3re::game
