// Queueing the landscape objects of the draw data's cells: trees, stones, fields, markers, the water animation, the
// selection and cell markers. A sprite's brightness is four times the cell's light; animations run on the draw data's
// clock plus the cell's map position, so that neighbours differ.

#include "game/graphics/drawer_queues.h"
#include "game/graphics/graphics_helpers.h"
#include "game/graphics/screen_layout.h"
#include "game/graphics/gfx_lookup.h"
#include "game/graphics/gfx_records.h"
#include "game/call.h"
#include "game/framework/directx_sound_layout.h"
#include "game/global_access.h"
#include "game/globals.h"
#include "game/graphics/draw_data_layout.h"
#include "game/graphics/drawer_layout.h"
#include "game/graphics/gfx_layout.h"
#include "game/sound/sound_layout.h"
#include "game/tables.h"
#include "msvc6/random.h"
#include "registration.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

constexpr std::uint32_t kNoParamMask = 0x3f;

// Ids of the sound effects (CSoundData::GetEffect).
constexpr std::uint32_t kSoundWaterA = 0x48;
constexpr std::uint32_t kSoundWaterB = 0x4f;
constexpr std::uint32_t kSoundObjectF3 = 0x5c;
constexpr std::uint32_t kSoundObjectF8 = 0x75;
constexpr std::uint32_t kAnyVariant = 0xffffffffu;
constexpr std::int32_t kAmbientKind = 16;  // the ambient sound kind of objects 0xf8..0xfd
constexpr int kAmbientChance = 30500;      // rand() above this plays it (of 32767)

// g_raceAnimations slots.
constexpr std::uint32_t kMarkerSlot = 12;   // 12..14: object 0xff
constexpr std::uint32_t kMarker2Slot = 15;  // 15..17: object 0xfe

// Draw queue rows used by the markers.
constexpr std::uint32_t kRowObjectMarker = 3;
constexpr std::uint32_t kRowSelected = 0xf8;
constexpr std::uint32_t kRowCellMarker = 0xf9;
constexpr std::uint32_t kParamSelected = 0xff;
constexpr std::uint32_t kParamSelection = 0x80;

// One call's state: the drawer, the cell and its screen position, and the
// last sprite queued (read by the cell marker for unknown marker values).
struct Drawing {
    CDrawer* self;
    const DrawDataView* data;
    const DrawCell* cell;
    std::uint32_t column, row, x, y;
    std::uint32_t param;
    gfx::GfxDword lastSprite;

    std::uint32_t ScreenY() const { return y - cell->lift; }
    std::uint32_t Row2() const { return 2 * row; }

    std::uint32_t Phase(int shift) const {
        return (data->clock >> shift) + data->origin_row + data->origin_column + column + row;
    }

    std::uint32_t Race(std::uint32_t owner) const { return self->RaceOfPlayer(owner); }
    gfx::GfxDword ShadowAnimation(std::uint32_t id) const { return self->graphics->ShadowAnimationPointer(id); }
    gfx::GfxDword ColourAnimation(std::uint32_t id) const { return self->graphics->ColorIndexedAnimationPointer(id); }
    gfx::GfxDword Animation(std::uint32_t id) const { return self->graphics->AnimationPointer(id); }
    static gfx::GfxDword ImageAt(gfx::GfxDword list, std::uint32_t frame) { return list.ListImage(frame); }
    // Frame 0 when out of range.
    static gfx::GfxDword ImageChecked(gfx::GfxDword list, std::uint32_t frame) { return list.ListImageChecked(frame); }
    // The frame's image of an animation, frame 0 when out of range.
    static gfx::GfxDword FrameOf(gfx::GfxDword animation, std::int32_t frame) { return gfx::FrameOf(animation, frame); }

