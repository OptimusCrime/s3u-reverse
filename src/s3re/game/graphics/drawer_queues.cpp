// The draw queues of the in-game drawer (drawer_layout.h explains the pools), its hit areas and two small pixel
// routines.

#include "game/graphics/drawer_queues.h"
#include "game/graphics/graphics_helpers.h"
#include "game/globals.h"
#include "game/graphics/drawer_layout.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace s3re::game {

namespace {

constexpr int kFullFraction = 0x10000;  // 16.16: draw all of the image
constexpr int kHitAreasPerHalf = 10000;
constexpr int kGlyphWidth = 8;

bool IsDrawRow(int row) { return row >= 0 && row < static_cast<int>(kDrawRows); }

// The row's empty last record gets filled by `fill` and links to a fresh empty record. The caller checked the row
// and the pool.
template <typename Queue, typename Fill>
void Append(Queue& queue, int row, Fill fill) {
    fill(queue.records[queue.tails[row]]);
    queue.records[queue.tails[row]].next = queue.used;
    queue.tails[row] = queue.used;
    queue.used = queue.used + 1;
    queue.counts[row] = queue.counts[row] + 1;
}

template <typename Queue>
bool HasRoom(const Queue& queue, int capacity) {
    return queue.used != capacity;  // (only exactly full counts, as in the original)
}

}  // namespace

// Queues the shadow of an object for drawing in its screen row (drawn before the objects themselves).
void CDrawer::QueueShadow(int row, int x, int y, gfx::GfxDword sprite) {
    auto& queue = shadows;
    if (IsDrawRow(row) && HasRoom(queue, 4000)) {
        Append(queue, row, [&](ShadowRecord& r) {
            r.x = static_cast<int>(x);
            r.y = static_cast<int>(y);
            r.sprite = sprite;
            r.fraction = kFullFraction;
        });
    }
}

// Queues a partly visible shadow (e.g. of a building under construction).
void CDrawer::QueueShadowPart(int row, int x, int y, gfx::GfxDword sprite, int fraction) {
    auto& queue = shadows;
    if (IsDrawRow(row) && HasRoom(queue, 4000)) {
        Append(queue, row, [&](ShadowRecord& r) {
            r.x = static_cast<int>(x);
            r.y = static_cast<int>(y);
            r.sprite = sprite;
            r.fraction = fraction;
        });
    }
}

namespace {

void QueueSpriteRecord(CDrawer* self, int row, int x, int y, gfx::GfxDword sprite, int param, int fraction,
                       int colourLayer) {
    auto& queue = self->sprites;
    if (IsDrawRow(row) && HasRoom(queue, 8000)) {
        Append(queue, row, [&](SpriteRecord& r) {
            r.x = static_cast<int>(x);
            r.y = static_cast<int>(y);
            r.param = param;
            r.sprite = sprite;
            r.fraction = fraction;
            r.colour_layer = colourLayer;
        });
    }
}

}  // namespace

// Queues an object's image (a settler, building, tree, ...) for drawing in its screen row.
void CDrawer::QueueSprite(int row, int x, int y, gfx::GfxDword sprite, int param) {
    QueueSpriteRecord(this, row, x, y, sprite, param, kFullFraction, 0);
}

// Queues a partly visible image (probably a building growing out of its construction site).
void CDrawer::QueueSpritePart(int row, int x, int y, gfx::GfxDword sprite, int param, int fraction) {
    QueueSpriteRecord(this, row, x, y, sprite, param, fraction, 0);
}

// Queues an image together with its player-colour layer (queued before with QueueColourLayer), drawn right after it.
void CDrawer::QueueSpriteWithColour(int row, int x, int y, gfx::GfxDword sprite, int param, int colourLayer) {
    QueueSpriteRecord(this, row, x, y, sprite, param, kFullFraction, colourLayer);
}

// Queues the player-colour layer of an image and returns its record, which the image's queue entry then refers to.
int CDrawer::QueueColourLayer(int row, int x, int y, gfx::GfxDword sprite, const std::uint16_t* palette) {
    auto& queue = colour_layers;
    const int record = queue.tails[row];
    if (IsDrawRow(row) && HasRoom(queue, 4000)) {
        Append(queue, row, [&](ColourRecord& r) {
            r.x = static_cast<int>(x);
            r.y = static_cast<int>(y);
            r.palette = palette;
            r.sprite = sprite;
        });
    }
    return record;
}

// Remembers where an object was drawn so that a click on the screen can be matched to it (CGameData::PickHitArea).
void AddHitArea(int kind, int x, int y, int value1, int value2) {
    const int count = g_hitAreaDrawCount;
    if (count == kHitAreasPerHalf) {
        return;
    }
    // Entry 2 * count + (1 - half): the half the UI doesn't read (the half isn't checked).
    const int entry = 2 * count + 1 - g_hitAreaReadHalf;
    HitArea& area = g_hitAreas.get()[entry];
    area.kind = static_cast<std::uint16_t>(kind);
    area.x = static_cast<std::int16_t>(x);
    area.y = static_cast<std::int16_t>(y);
    area.value1 = static_cast<std::uint16_t>(value1);
    area.value2 = static_cast<std::uint16_t>(value2);
    g_hitAreaDrawCount = count + 1;
}

// Draws one bar of the statistics screen (probably a player's value), `length` cells long.
void CDrawer::DrawStatisticsBar(int column, int row, int length) {
    const auto cell = static_cast<int>(g_uiCellSize.get());
    const int halfPitch = surface_descriptor.pitch / 2;  // in pixels
    std::uint16_t* const first = static_cast<std::uint16_t*>(surface_descriptor.surface) + cell * column +
                                 g_drawOriginX + (cell * row + g_drawOriginY) * halfPitch;
    const auto colour = static_cast<std::uint16_t>(Render_PackColour(0, 200, 200));
    for (int x = 0; x < length * cell; ++x) {
        for (int y = 0; y < 2 * cell; ++y) {
            first[x + y * halfPitch] = colour;
        }
    }
}

// Draws one pixel row of a character of the debug text font, with a shadow.
void CDrawer::DrawGlyphRow(int column, int row, std::uint32_t bits) {
    const auto colour = static_cast<std::uint16_t>(Render_PackColour(230, 230, 230));
    const auto halfPitch = static_cast<int>(surface_descriptor.pitch / 2);  // in pixels
    const bool lastRow = row == g_displayHeight - 1;
    std::uint32_t mask = 0x80;
    for (int bit = 0; bit < kGlyphWidth; ++bit, mask >>= 1) {
        if ((bits & mask) == 0) {
            continue;
        }
        pixels_ec[halfPitch * row + column * kGlyphWidth + bit] = colour;
        if (!lastRow) {
            pixels_ec[halfPitch * (row + 1) + column * kGlyphWidth + bit + 1] = 0;
        }
    }
}

S3RE_METHOD(0x004d7c90, CDrawer::QueueShadow);
S3RE_METHOD(0x004d7d50, CDrawer::QueueShadowPart);
S3RE_METHOD(0x004d7e10, CDrawer::QueueSprite);
S3RE_METHOD(0x004d7f30, CDrawer::QueueSpritePart);
S3RE_METHOD(0x004d8050, CDrawer::QueueSpriteWithColour);
S3RE_METHOD(0x004d8170, CDrawer::QueueColourLayer);
S3RE_FUNCTION(0x004d8240, AddHitArea);
S3RE_METHOD(0x004d7bd0, CDrawer::DrawStatisticsBar);
S3RE_METHOD(0x004d6950, CDrawer::DrawGlyphRow);

}  // namespace s3re::game
