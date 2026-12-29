// Small helpers of the graphics side (Dirk\graphicsdata.cpp and its
// neighbour, Volker\DrawBuilding.cpp) and a record constructor of
// Volker\LogicInit.cpp.
//
// Render_PackColour (0x004c7b00): (c1, c2, c3) stdcall, ret 0xc. Converts a
// colour into the screen's pixel format with per-channel scale factors and
// shifts set up for the display mode (globals 0x7dfba0..0x7dfbb4):
//   ((c1 * [0x7dfbb4]) >> 8 << [0x7dfba8]) + ((c2 * [0x7dfbb0]) >> 8 <<
//   [0x7dfba4]) + ((c3 * [0x7dfbac]) >> 8 << [0x7dfba0])
// (32-bit products, logical shifts, shift counts mod 32).
//
// CGraphicsData::SequenceFrameCount (0x005fad20; was GfxData::SpriteWord, then
// CGraphicsData::FrameCount until session 50): (id)
// thiscall, ret 4. id = group << 16 | index; reads the pointer at
// [[this+0xb24+group*4] + 8 + index*4] and returns the word at that pointer
// + [this+0x264+group*4] (the group's mapped view). Only AX is the result;
// the upper half of EAX is the upper half of the view address, reproduced.
// Every caller uses AX as a frame count: SetSettlerAnimation and
// CAnimatedButton store count - 1 (the last frame), Render_sub_4a9960
// takes a value modulo it (a cycling animation).
//
// GfxDword::Construct (0x005fc540; was GfxData::SetDword): (value)
// thiscall: +0 = value; EAX = this. ret 4. Not a CGraphicsData method (its
// +0 is the vtable): it constructs one-dword objects, stack locals of the
// drawing code and the 0x14-byte entries of CDrawer's two 4,000-entry
// arrays (0x42c820).
// Point16_Construct (0x005fdab0): (x, y) thiscall: word +0 = x, word
// +2 = y; EAX = this. ret 8 (19 callers; a 16-bit point or size).
//
// DrawExtraSprite_Construct (0x005437b0): thiscall: nine dwords, all 0 except
// +0x10 = -1; EAX = this. ret. 100 of them are built at +0xc690c of the
// object constructed by 0x523480.

#include "game/graphics/draw_data_layout.h"
#include "game/graphics/drawer_layout.h"
#include "game/graphics/gfx_records.h"
#include "game/graphics/gfx_layout.h"
#include "game/file_view.h"
#include "game/globals.h"
#include "game/raw.h"
#include "hooks.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>

namespace s3re::game {

namespace {

using gfx::GfxDword;
using gfx::Point16;
using gfx::CGraphicsData;

}  // namespace

using SequenceFrameCountFn = std::uint16_t(__fastcall*)(gfx::CGraphicsData* self, void* edx, std::uint32_t id);

std::uint32_t __stdcall Render_PackColour(std::uint32_t c1, std::uint32_t c2, std::uint32_t c3);
std::uint16_t __fastcall CGraphicsData_SequenceFrameCount(gfx::CGraphicsData* self, void* edx, std::uint32_t id);
s3re::game::gfx::GfxDword* __fastcall GfxDword_Construct(s3re::game::gfx::GfxDword* self, void* edx, const std::uint8_t* value);
s3re::game::gfx::Point16* __fastcall Point16_Construct(s3re::game::gfx::Point16* self, void* edx, std::uint32_t x, std::uint32_t y);
DrawExtraSprite* __fastcall DrawExtraSprite_Construct(DrawExtraSprite* self, void* edx);

using PackColourFn = decltype(&Render_PackColour);
S3RE_HOOK(0x004c7b00, Render_PackColour, PackColourFn, Original_Render_PackColour, Render_PackColour);

// Purpose: Probably converts a colour (three channels, 0..255) into a pixel
// value for the current screen mode, e.g. for the minimap or overlays.
std::uint32_t __stdcall Render_PackColour(std::uint32_t c1, std::uint32_t c2, std::uint32_t c3) {
    const std::uint32_t part3 = ((c3 * g_pixelFormat->scale[0]) >> 8) << (g_pixelFormat->shift[0] & 31);
    const std::uint32_t part2 = ((c2 * g_pixelFormat->scale[1]) >> 8) << (g_pixelFormat->shift[1] & 31);
    const std::uint32_t part1 = ((c1 * g_pixelFormat->scale[2]) >> 8) << (g_pixelFormat->shift[2] & 31);
    return part3 + part2 + part1;
}

S3RE_HOOK(0x005fad20, CGraphicsData_SequenceFrameCount, decltype(&CGraphicsData_SequenceFrameCount), Original_CGraphicsData_SequenceFrameCount,
          CGraphicsData_SequenceFrameCount);

// Purpose: The number of frames of an animation (group and index) in the
// loaded graphics, e.g. how long a settler's animation runs.
std::uint16_t __fastcall CGraphicsData_SequenceFrameCount(gfx::CGraphicsData* self, void* /*edx*/, std::uint32_t id) {
    const std::uint32_t group = id >> 16;
    const std::uint32_t index = id & 0xffff;
    const CGraphicsData* const gfx = self;
    const std::uint8_t* const view = gfx->views[group];
    const std::uint32_t entry = gfx->sequenceTables[group]->sequences[index];
    // (AX: none of the six callers reads the upper half)
    return *AtFileOffset<std::uint16_t>(view, entry);
}

using SetDwordFn = decltype(&GfxDword_Construct);
S3RE_HOOK(0x005fc540, GfxDword_Construct, SetDwordFn, Original_GfxDword_Construct, GfxDword_Construct);

// Purpose: Constructor of a one-field graphics record (probably a handle or
// pointer wrapper).
s3re::game::gfx::GfxDword* __fastcall GfxDword_Construct(s3re::game::gfx::GfxDword* self, void* /*edx*/, const std::uint8_t* value) {
    self->image = value;
    return self;
}

using Point16Fn = decltype(&Point16_Construct);
S3RE_HOOK(0x005fdab0, Point16_Construct, Point16Fn, Original_Point16_Construct, Point16_Construct);

// Purpose: Constructor of a pair of 16-bit values (probably a point or size
// on the screen).
s3re::game::gfx::Point16* __fastcall Point16_Construct(s3re::game::gfx::Point16* self, void* /*edx*/, std::uint32_t x, std::uint32_t y) {
    self->x = static_cast<std::uint16_t>(x);
    self->y = static_cast<std::uint16_t>(y);
    return self;
}

using Record24Fn = decltype(&DrawExtraSprite_Construct);
S3RE_HOOK(0x005437b0, DrawExtraSprite_Construct, Record24Fn, Original_DrawExtraSprite_Construct,
          DrawExtraSprite_Construct);

// Purpose: Empties a draw record of a map effect (no animation), as the
// draw data's hundred extra sprites start.
DrawExtraSprite* __fastcall DrawExtraSprite_Construct(DrawExtraSprite* self, void* /*edx*/) {
    self->x = 0;
    self->y = 0;
    self->column = 0;
    self->row = 0;
    self->animation = 0xffffffffu;
    self->frame = 0;
    self->colour = 0;
    self->param = 0;
    self->sound = 0;
    return self;
}

// Batch 25.
//
// CGraphicsData::TextAddress (0x005faaa0; was GfxData::FrameOffset, then
//   CGraphicsData::VariantFrameAddress until session 50): (id, language)
//   thiscall, ret 8. id = group << 16 | text; the "variants" are the 8
//   languages and the "frames" C strings (re/graphics_formats.md); -1
//   means the current language (+0xc40). table = [this+0x37c+group*4]; returns the dword at table +
//   0xc + (word table+8 * variant + frame) * 4 plus [this+0x264+group*4]
//   (the group's mapped view). 78 callers.
// Render_PutPixel16 (0x004c7ac0): (x, y, colour) thiscall, ret 0xc: the
//   16-bit pixel at ((pitch +0x90) / 2) * (y + [0x730f40]) + [0x730f3c] + x
//   of the pixel buffer +0xa4 = colour (16-bit screen modes; the two
//   globals are the drawing origin). EAX = the pixel index.
// Render_Entry204 (0x004c7ab0): (i) thiscall, ret 4: dword i of the table
//   at [this+0x204].

using TextAddressFn = const char*(__fastcall*)(gfx::CGraphicsData* self, void* edx, std::uint32_t id,
                                                 std::uint32_t variant);

const char* __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void* edx, std::uint32_t id,
                                                  std::uint32_t variant);