    void QueueShadow(std::uint32_t queueRow, gfx::GfxDword image) const {
        self->QueueShadow(queueRow, x, ScreenY(), image);
    }
    void QueueSprite(std::uint32_t queueRow, gfx::GfxDword image, std::uint32_t parameter) {
        lastSprite = image;
        self->QueueSprite(queueRow, x, ScreenY(), image, parameter);
    }
    bool SoundEnabled() const { return self->sound->IsEnabled(); }
    bool NearView() const { return Render_IsNearView(x, ScreenY()); }
    void PlaySound(std::uint32_t id, std::uint32_t volume, std::uint32_t pan) const {
        framework::CSoundEffect* const effect = self->sound->GetEffect(id, kAnyVariant);
        (effect)->Play(volume, pan, 0);
    }

    // The common shape: shadow s (image `shadowFrame`), then sprite a
    // (frame `frame`), both at row 2 * row.
    void ShadowAndSprite(std::uint32_t shadowId, std::int32_t shadowFrame, std::uint32_t spriteId, std::int32_t frame) {
        const gfx::GfxDword shadow =
            Drawing::ImageChecked(ShadowAnimation(shadowId), static_cast<std::uint32_t>(shadowFrame));
        QueueShadow(Row2(), shadow);
        QueueSprite(Row2(), FrameOf(Animation(spriteId), frame), param);
    }
};

// --- 0xff / 0xfe (0x4d30d8..0x4d3408): a race's marker with its player colour.
void QueueRaceMarker(Drawing& d, std::uint32_t slot, std::uint32_t frame, std::uint32_t shadowRow, std::uint32_t row) {
    const std::uint32_t owner = d.cell->owner;
    const gfx::GfxDword shadowAnimation = d.ShadowAnimation(g_raceAnimations[slot][d.Race(owner)]);
    d.QueueShadow(shadowRow, Drawing::ImageChecked(shadowAnimation, frame));
    const std::uint16_t* const palette =
        d.self->graphics->PalettePointer(g_playerColourIndex[owner] + 0x10000u, d.param);
    const gfx::GfxDword colourAnimation = d.ColourAnimation(g_raceAnimations[slot + 1][d.Race(owner)]);
    const gfx::GfxDword colourImage = Drawing::ImageAt(colourAnimation, frame);
    const std::uint32_t layer = d.self->QueueColourLayer(row, d.x, d.ScreenY(), colourImage, palette);
    const gfx::GfxDword animation = d.Animation(g_raceAnimations[slot + 2][d.Race(owner)]);
    const gfx::GfxDword sprite = Drawing::FrameOf(animation, static_cast<std::int32_t>(frame));
    d.lastSprite = sprite;
    d.self->QueueSpriteWithColour(row, d.x, d.ScreenY(), sprite, d.param, layer);
}

// --- object 0 (0x4d4829..0x4d52cc): the water animations.
// Six time windows of the 0x50 animation: window start, which of the two
// lengths (12 or 14 frames) it has.
constexpr std::int32_t kWaterWindowLengths[2] = {12, 14};
constexpr std::int32_t kWaterWindowStarts[6] = {0, 2000, 3100, 8000, 11500, 13000};
constexpr std::int32_t kWaterWindowKinds[6] = {0, 1, 1, 0, 1, 1};
constexpr std::uint8_t kWaterTerrainA = 0x50;
constexpr std::int32_t kWaterParamMin = 0x48;  // only drawn when param > 72

void QueueWaterWindow(Drawing& d) {
    const DrawDataView& data = *d.data;
    const std::uint32_t mapColumn = static_cast<std::uint32_t>(data.origin_column) + d.column;
    const std::uint32_t mapRow = static_cast<std::uint32_t>(data.origin_row) + d.row;
    const std::int32_t hash = static_cast<std::int32_t>(
        (((mapColumn * 0x521u) ^ (0u - mapRow * 0x23bu) ^ (d.cell->lift * 0x1677u)) + (data.clock >> 2)) & 0x3fff);
    for (int i = 0; i < 6; ++i) {
        const std::int32_t start = kWaterWindowStarts[i];
        if (hash < start || hash >= kWaterWindowLengths[kWaterWindowKinds[i]] + start) {
            continue;
        }
        const std::int32_t offset = hash - start;
        if (offset < 6) {
            d.QueueSprite(d.Row2(), Drawing::FrameOf(d.Animation(0x1006a), offset), d.param);
        } else if (kWaterWindowKinds[i] == 0) {
            d.QueueSprite(d.Row2(), Drawing::FrameOf(d.Animation(0x1006b), offset - 6), d.param);
        } else {
            d.QueueSprite(d.Row2(), Drawing::FrameOf(d.Animation(0x1006c), offset - 6), d.param);
            if (offset - 6 == 0 && d.SoundEnabled() && d.NearView() && d.SoundEnabled()) {
                d.PlaySound(kSoundWaterA, 0, 0);
            }
        }
        return;
    }
}

