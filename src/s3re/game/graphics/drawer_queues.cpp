// The draw queues of the in-game drawer (CDrawer; graphics/drawer_layout.h
// explains the pools), its hit areas and two small pixel routines. All
// thiscall on the drawer unless noted; found in the unnamed object file
// 0x4d65e0..0x4d9250 between Volker\DrawBuilding.cpp and GameDataSave.cpp.
// Was the Logic_sub_4d7xxx cluster: these are drawing code, not simulation.
//
// CDrawer::QueueShadow (0x004d7c90, was Logic_sub_4d7c90): (row, x, y,
//   sprite), ret 0x10: unless the row is outside 0..249 (signed) or the
//   shadow pool is full (used == 4000 exactly), fills the row's empty last
//   record with x, y, sprite and fraction 0x10000 (all of it), links it to
//   the fresh empty record `used`, and counts it. EAX = row.
// CDrawer::QueueShadowPart (0x004d7d50, was Logic_sub_4d7d50): (row, x, y,
//   sprite, fraction), ret 0x14: the same with the given fraction.
// CDrawer::QueueSprite (0x004d7e10, was Logic_sub_4d7e10): (row, x, y,
//   sprite, param), ret 0x14: the same in the sprite pool (8000 records),
//   fraction 0x10000, no colour layer.
// CDrawer::QueueSpritePart (0x004d7f30, was Logic_sub_4d7f30): (row, x, y,
//   sprite, param, fraction), ret 0x18.
// CDrawer::QueueSpriteWithColour (0x004d8050, was Logic_sub_4d8050): (row,
//   x, y, sprite, param, colourLayer), ret 0x18: fraction 0x10000 and the
//   colour layer record returned by QueueColourLayer.
// CDrawer::QueueColourLayer (0x004d8170, was Logic_sub_4d8170): (row, x, y,
//   sprite, param), ret 0x14: the same in the colour-layer pool (4000
//   records). EAX = the record it filled (the row's empty last record, read
//   before the checks, so also when nothing is queued).
// CDrawer::AddHitArea (0x004d8240, was Logic_sub_4d8240): (kind, x, y,
//   value1, value2), ret 0x14, ECX not used: appends a hit area to the half
//   of g_hitAreas being drawn (entry 2 * count + 1 - g_hitAreaReadHalf),
//   unless 10000 are there (exactly). EAX not used.
// CDrawer::DrawStatisticsBar (0x004d7bd0, was Logic_sub_4d7bd0): (column,
//   row, length), ret 0xc: fills `length` cells of g_uiCellSize x 2 *
//   g_uiCellSize pixels, left to right from cell (column, row) of the
//   statistics screen (offset by g_drawOriginX/Y), on the surface +0xa4 in
//   cyan (PackColour(0, 200, 200)). The half pitch is an unsigned shift.
//   EAX = the colour.
// CDrawer::DrawGlyphRow (0x004d6950, was Logic_sub_4d6950): (column, row,
//   bits), ret 0xc: one 8-pixel row of a bitmap font glyph (bit 0x80 = the
//   leftmost pixel) at pixel (column * 8, row) of the surface +0xec in light
//   grey (PackColour(230, 230, 230)), with a black shadow pixel one down and
//   one right, except on the last screen row (g_displayHeight - 1). The half
//   pitch is a signed division. Called by the debug text routine 0x4d6740.

#include "game/call.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
std::uint32_t __stdcall Render_PackColour(std::uint32_t c1, std::uint32_t c2, std::uint32_t c3);  // graphics/graphics_helpers.cpp

namespace {

constexpr std::uint32_t kFullFraction = 0x10000;  // 16.16: draw all of the image
constexpr std::int32_t kHitAreasPerHalf = 10000;
constexpr std::uint32_t kGlyphWidth = 8;

constexpr std::uintptr_t kPackColour = 0x004c7b00;  // Render::PackColour, stdcall (c1, c2, c3)

std::uint32_t PackColour(std::uint32_t c1, std::uint32_t c2, std::uint32_t c3) {
    return S3RE_CALL(kPackColour, Render_PackColour)(c1, c2, c3);
}

bool IsDrawRow(std::int32_t row) {
    return row >= 0 && row < static_cast<std::int32_t>(kDrawRows);
}

// The row's empty last record gets filled by `fill` (in the original's field
// order) and links to a fresh empty record. The caller checked the row and
// the pool.
template <typename Queue, typename Fill>
void Append(Queue& queue, std::int32_t row, Fill fill) {
    fill(queue.records[queue.tails[row]]);
    queue.records[queue.tails[row]].next = queue.used;
    queue.tails[row] = queue.used;
    queue.used = queue.used + 1;
    queue.counts[row] = queue.counts[row] + 1;
}

template <typename Queue>
bool HasRoom(const Queue& queue, std::uint32_t capacity) {
    return queue.used != capacity;  // (only exactly full counts, as in the original)
}

}  // namespace

using HitAreaFn = std::uint32_t(__stdcall*)(std::uint32_t kind, std::uint32_t x, std::uint32_t y,
                                            std::uint32_t value1, std::uint32_t value2);
