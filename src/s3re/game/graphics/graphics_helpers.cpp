// Small helpers of the drawing code: pixel colours, animation lengths, texts, single pixels.

#include "game/graphics/graphics_helpers.h"
#include "game/graphics/draw_data_layout.h"
#include "game/graphics/drawer_layout.h"
#include "game/graphics/gfx_records.h"
#include "game/graphics/gfx_layout.h"
#include "game/file_view.h"
#include "game/globals.h"
#include "game/raw.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace s3re::game {

namespace {

using gfx::CGraphicsData;

}  // namespace

std::uint32_t Render_PackColour(std::uint32_t c1, std::uint32_t c2, std::uint32_t c3);

S3RE_FUNCTION(0x004c7b00, Render_PackColour);

// Probably converts a colour (three channels, 0..255) into a pixel value for the current screen mode, e.g. for the
// minimap or overlays.
std::uint32_t Render_PackColour(std::uint32_t c1, std::uint32_t c2, std::uint32_t c3) {
    const std::uint32_t part3 = ((c3 * g_pixelFormat->scale[0]) >> 8) << (g_pixelFormat->shift[0] & 31);
    const std::uint32_t part2 = ((c2 * g_pixelFormat->scale[1]) >> 8) << (g_pixelFormat->shift[1] & 31);
    const std::uint32_t part1 = ((c1 * g_pixelFormat->scale[2]) >> 8) << (g_pixelFormat->shift[2] & 31);
    return part3 + part2 + part1;
}

S3RE_METHOD(0x005fad20, gfx::CGraphicsData::SequenceFrameCount);

// The number of frames of an animation (group and index) in the loaded graphics, e.g. how long a settler's animation
// runs.
std::uint16_t gfx::CGraphicsData::SequenceFrameCount(std::uint32_t id) {
    const std::uint32_t group = id >> 16;
    const std::uint32_t index = id & 0xffff;
    const CGraphicsData* const gfx = this;
    const std::uint8_t* const view = gfx->views[group];
    const std::uint32_t entry = gfx->sequenceTables[group]->sequences[index];
    return *AtFileOffset<std::uint16_t>(view, entry);
}

S3RE_METHOD(0x005fc540, gfx::GfxDword::Construct);

// Constructor of a one-field graphics record (probably a handle or pointer wrapper).
s3re::game::gfx::GfxDword* gfx::GfxDword::Construct(const std::uint8_t* value) {
    image = value;
    return this;
}

S3RE_METHOD(0x005fdab0, gfx::Point16::Construct);

// Constructor of a pair of 16-bit values (probably a point or size on the screen).
s3re::game::gfx::Point16* gfx::Point16::Construct(std::uint32_t x, std::uint32_t y) {
    this->x = static_cast<std::uint16_t>(x);
    this->y = static_cast<std::uint16_t>(y);
    return this;
}

std::uint32_t Render_PutPixel16(CDrawer* self, std::uint32_t x, std::uint32_t y, std::uint32_t colour);
std::uint32_t Render_Entry204(CDrawer* self, std::uint32_t i);

// CGraphicsData::TextAddress's `variant` -1: the current language.
constexpr std::uint32_t kCurrentLanguage = 0xffffffffu;

S3RE_METHOD(0x005faaa0, gfx::CGraphicsData::TextAddress);

// The address of a game text (a C string in the loaded text groups of the GFX files), in one language or the current
// one.
const char* gfx::CGraphicsData::TextAddress(std::uint32_t id, std::uint32_t variant) {
    const std::uint32_t group = id >> 16;
    const CGraphicsData* const gfx = this;
    if (variant == kCurrentLanguage) {
        variant = gfx->language;
    }
    const gfx::TextTable* const table = gfx->textTables[group];
    const std::uint32_t index = table->textsPerLanguage * variant + (id & 0xffff);
    return AtFileOffset<char>(gfx->views[group], table->offsets[index]);
}

S3RE_FUNCTION(0x004c7ac0, Render_PutPixel16);

// Sets one pixel of a 16-bit drawing surface, relative to the current drawing origin (probably for the minimap or small
// markers).
std::uint32_t Render_PutPixel16(CDrawer* self, std::uint32_t x, std::uint32_t y, std::uint32_t colour) {
    const std::uint32_t rowPixels = static_cast<std::uint32_t>(self->surface_descriptor.pitch) >> 1;
    const std::uint32_t index = rowPixels * (y + g_drawOriginY) + g_drawOriginX + x;
    static_cast<std::uint16_t*>(self->surface_descriptor.surface)[index] = static_cast<std::uint16_t>(colour);
    return index;
}

S3RE_FUNCTION(0x004c7ab0, Render_Entry204);

// The race of player i, from the table the draw data hands to the drawer (+0x204).
std::uint32_t Render_Entry204(CDrawer* self, std::uint32_t i) {
    return static_cast<std::uint32_t>(self->race_table[i]);
}

}  // namespace s3re::game