std::uint32_t __fastcall Render_PutPixel16(CDrawer* self, void* edx, std::uint32_t x, std::uint32_t y,
                                           std::uint32_t colour);
std::uint32_t __fastcall Render_Entry204(CDrawer* self, void* edx, std::uint32_t i);

// CGraphicsData::TextAddress's `variant` -1: the current language.
constexpr std::uint32_t kCurrentLanguage = 0xffffffffu;

S3RE_HOOK(0x005faaa0, CGraphicsData_TextAddress, decltype(&CGraphicsData_TextAddress),
          Original_CGraphicsData_TextAddress, CGraphicsData_TextAddress);

// Purpose: The address of a game text (a C string in the loaded text
// groups of the GFX files), in one language or the current one.
const char* __fastcall CGraphicsData_TextAddress(gfx::CGraphicsData* self, void* /*edx*/, std::uint32_t id,
                                                  std::uint32_t variant) {
    const std::uint32_t group = id >> 16;
    const CGraphicsData* const gfx = self;
    if (variant == kCurrentLanguage) {
        variant = gfx->language;
    }
    const gfx::TextTable* const table = gfx->textTables[group];
    const std::uint32_t index = table->textsPerLanguage * variant + (id & 0xffff);
    return AtFileOffset<char>(gfx->views[group], table->offsets[index]);
}

using PutPixelFn = decltype(&Render_PutPixel16);
S3RE_HOOK(0x004c7ac0, Render_PutPixel16, PutPixelFn, Original_Render_PutPixel16, Render_PutPixel16);

// Purpose: Sets one pixel of a 16-bit drawing surface, relative to the
// current drawing origin (probably for the minimap or small markers).
std::uint32_t __fastcall Render_PutPixel16(CDrawer* self, void* /*edx*/, std::uint32_t x, std::uint32_t y,
                                           std::uint32_t colour) {
    const std::uint32_t rowPixels = static_cast<std::uint32_t>(self->surface_descriptor.pitch) >> 1;
    const std::uint32_t index = rowPixels * (y + g_drawOriginY) + g_drawOriginX + x;
    static_cast<std::uint16_t*>(self->surface_descriptor.surface)[index] = static_cast<std::uint16_t>(colour);
    return index;
}

using Entry204Fn = decltype(&Render_Entry204);
S3RE_HOOK(0x004c7ab0, Render_Entry204, Entry204Fn, Original_Render_Entry204, Render_Entry204);

// Purpose: The race of player i, from the table the draw data hands to the
// drawer (+0x204).
std::uint32_t __fastcall Render_Entry204(CDrawer* self, void* /*edx*/, std::uint32_t i) {
    return static_cast<std::uint32_t>(self->race_table[i]);
}

}  // namespace s3re::game