// The second water animation: per level (0..7, from the cell's +0xc) up to
// 20 windows of 15 frames; each window has a frame block (0..3).
constexpr std::int32_t kWaveWindowCounts[8] = {20, 18, 15, 10, 6, 3, 0, 0};
constexpr std::int32_t kWaveWindowBlocks[20] = {0, 1, 3, 2, 1, 0, 0, 1, 3, 2, 3, 2, 1, 0, 3, 2, 1, 3, 2, 0};
constexpr std::int32_t kWaveWindowStarts[8][20] = {
    {0,     5000,  13000, 18000, 26000, 35000,  41000,  50000,  60000,  61000,
     64000, 80000, 84000, 90000, 95000, 100000, 105000, 113000, 125000, 131000},
    {0,     6000,  15000, 18000, 30000,  37000,  45000,  55000,  70000, 74000,
     81000, 85000, 90000, 95000, 105000, 106000, 112000, 115000, 0,     0},
    {0, 7000, 16000, 18000, 33000, 40000, 46000, 55000, 65000, 75000, 85000, 90000, 100000, 115000, 125000},
    {0, 14000, 26000, 33000, 41000, 60000, 72000, 84000, 87000, 96000, 105000, 125000},
    {0, 25000, 50000, 75000, 100000, 125000},
    {0, 50000, 100000},
    {},
    {},
};
constexpr std::int32_t kWaveWindowFrames = 15;
constexpr std::uint8_t kWaveTerrainMin = 2;
constexpr std::uint8_t kWaveTerrainMax = 7;

void QueueWave(Drawing& d) {
    const DrawDataView& data = *d.data;
    const std::uint32_t mapColumn = static_cast<std::uint32_t>(data.origin_column) + d.column;
    const std::uint32_t mapRow = static_cast<std::uint32_t>(data.origin_row) + d.row;
    const std::int32_t hash =
        static_cast<std::int32_t>((((mapColumn * 0x4521u) ^ (0u - mapRow * 0x23bu)) + (data.clock >> 2)) & 0x1ffff);
    const std::int32_t level = (15 - (d.cell->race_or_resources & 15)) >> 1;
    const std::int32_t count = kWaveWindowCounts[level];
    std::int32_t window = 0;
    while (window < count) {
        const std::int32_t start = kWaveWindowStarts[level][window];
        if (hash >= start && hash < start + kWaveWindowFrames) {
            break;
        }
        ++window;
    }
    if (window >= count) {
        return;
    }
    const std::int32_t offset = hash - kWaveWindowStarts[level][window];
    const gfx::GfxDword animation = d.Animation(0x60007);
    d.QueueSprite(d.Row2() - 10, Drawing::FrameOf(animation, kWaveWindowBlocks[window] * kWaveWindowFrames + offset),
                  d.param);
    if (offset == 10 && d.SoundEnabled() && d.NearView() && d.SoundEnabled()) {
        d.PlaySound(kSoundWaterB, 0, 0);
    }
}

void QueueWater(Drawing& d) {
    const std::int32_t param = static_cast<std::int32_t>(d.param);
    if (d.cell->terrain == kWaterTerrainA && param > kWaterParamMin) {
        QueueWaterWindow(d);
    }
    if (d.cell->terrain >= kWaveTerrainMin && d.cell->terrain <= kWaveTerrainMax && d.cell->pile_or_building == 0 &&
        param > kWaterParamMin) {
        QueueWave(d);
    }
}