using DrawerPixelsFn = std::uint32_t(__fastcall*)(CDrawer* self, void* edx, std::uint32_t a1, std::uint32_t a2,
                                                  std::uint32_t a3);

// Purpose: Queues the shadow of an object for drawing in its screen row
// (drawn before the objects themselves).
void __fastcall CDrawer_QueueShadow(CDrawer* self, void*, std::int32_t row, std::uint32_t x,
                                             std::uint32_t y, gfx::GfxDword sprite) {
    auto& queue = self->shadows;
    if (IsDrawRow(row) && HasRoom(queue, 4000)) {
        Append(queue, row, [&](ShadowRecord& r) {
            r.x = static_cast<std::int32_t>(x);
            r.y = static_cast<std::int32_t>(y);
            r.sprite = sprite;
            r.fraction = kFullFraction;
        });
    }
}

// Purpose: Queues a partly visible shadow (e.g. of a building under
// construction).
void __fastcall CDrawer_QueueShadowPart(CDrawer* self, void*, std::int32_t row, std::uint32_t x,
                                                 std::uint32_t y, gfx::GfxDword sprite, std::uint32_t fraction) {
    auto& queue = self->shadows;
    if (IsDrawRow(row) && HasRoom(queue, 4000)) {
        Append(queue, row, [&](ShadowRecord& r) {
            r.x = static_cast<std::int32_t>(x);
            r.y = static_cast<std::int32_t>(y);
            r.sprite = sprite;
            r.fraction = fraction;
        });
    }
}

namespace {

std::uint32_t QueueSpriteRecord(CDrawer* self, std::int32_t row, std::uint32_t x, std::uint32_t y,
                                gfx::GfxDword sprite, std::uint32_t param, std::uint32_t fraction,
                                std::uint32_t colourLayer) {
    auto& queue = self->sprites;
    if (IsDrawRow(row) && HasRoom(queue, 8000)) {
        Append(queue, row, [&](SpriteRecord& r) {
            r.x = static_cast<std::int32_t>(x);
            r.y = static_cast<std::int32_t>(y);
            r.param = param;
            r.sprite = sprite;
            r.fraction = fraction;
            r.colour_layer = colourLayer;
        });
    }
    return static_cast<std::uint32_t>(row);
}

}  // namespace

// Purpose: Queues an object's image (a settler, building, tree, ...) for
// drawing in its screen row.
void __fastcall CDrawer_QueueSprite(CDrawer* self, void*, std::int32_t row, std::uint32_t x,
                                             std::uint32_t y, gfx::GfxDword sprite, std::uint32_t param) {
    QueueSpriteRecord(self, row, x, y, sprite, param, kFullFraction, 0);
}

// Purpose: Queues a partly visible image (probably a building growing out of
// its construction site).
void __fastcall CDrawer_QueueSpritePart(CDrawer* self, void*, std::int32_t row, std::uint32_t x,
                                                 std::uint32_t y, gfx::GfxDword sprite, std::uint32_t param,
                                                 std::uint32_t fraction) {
    QueueSpriteRecord(self, row, x, y, sprite, param, fraction, 0);
}

// Purpose: Queues an image together with its player-colour layer (queued
// before with QueueColourLayer), drawn right after it.
void __fastcall CDrawer_QueueSpriteWithColour(CDrawer* self, void*, std::int32_t row, std::uint32_t x,
                                                       std::uint32_t y, gfx::GfxDword sprite, std::uint32_t param,
                                                       std::uint32_t colourLayer) {
    QueueSpriteRecord(self, row, x, y, sprite, param, kFullFraction, colourLayer);
}

// Purpose: Queues the player-colour layer of an image and returns its record,
// which the image's queue entry then refers to.
std::uint32_t __fastcall CDrawer_QueueColourLayer(CDrawer* self, void*, std::int32_t row, std::uint32_t x,
                                                  std::uint32_t y, gfx::GfxDword sprite, const std::uint16_t* palette) {
    auto& queue = self->colour_layers;
    // (Read before the row check, as in the original.)
    const std::uint32_t record = queue.tails[row];
    if (IsDrawRow(row) && HasRoom(queue, 4000)) {
        Append(queue, row, [&](ColourRecord& r) {
            r.x = static_cast<std::int32_t>(x);
            r.y = static_cast<std::int32_t>(y);
            r.palette = palette;
            r.sprite = sprite;
        });
    }
    return record;
}

// Purpose: Remembers where an object was drawn so that a click on the screen
// can be matched to it (CGameData::PickHitArea).
std::uint32_t __stdcall CDrawer_AddHitArea(std::uint32_t kind, std::uint32_t x, std::uint32_t y,
                                           std::uint32_t value1, std::uint32_t value2) {
    const std::int32_t count = g_hitAreaDrawCount;
    if (count == kHitAreasPerHalf) {
        return 0;
    }
    // Entry 2 * count + (1 - half): the half the UI doesn't read (32-bit
    // index arithmetic, the half isn't checked).
    const std::uint32_t entry = static_cast<std::uint32_t>(count) * 2u - static_cast<std::uint32_t>(g_hitAreaReadHalf.get()) + 1u;
    HitArea& area = g_hitAreas.get()[entry];
    area.kind = static_cast<std::uint16_t>(kind);
    area.x = static_cast<std::int16_t>(x);
    area.y = static_cast<std::int16_t>(y);
    area.value1 = static_cast<std::uint16_t>(value1);
    area.value2 = static_cast<std::uint16_t>(value2);
    g_hitAreaDrawCount = count + 1;
    return 0;
}

