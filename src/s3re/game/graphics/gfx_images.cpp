// Lookups in the loaded graphics: the tables of CGraphicsData, the images a GfxDword refers to, sequence frames and
// 16-bit points. Formats: re/graphics_formats.md.

#include "game/graphics/gfx_records.h"
#include "game/call.h"
#include "game/debug_log.h"
#include "game/file_view.h"
#include "game/graphics/gfx_layout.h"
#include "game/graphics/gfx_lookup.h"
#include "game/raw.h"
#include "game/texts.h"
#include "msvc6/virtual_class.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

namespace s3re::game {

namespace {

using gfx::CGraphicsData;
using gfx::GfxDword;
using gfx::Point16;
using gfx::SequenceFrame;

// "No image" in a sequence frame record.
constexpr std::uint32_t kNoImage = 0xffffffffu;
constexpr std::uint32_t kNoSound = 0xffffffffu;

// Each palette has 8 brightness levels of 256 16-bit colours.
constexpr std::uint32_t kPaletteLevelBytes = 0x200;

#pragma pack(push, 1)
struct SpriteHeader {
    std::uint32_t headerSize;  // +0x00 0x0c
    gfx::Point16 size;         // +0x04 width, height
    std::uint32_t offset;      // +0x08 Point16 x, y
    std::uint8_t extraCount;   // +0x0c
};
#pragma pack(pop)
static_assert(offsetof(SpriteHeader, extraCount) == 0x0c);

#pragma pack(push, 1)
struct GuiImageHeader {
    gfx::Point16 size;        // +0x00 width, height
    std::uint32_t offset;     // +0x04 Point16 x, y
    std::uint8_t extraCount;  // +0x08
};
#pragma pack(pop)
static_assert(offsetof(GuiImageHeader, extraCount) == 0x08);

#pragma pack(push, 1)
struct TextureHeader {
    gfx::Point16 size;        // +0x00 width, height
    std::uint8_t extraCount;  // +0x04
};
#pragma pack(pop)
static_assert(offsetof(TextureHeader, extraCount) == 0x04);

using gfx::ImageList;

using gfx::SequenceRecord;

// A sequence: the frame count, then the frame records.
constexpr std::uint32_t kSequenceRecordsOffset = 4;

// Run-length rows start at even addresses.
constexpr std::size_t kRowAlignment = 2;

// An image's run-length rows: they follow its extra bytes, at an even address.
const void* RleRows(const std::uint8_t* extraEnd) {
    void* rows = const_cast<std::uint8_t*>(extraEnd);
    std::size_t space = kRowAlignment;
    return std::align(kRowAlignment, 0, rows, space);
}

}  // namespace

// ---- GfxDword accessors ----

S3RE_METHOD(0x005f6430, gfx::GfxDword::PointAt4);

// A sprite's size (width, height) for drawing and clipping.
gfx::Point16 gfx::GfxDword::PointAt4() const { return gfx::RecordOf<SpriteHeader>(*this)->size; }

S3RE_METHOD(0x005f6440, gfx::GfxDword::SpriteRleData16);

// Where a 16-bit sprite's RLE rows start (after its header and extra bytes).
const std::uint8_t* gfx::GfxDword::SpriteRleData16() {
    return static_cast<const std::uint8_t*>(
        RleRows(image + sizeof(SpriteHeader) + gfx::RecordOf<SpriteHeader>(*this)->extraCount));
}

S3RE_METHOD(0x005f6460, gfx::GfxDword::IsValid);

// Whether an image reference is set.
bool gfx::GfxDword::IsValid() const { return image != nullptr; }

S3RE_METHOD(0x005f6470, gfx::GfxDword::PointAt0);

// A GUI image's or texture's size (width, height).
gfx::Point16 gfx::GfxDword::PointAt0() const { return gfx::RecordOf<GuiImageHeader>(*this)->size; }

S3RE_METHOD(0x005f6480, gfx::GfxDword::GuiExtraBytes);

// The extra bytes of a GUI image (after its header).
const std::uint8_t* gfx::GfxDword::GuiExtraBytes() { return image + sizeof(GuiImageHeader); }

S3RE_METHOD(0x005f6490, gfx::GfxDword::GuiExtraCount);

// The number of extra bytes of a GUI image.
std::uint32_t gfx::GfxDword::GuiExtraCount() { return gfx::RecordOf<GuiImageHeader>(*this)->extraCount; }

S3RE_METHOD(0x005f64a0, gfx::GfxDword::GuiRleData);

// Where a GUI image's RLE rows start.
const std::uint8_t* gfx::GfxDword::GuiRleData() {
    const std::uint8_t* const extra = GuiExtraBytes();
    return static_cast<const std::uint8_t*>(RleRows(extra + GuiExtraCount()));
}

S3RE_METHOD(0x005fc550, gfx::GfxDword::TextureExtraBytes);

// The extra bytes of a landscape texture (after its header).
const std::uint8_t* gfx::GfxDword::TextureExtraBytes() { return image + sizeof(TextureHeader); }

S3RE_METHOD(0x005fc560, gfx::GfxDword::TextureExtraCount);

// The number of extra bytes of a landscape texture.
std::uint32_t gfx::GfxDword::TextureExtraCount() { return gfx::RecordOf<TextureHeader>(*this)->extraCount; }

S3RE_METHOD(0x005fc570, gfx::GfxDword::TextureExtraByte);

// One extra byte of a landscape texture (the landscape code reads them one by one, probably colour or blending
// information).
std::uint32_t gfx::GfxDword::TextureExtraByte(std::uint32_t index) {
    const std::uint8_t* const extra = TextureExtraBytes();
    return extra[index];
}

S3RE_METHOD(0x005fc580, gfx::GfxDword::TextureRleData);

// Where a landscape texture's RLE rows start.
const std::uint16_t* gfx::GfxDword::TextureRleData() {
    const std::uint8_t* const extra = TextureExtraBytes();
    return static_cast<const std::uint16_t*>(RleRows(extra + TextureExtraCount()));
}

S3RE_METHOD(0x005fc5a0, gfx::GfxDword::ListImage);

// Picks one image of an image list (no range check).
gfx::GfxDword gfx::GfxDword::ListImage(std::uint32_t index) const {
    return {image + gfx::RecordOf<ImageList>(*this)->offsets[index]};
}

S3RE_METHOD(0x005fc5d0, gfx::GfxDword::SpriteExtraBytes);

// The extra bytes of a sprite (after its header).
const std::uint8_t* gfx::GfxDword::SpriteExtraBytes() { return image + sizeof(SpriteHeader); }

S3RE_METHOD(0x005fc5e0, gfx::GfxDword::SpriteExtraCount);

// The number of extra bytes of a sprite.
std::uint32_t gfx::GfxDword::SpriteExtraCount() { return gfx::RecordOf<SpriteHeader>(*this)->extraCount; }

S3RE_METHOD(0x005fcce0, gfx::GfxDword::ListImageChecked);

// Picks one image of an image list, image 0 if the index is out of range.
gfx::GfxDword gfx::GfxDword::ListImageChecked(std::uint32_t index) const {
    const ImageList* const images = gfx::RecordOf<ImageList>(*this);
    return {image + images->offsets[index < images->count ? index : 0]};
}

S3RE_METHOD(0x005fcda0, gfx::GfxDword::SpriteRleData);

// Where a colour-indexed or shadow sprite's RLE rows start.
const std::uint8_t* gfx::GfxDword::SpriteRleData() {
    const std::uint8_t* const extra = SpriteExtraBytes();
    return static_cast<const std::uint8_t*>(RleRows(extra + SpriteExtraCount()));
}

// ---- CGraphicsData accessors ----

namespace {

std::uint32_t GroupOf(std::uint32_t id) { return id >> 16; }
std::uint32_t IndexOf(std::uint32_t id) { return id & 0xffff; }

// ColorIndexedAnimationPointer / ShadowAnimationPointer: the image list's
// address, after the (only logged) range check.
const std::uint8_t* CheckedListPointer(const CGraphicsData* gfx, const gfx::OffsetTable* const (&tables)[gfx::kGroups],
                                       const GameText& notFound, std::uint32_t id) {
    const std::uint32_t group = GroupOf(id);
    const std::uint32_t index = IndexOf(id);
    if (index >= tables[group]->count) {
        DebugLog(notFound, group, index);
    }
    // Read again after the call, as the original does.
    return gfx::ImageAddress(gfx->views[group], tables[group]->offsets[index]);
}

}  // namespace

S3RE_METHOD(0x005faa50, gfx::CGraphicsData::LanguageCount);

// How many languages the loaded text files have.
std::uint32_t gfx::CGraphicsData::LanguageCount() { return languageCount; }

S3RE_METHOD(0x005faa60, gfx::CGraphicsData::SetLanguage);

// Chooses the language of the game texts.
void gfx::CGraphicsData::SetLanguage(std::uint32_t language) { this->language = language; }

S3RE_METHOD(0x005fab50, gfx::CGraphicsData::ColorIndexedAnimationPointer);

// The image list of an animation's player-colour layer.
gfx::GfxDword gfx::CGraphicsData::ColorIndexedAnimationPointer(std::uint32_t id) {
    const CGraphicsData* const gfx = this;
    return {CheckedListPointer(gfx, gfx->colorIndexedTables, texts::kColorIndexedAnimationNotFound, id)};
}

S3RE_METHOD(0x005fabb0, gfx::CGraphicsData::ShadowAnimationPointer);

// The image list of an animation's shadows.
gfx::GfxDword gfx::CGraphicsData::ShadowAnimationPointer(std::uint32_t id) {
    const CGraphicsData* const gfx = this;
    return {CheckedListPointer(gfx, gfx->shadowTables, texts::kShadowAnimationNotFound, id)};
}

S3RE_METHOD(0x005fac10, gfx::CGraphicsData::PalettePointer);

// The 256 colours of a palette at a brightness (for the colour-indexed player-colour layers).
const std::uint16_t* gfx::CGraphicsData::PalettePointer(std::uint32_t id, std::uint32_t brightness) {
    const CGraphicsData* const gfx = this;
    const std::uint32_t group = GroupOf(id);
    std::uint32_t index = IndexOf(id);
    const gfx::PaletteTable* const table = gfx->paletteTables[group];
    if (index >= table->count) {
        index = 0;
    }
    return AtFileOffset<std::uint16_t>(gfx->views[group],
                                       table->offsets[index] + (brightness >> 5) * kPaletteLevelBytes);
}

S3RE_METHOD(0x005faca0, gfx::CGraphicsData::GuiImagePointerAt);

// A GUI image a given number of entries after another (e.g. the states of a button).
gfx::GfxDword gfx::CGraphicsData::GuiImagePointerAt(std::uint32_t id, std::uint32_t add) {
    const CGraphicsData* const gfx = this;
    const std::uint32_t group = GroupOf(id);
    return {gfx::ImageAddress(gfx->views[group], gfx->guiImageTables[group]->offsets[IndexOf(id) + add])};
}

S3RE_METHOD(0x005face0, gfx::CGraphicsData::LandscapeTexturePointer);

// A landscape texture (128 x 128 tile graphics).
gfx::GfxDword gfx::CGraphicsData::LandscapeTexturePointer(std::uint32_t id) {
    const CGraphicsData* const gfx = this;
    const std::uint32_t group = GroupOf(id);
    return {gfx::ImageAddress(gfx->views[group], gfx->landscapeTextureTables[group]->offsets[IndexOf(id)])};
}

S3RE_METHOD(0x005fad50, gfx::CGraphicsData::GetSequenceFrame);

// One frame of an animation sequence (a settler's walk or work cycle): its offset, body, player-colour and shadow
// images and sound.
gfx::SequenceFrame gfx::CGraphicsData::GetSequenceFrame(std::uint32_t id, std::uint32_t frame) {
    const CGraphicsData* const gfx = this;
    const std::uint32_t group = GroupOf(id);
    const auto* const record =
        AtFileOffset<SequenceRecord>(gfx->views[group], gfx->sequenceTables[group]->sequences[IndexOf(id)] +
                                                            kSequenceRecordsOffset + frame * sizeof(SequenceRecord));
    SequenceFrame result;
    result.Construct(this, record);
    return result;
}

// ---- SequenceFrame and Point16 ----

S3RE_METHOD(0x005fd800, gfx::SequenceFrame::Construct);

// Resolves a frame record of an animation sequence into the images to draw (body, player colour, shadow) and its sound.
void gfx::SequenceFrame::Construct(CGraphicsData* graphics, const SequenceRecord* record) {
    offset = record->offset;
    body = {nullptr};
    colorIndexed = {nullptr};
    shadow = {nullptr};
    if (record->bodyId != kNoImage) {
        body = graphics->AnimationPointer(record->bodyId).ListImageChecked(record->frame);
    }
    if (record->colorIndexedId != kNoImage) {
        colorIndexed = graphics->ColorIndexedAnimationPointer(record->colorIndexedId).ListImage(record->frame);
    }
    if (record->shadowId != kNoImage) {
        shadow = graphics->ShadowAnimationPointer(record->shadowId).ListImageChecked(record->shadowFrame);
    }
    sound = record->sound;
}

S3RE_METHOD(0x005fd980, gfx::SequenceFrame::OffsetX);

// The x offset of a sequence frame (where to draw it relative to the settler).
std::uint32_t gfx::SequenceFrame::OffsetX() { return offset.x; }

S3RE_METHOD(0x005fd990, gfx::SequenceFrame::OffsetY);

// The y offset of a sequence frame.
std::uint32_t gfx::SequenceFrame::OffsetY() { return offset.y; }

S3RE_METHOD(0x005fd9a0, gfx::SequenceFrame::BodyImage);

// The body image of a sequence frame.
gfx::GfxDword gfx::SequenceFrame::BodyImage() { return body; }

S3RE_METHOD(0x005fd9b0, gfx::SequenceFrame::ColorIndexedImage);

// The player-colour image of a sequence frame.
gfx::GfxDword gfx::SequenceFrame::ColorIndexedImage() { return colorIndexed; }

S3RE_METHOD(0x005fd9c0, gfx::SequenceFrame::ShadowImage);

// The shadow image of a sequence frame.
gfx::GfxDword gfx::SequenceFrame::ShadowImage() { return shadow; }

S3RE_METHOD(0x005fd9d0, gfx::SequenceFrame::SoundId);

// The sound a sequence frame plays (-1: none).
std::uint32_t gfx::SequenceFrame::SoundId() {
    const std::uint32_t sound = this->sound;
    return sound == kNoSound ? kNoSound : sound & 0xffffff;
}

S3RE_METHOD(0x005fd9f0, gfx::SequenceFrame::SoundHighByte);

// The high byte of a sequence frame's sound (probably a chance or distance threshold for playing it; -1: none).
std::uint32_t gfx::SequenceFrame::SoundHighByte() {
    const std::uint32_t sound = this->sound;
    return sound == kNoSound ? kNoSound : sound >> 24;
}

S3RE_METHOD(0x005fdad0, gfx::Point16::Negate);

// The negated point (e.g. to undo a drawing offset).
gfx::Point16 gfx::Point16::Negate() const {
    return {static_cast<std::uint16_t>(0 - x), static_cast<std::uint16_t>(0 - y)};
}

S3RE_METHOD(0x005fdb00, gfx::Point16::Add);

// The sum of two points (a position plus an offset).
gfx::Point16 gfx::Point16::Add(Point16 other) const {
    return {static_cast<std::uint16_t>(x + other.x), static_cast<std::uint16_t>(y + other.y)};
}

}  // namespace s3re::game