// --- objects with one shadow and one sprite of fixed ids (0x54, 0x70,
// 0x71, 0xe8..0xf2): shadow id, its image, sprite id, its frame.
struct FixedObject {
    std::uint32_t object;
    std::uint32_t shadow;
    std::uint32_t shadowFrame;
    std::uint32_t sprite;
    std::int32_t frame;
};
constexpr FixedObject kFixedObjects[] = {
    {0x54, 0x10016, 0, 0x10016, 0}, {0x70, 0x1005b, 0, 0x1005d, 0}, {0x71, 0x1005a, 0, 0x1005c, 0},
    {0xe8, 0x10061, 0, 0x10063, 0}, {0xe9, 0x1005c, 0, 0x1005e, 0}, {0xea, 0x1005c, 1, 0x1005e, 1},
    {0xeb, 0x1005f, 0, 0x10061, 0}, {0xec, 0x1005f, 1, 0x10061, 1}, {0xed, 0x1005e, 0, 0x10060, 0},
    {0xee, 0x1005e, 1, 0x10060, 1}, {0xef, 0x1005d, 0, 0x1005f, 0}, {0xf0, 0x1005d, 1, 0x1005f, 1},
    {0xf1, 0x10060, 0, 0x10062, 0}, {0xf2, 0x10060, 1, 0x10062, 1},
};

// Objects whose frame is object - first (stones, ...): first, last, shadow
// id, sprite id.
struct ObjectRange {
    std::uint32_t first, last;
    std::uint32_t shadow, sprite;
};
constexpr ObjectRange kStoneObjects = {0x73, 0x7f, 0x1001e, 0x1001f};
constexpr ObjectRange kRangeObjects[] = {
    {0x23, 0x43, 0x1001a, 0x1001b},
    {0x01, 0x14, 0x1001c, 0x1001d},  // (frame mirrored for 13..16 on terrain <= 7)
    {0x15, 0x1c, 0x1001d, 0x1001e},
    {0x1d, 0x22, 0x1001b, 0x1001c},
};

// Fields: the frame per object.
constexpr std::int32_t kGrainFrames[9] = {0, 1, 2, 3, 4, 5, 6, 7, 8};  // 0x55..0x5d, id 0x10017
constexpr std::int32_t kVineFrames[9] = {0, 0, 1, 1, 2, 2, 3, 3, 0};   // 0x5e..0x66, id 0x10019
constexpr std::int32_t kRiceFrames[9] = {0, 1, 1, 2, 3, 3, 4, 4, 5};   // 0x67..0x6f, id 0x10018

bool In(std::uint32_t type, std::uint32_t first, std::uint32_t last) {
    return static_cast<std::int32_t>(type) >= static_cast<std::int32_t>(first) &&
           static_cast<std::int32_t>(type) <= static_cast<std::int32_t>(last);
}