// Purpose: Draws one bar of the statistics screen (probably a player's
// value), `length` cells long.
void __fastcall CDrawer_DrawStatisticsBar(CDrawer* self, void*, std::uint32_t column, std::uint32_t row,
                                                   std::uint32_t length) {
    CDrawer* drawer = self;
    const std::uint32_t cell = static_cast<std::uint32_t>(g_uiCellSize.get());
    const std::uint32_t halfPitch = static_cast<std::uint32_t>(drawer->surface_descriptor.pitch) >> 1;  // in pixels
    const std::uint32_t first = cell * column + g_drawOriginX + (cell * row + g_drawOriginY) * halfPitch;
    std::uint16_t* pixel = static_cast<std::uint16_t*>(drawer->surface_descriptor.surface) + first;
    const std::uint32_t colour = PackColour(0, 200, 200);
    // `length` times a block of g_uiCellSize columns (re-read like the
    // original; the columns of all blocks follow each other).
    for (std::uint32_t block = 0; block < length; ++block) {
        for (std::uint32_t c = 0; c < static_cast<std::uint32_t>(g_uiCellSize.get()); ++c) {
            std::uint16_t* p = pixel;
            for (std::uint32_t r = 0; r < 2 * static_cast<std::uint32_t>(g_uiCellSize.get()); ++r) {
                *p = static_cast<std::uint16_t>(colour);
                p += halfPitch;
            }
            ++pixel;
        }
    }
}

// Purpose: Draws one pixel row of a character of the debug text font, with a
// shadow.
void __fastcall CDrawer_DrawGlyphRow(CDrawer* self, void*, std::uint32_t column, std::uint32_t row,
                                              std::uint32_t bits) {
    CDrawer* drawer = self;
    const auto colour = static_cast<std::uint16_t>(PackColour(230, 230, 230));
    const bool lastRow = row == static_cast<std::uint32_t>(g_displayHeight.get()) - 1u;
    std::uint32_t mask = 0x80;
    for (std::uint32_t bit = 0; bit < kGlyphWidth; ++bit, mask >>= 1) {
        if ((bits & mask) == 0) {
            continue;
        }
        // (The pitch is re-read for every pixel, as in the original.)
        const auto halfPitch = static_cast<std::uint32_t>(drawer->surface_descriptor.pitch / 2);
        drawer->pixels_ec[halfPitch * row + column * kGlyphWidth + bit] = colour;
        if (!lastRow) {
            const auto halfPitchBelow = static_cast<std::uint32_t>(drawer->surface_descriptor.pitch / 2);
            drawer->pixels_ec[halfPitchBelow * (row + 1) + column * kGlyphWidth + bit + 1] = 0;
        }
    }
}

S3RE_HOOK(0x004d7c90, CDrawer_QueueShadow, decltype(&CDrawer_QueueShadow), Original_CDrawer_QueueShadow, CDrawer_QueueShadow);
S3RE_HOOK(0x004d7d50, CDrawer_QueueShadowPart, decltype(&CDrawer_QueueShadowPart), Original_CDrawer_QueueShadowPart, CDrawer_QueueShadowPart);
S3RE_HOOK(0x004d7e10, CDrawer_QueueSprite, decltype(&CDrawer_QueueSprite), Original_CDrawer_QueueSprite, CDrawer_QueueSprite);
S3RE_HOOK(0x004d7f30, CDrawer_QueueSpritePart, decltype(&CDrawer_QueueSpritePart), Original_CDrawer_QueueSpritePart, CDrawer_QueueSpritePart);
S3RE_HOOK(0x004d8050, CDrawer_QueueSpriteWithColour, decltype(&CDrawer_QueueSpriteWithColour), Original_CDrawer_QueueSpriteWithColour,
          CDrawer_QueueSpriteWithColour);
using Queue5Fn = decltype(&CDrawer_QueueColourLayer);
S3RE_HOOK(0x004d8170, CDrawer_QueueColourLayer, Queue5Fn, Original_CDrawer_QueueColourLayer,
          CDrawer_QueueColourLayer);
S3RE_HOOK(0x004d8240, CDrawer_AddHitArea,decltype(&CDrawer_AddHitArea), Original_CDrawer_AddHitArea, CDrawer_AddHitArea);
S3RE_HOOK(0x004d7bd0, CDrawer_DrawStatisticsBar, decltype(&CDrawer_DrawStatisticsBar), Original_CDrawer_DrawStatisticsBar,
          CDrawer_DrawStatisticsBar);
S3RE_HOOK(0x004d6950, CDrawer_DrawGlyphRow, decltype(&CDrawer_DrawGlyphRow), Original_CDrawer_DrawGlyphRow, CDrawer_DrawGlyphRow);

}  // namespace s3re::game