// The object itself (0x4d30c9..0x4d52cc).
void QueueObject(Drawing& d, std::uint32_t object) {
    if (object == 0xff) {
        QueueRaceMarker(d, kMarkerSlot, d.Phase(1) % 12, d.row, d.Row2() - 1);
        return;
    }
    if (object == 0xfe) {  // noqa-style: object and range ids
        QueueRaceMarker(d, kMarker2Slot, 0, d.Row2(), d.Row2());
        return;
    }
    for (const FixedObject& fixed : kFixedObjects) {
        if (object == fixed.object) {
            d.ShadowAndSprite(fixed.shadow, static_cast<std::int32_t>(fixed.shadowFrame), fixed.sprite, fixed.frame);
            return;
        }
    }
    if (object == 0x72) {  // noqa-style: object and range ids
        d.QueueSprite(2, Drawing::FrameOf(d.Animation(0x10070), 0), d.param);
        return;
    }
    if (In(object, 0x44, 0x51)) {  // trees (0x4d340d)
        std::int32_t frame = static_cast<std::int32_t>(d.Phase(3) & 31);
        if (frame >= 17) {
            frame = 32 - frame;
        }
        const auto& ids = g_treeAnimations[object - 0x44];
        d.ShadowAndSprite(ids[1], frame, ids[0], frame);
    } else if (In(object, 0x55, 0x5d)) {
        d.ShadowAndSprite(0x10017, kGrainFrames[object - 0x55], 0x10017, kGrainFrames[object - 0x55]);
    } else if (In(object, 0x5e, 0x66)) {
        d.ShadowAndSprite(0x10019, kVineFrames[object - 0x5e], 0x10019, kVineFrames[object - 0x5e]);
    } else if (In(object, 0x67, 0x6f)) {
        d.ShadowAndSprite(0x10018, kRiceFrames[object - 0x67], 0x10018, kRiceFrames[object - 0x67]);
    } else if (In(object, 0x80, 0xe7)) {  // 0x4d3a87
        const std::int32_t frame = static_cast<std::int32_t>(object - 0x80) / 8;
        const auto& ids = g_growingTreeAnimations[object & 7];
        const gfx::GfxDword shadow =
            Drawing::ImageChecked(d.ShadowAnimation(ids[1]), static_cast<std::uint32_t>(frame));
        d.QueueShadow(d.Row2(), shadow);
        const gfx::GfxDword sprite = Drawing::FrameOf(d.Animation(ids[0]), frame);
        d.QueueSprite(In(object, 0xb8, 0xcf) ? d.Row2() - 15 : d.Row2(), sprite, d.param);
    } else if (In(object, 0xf3, 0xf6)) {  // 0x4d4119
        const std::uint32_t frame = d.Phase(2) % 24;
        d.QueueSprite(d.Row2(), Drawing::FrameOf(d.Animation(0xd003b), static_cast<std::int32_t>(frame)), d.param);
        if (frame == 0 && d.NearView() && d.SoundEnabled()) {
            d.PlaySound(kSoundObjectF3, 0, 0);
        }
    } else if (In(object, 0xf7, 0xfd)) {  // 0x4d421e
        const std::int32_t frame = static_cast<std::int32_t>(d.Phase(3) & 31);
        d.QueueShadow(d.Row2(), Drawing::ImageChecked(d.ShadowAnimation(0x6000b), 0));
        d.QueueSprite(d.Row2(), Drawing::FrameOf(d.Animation(g_objectF7Animations[object - 0xf7]), frame), d.param);
        if (object >= 0xf8 && d.self->ambient_count[kAmbientKind] > 0 &&  // noqa-style: object and range ids
            static_cast<std::int32_t>(msvc6::Rand()) > kAmbientChance) {
            const std::uint32_t volume = d.self->AmbientSoundVolume(kAmbientKind, 1, 100, 0xfffffce0u);
            const std::uint32_t pan = d.self->AmbientSoundPan(kAmbientKind);
            if (d.SoundEnabled()) {
                d.PlaySound(kSoundObjectF8, volume, pan);
            }
        }
    } else if (In(object, kStoneObjects.first, kStoneObjects.last)) {  // 0x4d439a
        const std::int32_t frame = static_cast<std::int32_t>(object - kStoneObjects.first);
        d.ShadowAndSprite(kStoneObjects.shadow, frame, kStoneObjects.sprite, frame);
    } else {
        for (const ObjectRange& range : kRangeObjects) {
            if (!In(object, range.first, range.last)) {
                continue;
            }
            std::int32_t frame = static_cast<std::int32_t>(object - range.first);
            // noqa-style: object and range ids
            if (range.first == 0x01 && In(object, 13, 16) && d.cell->terrain <= 7) {
                frame = 36 - static_cast<std::int32_t>(object);
            }
            d.ShadowAndSprite(range.shadow, frame, range.sprite, frame);
            return;
        }
        if (object == 0) {
            QueueWater(d);
        }
    }
}

// --- the tail (0x4d52cc..0x4d5a42).
constexpr std::int32_t kModePlacing = 4;
constexpr std::int32_t kModeSelection = 1;
constexpr std::int32_t kMarkerTypes[] = {0x22, 0x21, 2, 3, 0x1e, 5, 0xe, 0x19, 0x24, 0x18, 0x33};
constexpr std::uint8_t kMarkerMax = 0x20;
constexpr std::uint8_t kMarkerAlways = 0x11;  // from here on drawn on every cell, not only the selected one

// The g_raceAnimations slot and frame count of the selection sprites.
struct SelectionSprite {
    std::uint32_t slot;
    std::uint32_t frames;
};

SelectionSprite SelectionSpriteOf(const DrawDataView& data) {
    const std::int32_t group = data.build_page;
    const std::int32_t item = data.build_item;
    const std::int32_t variant = data.build_race;
    // Per variant 0..3; 0 keeps the slot chosen so far.
    auto byVariant = [variant](std::uint32_t current, std::uint32_t v0, std::uint32_t v1, std::uint32_t v2,
                               std::uint32_t v3) {
        const std::uint32_t values[4] = {v0, v1, v2, v3};
        if (variant >= 0 && variant <= 3 && values[variant] != 0) {
            return values[variant];
        }
        return current;
    };
    SelectionSprite s{3, 1};
    if (group == 1) {
        switch (item) {
        case 2: s.slot = 7; break;
        case 3: s.slot = 5; break;
        case 4: s.slot = 9; break;
        case 5: s.slot = 0x3b; break;
        case 6: s.slot = 0x3f; break;
        case 7: s.slot = 0x39; break;
        case 8: s.slot = 0x3d; break;
        case 9: s.slot = 0x37; break;
        case 10: s.slot = 0x41; break;
        case 11: s.slot = byVariant(s.slot, 0x82, 0x90, 0x76, 0x76); break;
        case 12: s.slot = byVariant(s.slot, 0, 0, 0x96, 0x90); break;
        default: break;
        }
    }
    if (group == 2) {
        switch (item) {
        case 1: s.slot = 0x6a; break;
        case 2: s.slot = 0x68; break;
        case 3: s.slot = 0x66; break;
        case 4: s.slot = 0x62; break;
        case 5: s.slot = 0x60; break;
        case 6: s.slot = 0x6c; break;
        case 7: s.slot = 100; break;
        case 8: s.slot = 0x165; break;
        case 9: s.slot = byVariant(s.slot, 0x88, 0x92, 0x74, 0x195); break;
        case 10: s.slot = byVariant(s.slot, 0, 0, 0x94, 0x197); break;
        default: break;
        }
    }
    if (group == 3) {
        switch (item) {
        case 1: s.slot = 0x48; break;
        case 2: s.slot = 0x4a; break;
        case 3: s.slot = 0x4c; break;
        case 4: s.slot = 0xb; break;
        case 5: s.slot = 0x43; break;
        case 6: s.slot = byVariant(s.slot, 0x78, 0x7a, 0x7c, 0x193); break;
        case 7: s.slot = 0x8a; break;
        case 8: s.slot = 0x9c; break;
        case 9: s.slot = 0x80; break;
        default: break;
        }
    }
    if (group == 4) {
        switch (item) {
        case 1: s.slot = 0x6e; break;
        case 2: s.slot = 0x70; break;
        case 3: s.slot = 0x72; break;
        case 4: s = {1, 6}; break;
        case 5: s = {0x7d, 2}; break;
        case 6: s.slot = 0x9e; break;
        case 7: s.slot = byVariant(s.slot, 0x84, 0x8e, 0x98, 0x1aa); break;
        case 8: s.slot = byVariant(s.slot, 0x86, 0x8c, 0x9a, 0x1ac); break;
        case 9: s.slot = byVariant(s.slot, 0, 0, 0, 0x1ae); break;
        default: break;
        }
    }
    return s;
}

void QueueSelection(Drawing& d) {
    const DrawDataView& data = *d.data;
    const SelectionSprite s = SelectionSpriteOf(data);
    const gfx::GfxDword animation = d.Animation(g_raceAnimations[s.slot][d.Race(d.cell->owner)]);
    // (the selected cell is checked again per frame, as the original)
    auto selected = [&] {
        return data.selected_column == static_cast<std::int32_t>(d.column) &&
               data.selected_row == static_cast<std::int32_t>(d.row);
    };
    if (s.frames == 1) {
        const gfx::GfxDword sprite = Drawing::FrameOf(animation, 0);
        if (selected()) {
            d.QueueSprite(kRowSelected, sprite, kParamSelected);
        } else {
            d.QueueSprite(d.Row2(), sprite, kParamSelection);
        }
        return;
    }
    for (std::uint32_t frame = 0; frame < s.frames; ++frame) {
        const gfx::GfxDword sprite = Drawing::FrameOf(animation, static_cast<std::int32_t>(frame));
        if (selected()) {
            d.QueueSprite(kRowSelected, sprite, kParamSelected);
        } else {
            d.QueueSprite(d.Row2(), sprite, kParamSelection);
        }
    }
}

void QueueMarkers(Drawing& d) {
    const DrawDataView& data = *d.data;
    const std::uint8_t marker = d.cell->marker;
    if (data.panel_menu == kModePlacing && data.menu_page >= 2 && data.menu_page <= 13) {
        bool listed = false;
        for (const std::int32_t type : kMarkerTypes) {
            listed |= data.building_type == type;
        }
        if (listed && marker >= 1 && marker <= 4) {
            d.QueueSprite(kRowObjectMarker, Drawing::FrameOf(d.Animation(0x1005b), marker - 1), d.param);
        }
    }
    if (data.panel_menu != kModeSelection || data.build_page == 0 || data.build_item == 0 || marker < 1 ||
        marker > kMarkerMax) {
        return;
    }
    if (marker >= kMarkerAlways || (data.selected_column == static_cast<std::int32_t>(d.column) &&
                                    data.selected_row == static_cast<std::int32_t>(d.row))) {
        QueueSelection(d);
    }
    // The cell marker.
    std::int32_t index = marker - 1;
    if (index > 15) {
        index -= 16;
    }
    gfx::GfxDword sprite = d.lastSprite;  // (indexes 10..15: the last sprite, deliberately)
    if (index <= 7) {
        sprite = Drawing::FrameOf(d.Animation(0x40006), index);
    } else if (index == 8) {
        sprite = Drawing::FrameOf(d.Animation(0x10086), 0);
    } else if (index == 9) {
        sprite = Drawing::FrameOf(d.Animation(0x10087), 0);
    }
    d.QueueSprite(kRowCellMarker, sprite, kParamSelected);
    const std::uint16_t mapColumn =
        static_cast<std::uint16_t>(data.origin_column + static_cast<std::int32_t>(d.column));
    const std::uint16_t mapRow = static_cast<std::uint16_t>(data.origin_row + static_cast<std::int32_t>(d.row));
    CDrawer_AddHitArea(0xff, d.x, d.ScreenY(), mapColumn, mapRow);
}

}  // namespace

S3RE_METHOD(0x004d3050, CDrawer::QueueLandscapeObject);

// Queues the landscape object of a visible map cell (trees, stones, fields, the water animation) and the markers drawn
// on the cell, with their sounds, for drawing in the frame.
void CDrawer::QueueLandscapeObject(const DrawDataView* data, std::uint32_t column, std::uint32_t row, std::uint32_t x,
                                   std::uint32_t y, std::uint32_t object) {
    const DrawCell* const cell = &data->cells[0][0] + (column * kDrawCellRows + row);
    Drawing d{this,   data, cell, column, row, x, y, static_cast<std::uint32_t>(cell->direction & kNoParamMask) * 4,
              nullptr};
    QueueObject(d, object);
    QueueMarkers(d);
}

}  // namespace s3re::game
