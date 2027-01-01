// Map effects: smoke, splashes, arrows, sparks, the lights of a spell. The table (world->map_effects) has 5000 records and
// lists of them per 256x256-pixel cell of the map.

#include "game/environment/map_effects.h"
#include "game/debug_log.h"
#include "game/layout.h"
#include "game/raw.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>
#include <algorithm>
#include <cstring>
#include <initializer_list>
#include <vector>

namespace s3re::game {

using layout::MapEffect;
using layout::MapEffectTable;

namespace {

// The defaults of the record fields the constructors fill with -1 / 0xff
// (meaning unknown, probably "none").
constexpr std::uint32_t kUnset32 = 0xffffffffu;
constexpr std::uint8_t kUnset8 = 0xff;
// MapEffect::SetLinks: -1 keeps a link as it is.
constexpr std::uint32_t kKeepLink = 0xffffffffu;

}  // namespace

// 0x543830: Sets up an empty map effect record (probably a visual effect on the map) when the effect table is created.
s3re::game::layout::MapEffect* layout::MapEffect::DefaultConstruct() {
    start_tick = 0;
    start_x = 0;
    start_y = 0;
    end_x = 0;
    end_y = 0;
    start_tile_x = 0;
    start_tile_y = 0;
    end_tile_x = 0;
    end_tile_y = 0;
    previous = 0;
    next = 0;
    duration = 0;
    anim_period = 0;
    arc = 0;
    frame_count = 0;
    source_id = 0;
    graphic = kUnset32;
    sound = kUnset32;
    colour = kUnset8;
    brightness = 0;
    source_kind = 0;
    return this;
}

// 0x543880: Fills in a map effect record (type, position, graphics, timing; exact meaning of the fields unknown) before
// it is added to the effect table.
s3re::game::layout::MapEffect* layout::MapEffect::Construct(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3,
                                                            std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                                            std::uint32_t a7, std::uint32_t a8, std::uint32_t a9,
                                                            std::uint32_t a10, std::uint32_t a11, std::uint32_t a12,
                                                            std::uint32_t a13, std::uint32_t a14, std::uint32_t a15,
                                                            std::uint32_t a16, std::uint32_t a17, std::uint32_t a18,
                                                            std::uint32_t a19, std::uint32_t a20) {
    start_tick = a1;
    duration = static_cast<std::int16_t>(a2);
    anim_period = static_cast<std::uint16_t>(a3);
    source_kind = static_cast<std::uint8_t>(a4);
    source_id = static_cast<std::uint16_t>(a5);
    start_x = static_cast<std::int32_t>(a6);
    start_y = static_cast<std::int32_t>(a7);
    end_x = static_cast<std::int32_t>(a8);
    end_y = static_cast<std::int32_t>(a9);
    arc = static_cast<std::int16_t>(a10);
    start_tile_x = a11;
    start_tile_y = a12;
    end_tile_x = a13;
    end_tile_y = a14;
    graphic = a15;
    first_frame = static_cast<std::uint16_t>(a16);
    frame_count = static_cast<std::uint16_t>(a17);
    colour = static_cast<std::uint8_t>(a18);
    brightness = static_cast<std::uint8_t>(a19);
    sound = a20;
    list = 0;
    previous = 0;
    next = 0;
    return this;
}

S3RE_METHOD(0x00543830, layout::MapEffect::DefaultConstruct);
S3RE_METHOD(0x00543880, layout::MapEffect::Construct);

// Puts the record into a list: -1 for a link that stays as it is.

// 0x544290: Links a map effect record into one of the effect table's lists (probably one list per kind or state of
// effect), or updates its links.
std::uint32_t layout::MapEffect::SetLinks(std::uint32_t list, std::uint32_t previous, std::uint32_t next) {
    this->list = list;
    if (previous != kKeepLink) {
        this->previous = previous;
    }
    if (next != kKeepLink) {
        this->next = next;
    }
    return next;
}

S3RE_METHOD(0x00544290, layout::MapEffect::SetLinks);

// The make functions: each fills a record with a fixed mix of its arguments and constants; the first argument is the
// effect's start tick.

namespace {

layout::MapEffect* MakeEffect(MapEffect* self, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                              std::uint32_t a5, std::uint32_t a6, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9,
                              std::uint32_t a10, std::uint32_t a11, std::uint32_t a12, std::uint32_t a13,
                              std::uint32_t a14, std::uint32_t a15, std::uint32_t a16, std::uint32_t a17,
                              std::uint32_t a18, std::uint32_t a19, std::uint32_t a20) {
    MapEffect temporary;  // its padding stays uninitialized (no part of the determinism trace)
    temporary.Construct(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20);
    std::memcpy(self, &temporary, sizeof(MapEffect));
    return self;
}

}  // namespace

// 0x543930: Builds a map effect record of one kind (probably one kind of visual effect; meaning of the fixed values
// unknown) in place.
layout::MapEffect* MapEffect_Make_543930(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1,
                                         std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5) {
    return MakeEffect(self, tick, a0, a0, 0u, 0u, a1, a2, a1, a2, 0u, a3, a4, a3, a4, a5, 0u, a0, kUnset8, 0u,
                      kUnset32);
}

S3RE_FUNCTION(0x00543930, MapEffect_Make_543930);

// 0x5439a0: Builds a map effect record of one kind (probably one kind of visual effect; meaning of the fixed values
// unknown) in place.
layout::MapEffect* MapEffect_Make_5439a0(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1,
                                         std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                         std::uint32_t a6) {
    return MakeEffect(self, tick, a0, a0, 0u, 0u, a1, a2, a1, a2, 0u, a3, a4, a3, a4, a5, 0u, a0, a6, 0u, kUnset32);
}

S3RE_FUNCTION(0x005439a0, MapEffect_Make_5439a0);

// 0x543a10: Builds a map effect record of one kind (probably one kind of visual effect; meaning of the fixed values
// unknown) in place.
layout::MapEffect* MapEffect_Make_543a10(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1,
                                         std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                         std::uint32_t a6, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9) {
    return MakeEffect(self, tick, a0, a9, 0u, 0u, a1, a2, a3, a4, 0u, a5, a6, a5, a6, a7, a8, a9, kUnset8, 0u,
                      kUnset32);
}

S3RE_FUNCTION(0x00543a10, MapEffect_Make_543a10);

// 0x543aa0: Builds a map effect record of one kind (probably one kind of visual effect; meaning of the fixed values
// unknown) in place.
layout::MapEffect* MapEffect_Make_543aa0(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1,
                                         std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                         std::uint32_t a6, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9,
                                         std::uint32_t a10, std::uint32_t a11, std::uint32_t a12) {
    return MakeEffect(self, tick, a0, a12, 0u, 0u, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, kUnset8, 0u,
                      kUnset32);
}

S3RE_FUNCTION(0x00543aa0, MapEffect_Make_543aa0);

// 0x543b40: Builds a map effect record of one kind (probably one kind of visual effect; meaning of the fixed values
// unknown) in place.
layout::MapEffect* MapEffect_Make_543b40(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1,
                                         std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                         std::uint32_t a6, std::uint32_t a7) {
    return MakeEffect(self, a1, a2, a2, tick, a0, a3, a4, a3, a4, 0u, a5, a6, a5, a6, a7, 0u, a2, kUnset8, 0u,
                      kUnset32);
}

S3RE_FUNCTION(0x00543b40, MapEffect_Make_543b40);

// 0x543bc0: Builds a map effect record of one kind (probably one kind of visual effect; meaning of the fixed values
// unknown) in place.
layout::MapEffect* MapEffect_Make_543bc0(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1,
                                         std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                         std::uint32_t a6, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9) {
    return MakeEffect(self, a1, a2, a9, tick, a0, a3, a4, a3, a4, 0u, a5, a6, a5, a6, a7, a8, a9, kUnset8, 0u,
                      kUnset32);
}

S3RE_FUNCTION(0x00543bc0, MapEffect_Make_543bc0);

// 0x543c40: Builds a map effect record of one kind (probably one kind of visual effect; meaning of the fixed values
// unknown) in place.
layout::MapEffect* MapEffect_Make_543c40(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1,
                                         std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                         std::uint32_t a6, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9,
                                         std::uint32_t a10, std::uint32_t a11) {
    return MakeEffect(self, tick, a0, a11, 0u, 0u, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, 0u, a11, kUnset8, 0u,
                      kUnset32);
}

S3RE_FUNCTION(0x00543c40, MapEffect_Make_543c40);

// 0x543ce0: Builds a map effect record of one kind (probably one kind of visual effect; meaning of the fixed values
// unknown) in place.
layout::MapEffect* MapEffect_Make_543ce0(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1,
                                         std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                         std::uint32_t a6, std::uint32_t a7, std::uint32_t a8) {
    return MakeEffect(self, a1, a2, a8, tick, a0, a3, a4, a3, a4, 0u, a5, a6, a5, a6, a7, 0u, a8, kUnset8, 0u,
                      kUnset32);
}

S3RE_FUNCTION(0x00543ce0, MapEffect_Make_543ce0);

// 0x543d60: Builds a map effect record of one kind (probably one kind of visual effect; meaning of the fixed values
// unknown) in place.
layout::MapEffect* MapEffect_Make_543d60(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1,
                                         std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                         std::uint32_t a6, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9) {
    return MakeEffect(self, a1, a2, a3, tick, a0, a4, a5, a4, a5, 0u, a6, a7, a6, a7, a8, 0u, a9, kUnset8, 0u,
                      kUnset32);
}

S3RE_FUNCTION(0x00543d60, MapEffect_Make_543d60);

// 0x543df0: Builds a map effect record of one kind (probably one kind of visual effect; meaning of the fixed values
// unknown) in place.
layout::MapEffect* MapEffect_Make_543df0(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1,
                                         std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                         std::uint32_t a6, std::uint32_t a7, std::uint32_t a8, std::uint32_t a9,
                                         std::uint32_t a10) {
    return MakeEffect(self, a1, a2, a3, tick, a0, a4, a5, a4, a5, 0u, a6, a7, a6, a7, a8, a9, a10, kUnset8, 0u,
                      kUnset32);
}

S3RE_FUNCTION(0x00543df0, MapEffect_Make_543df0);

// 0x543e80: Builds a map effect record of one kind (probably one kind of visual effect; meaning of the fixed values
// unknown) in place.
layout::MapEffect* MapEffect_Make_543e80(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1,
                                         std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                         std::uint32_t a6) {
    return MakeEffect(self, tick, a0, a0, 0u, 0u, a1, a2, a1, a2, 0u, a3, a4, a3, a4, a5, 0u, a0, kUnset8, a6,
                      kUnset32);
}

S3RE_FUNCTION(0x00543e80, MapEffect_Make_543e80);

// 0x543ef0: Builds a map effect record of one kind (probably one kind of visual effect; meaning of the fixed values
// unknown) in place.
layout::MapEffect* MapEffect_Make_543ef0(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1,
                                         std::uint32_t a2, std::uint32_t a3, std::uint32_t a4, std::uint32_t a5,
                                         std::uint32_t a6, std::uint32_t a7) {
    return MakeEffect(self, tick, a0, a1, 0u, 0u, a2, a3, a2, a3, 0u, a4, a5, a4, a5, a6, 0u, a7, kUnset8, 0u,
                      kUnset32);
}

S3RE_FUNCTION(0x00543ef0, MapEffect_Make_543ef0);

// 0x543f70: Builds a map effect record of one kind (probably one kind of visual effect; meaning of the fixed values
// unknown) in place.
layout::MapEffect* MapEffect_Make_543f70(MapEffect* self, std::uint32_t tick, std::uint32_t a0, std::uint32_t a1,
                                         std::uint32_t a2) {
    return MakeEffect(self, tick, kUnset32, 1u, 0u, 0u, a0, a1, a0, a1, 0u, 0u, 0u, 0u, 0u, kUnset32, 0u, 0u, kUnset8,
                      0u, a2);
}

S3RE_FUNCTION(0x00543f70, MapEffect_Make_543f70);

// An effect moves in a straight line from its start to its end position; arc_height (if not 0) lifts it, highest halfway.

namespace {

// The effect table's grid: blocks of 256 x 256 pixels, each with a list of
// the effects that end in it.
constexpr std::int32_t kBlockPixels = 256;
constexpr std::uint32_t kTileWidthPixels = 24;
constexpr std::uint32_t kTileHeightPixels = 9;

// The number of blocks that cover `pixels` (> 0).
std::int32_t BlocksFor(std::int32_t pixels) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(pixels) - 1) / kBlockPixels + 1;
}

// (a * b) / c with the 32-bit wrap-around of imul and a signed idiv.
std::int32_t MulDiv32(std::int32_t a, std::int32_t b, std::int32_t c) {
    const auto product = static_cast<std::int32_t>(static_cast<std::uint32_t>(a) * static_cast<std::uint32_t>(b));
    return product / c;
}

}  // namespace

S3RE_METHOD(0x00544210, layout::MapEffect::PositionAt);

// 0x544210: Where a moving map effect is at a given tick. The outputs may alias the record: every field is read again after a
// store.
void layout::MapEffect::PositionAt(std::int32_t tick, std::int32_t* x, std::int32_t* y) {
    const auto elapsed = [&]() { return static_cast<std::int32_t>(static_cast<std::uint32_t>(tick) - start_tick); };
    const std::int32_t x0 = start_x;
    *x = static_cast<std::int32_t>(
        static_cast<std::uint32_t>(
            MulDiv32(static_cast<std::int32_t>(static_cast<std::uint32_t>(end_x) - static_cast<std::uint32_t>(x0)),
                     elapsed(), this->duration)) +
        static_cast<std::uint32_t>(x0));
    const std::int32_t y0 = start_y;
    std::int32_t yy = static_cast<std::int32_t>(
        static_cast<std::uint32_t>(
            MulDiv32(static_cast<std::int32_t>(static_cast<std::uint32_t>(end_y) - static_cast<std::uint32_t>(y0)),
                     elapsed(), this->duration)) +
        static_cast<std::uint32_t>(y0));
    *y = yy;
    const std::int16_t arc = this->arc;
    if (arc != 0) {
        const std::int32_t duration = this->duration;
        const std::uint32_t start = start_tick;
        std::int32_t a = static_cast<std::int32_t>(static_cast<std::uint32_t>(tick) - start);
        const std::int32_t b =
            static_cast<std::int32_t>(static_cast<std::uint32_t>(duration) - static_cast<std::uint32_t>(tick) + start);
        if (a >= b) {
            a = b;
        }
        const std::uint32_t product = static_cast<std::uint32_t>(arc) * static_cast<std::uint32_t>(a) * 2u;
        yy = static_cast<std::int32_t>(static_cast<std::uint32_t>(yy) -
                                       static_cast<std::uint32_t>(static_cast<std::int32_t>(product) / duration));
        *y = yy;
    }
}

S3RE_METHOD(0x00544320, layout::MapEffectTable::SetMapSize);

// 0x544320: Sets up the map effect table's grid of 256-pixel blocks for the map size at the start of a game (probably
// to find the effects to draw). `a` is the map size in tiles, `b` a margin (200 at the only call).
void layout::MapEffectTable::SetMapSize(std::int32_t a, std::int32_t b) {
    const auto ua = static_cast<std::uint32_t>(a), ub = static_cast<std::uint32_t>(b);
    // The map's size in pixels (24 per tile across, 9 down) plus twice the margin.
    const auto width = static_cast<std::int32_t>(kTileWidthPixels * ua + 2 * ub);
    const auto height = static_cast<std::int32_t>(kTileHeightPixels * ua + 2 * ub);
    this->width = width;
    this->height = height;
    const std::int32_t blocksX = BlocksFor(width);
    blocks_x = blocksX;
    const std::int32_t blocksY = BlocksFor(height);
    blocks_y = blocksY;
    // Meaning of the sixteenth unknown.
    const std::int32_t cells =
        static_cast<std::int32_t>(static_cast<std::uint32_t>(blocksY) * static_cast<std::uint32_t>(blocksX)) / 16;
    block_count_16 = cells;
}

// Adding effects to the table. Records 1..4999 are used (a record is free while its start tick is 0); a cell's list is found by
// its number, by * blocks_x + bx + 1.

namespace {

constexpr std::size_t kEffectSlots = sizeof(MapEffectTable::records) / sizeof(MapEffect);  // 5000

}  // namespace

S3RE_METHOD(0x00545ee0, layout::MapEffectTable::FindFreeSlot);

// 0x545ee0: Finds a free record in the map effect table (reusing freed ones first); 0 when all 4999 are taken.
std::uint32_t layout::MapEffectTable::FindFreeSlot() {
    const std::int32_t used = slots_used;
    std::int32_t slot = 1;  // slot 0 is never used
    for (; slot <= used; ++slot) {
        if (records[slot].start_tick == 0) {  // a free record
            return static_cast<std::uint32_t>(slot);
        }
    }
    slot = used + 1;
    if (slot < static_cast<std::int32_t>(kEffectSlots)) {
        slots_used = slot;
        return static_cast<std::uint32_t>(slot);
    }
    DebugLog(texts::kEffectOverflow);
    return 0;
}

S3RE_METHOD(0x00545eb0, layout::MapEffectTable::CellOfPosition);

// 0x545eb0: The 256x256-pixel block of the map that a position (in pixels) falls into; each block keeps a list of the
// effects in it (probably so the drawing only visits the effects on screen).
std::int32_t layout::MapEffectTable::CellOfPosition(std::int32_t x, std::int32_t y) {
    // Cells count from 1 (cell 0 is not used).
    const std::uint32_t row = static_cast<std::uint32_t>(y / kBlockPixels) * static_cast<std::uint32_t>(blocks_x);
    return static_cast<std::int32_t>(row + static_cast<std::uint32_t>(x / kBlockPixels) + 1);
}

S3RE_METHOD(0x00545df0, layout::MapEffectTable::LinkIntoCell);

// 0x545df0: Puts an effect record at the front of its block's list. Slots and cells are not range-checked.
std::uint32_t layout::MapEffectTable::LinkIntoCell(std::uint32_t cell, std::uint32_t slot) {
    MapEffect* record = &records[slot];
    record->SetLinks(cell, 0, cell_heads[cell]);
    std::uint32_t result = record->next;
    if (result != 0) {
        result = records[result].SetLinks(cell, slot, kKeepLink);
    }
    cell_heads[cell] = slot;
    return result;
}

S3RE_METHOD(0x005445e0, layout::MapEffectTable::Add);

// 0x5445e0: Adds a map effect (probably a visual effect such as smoke or a spell) to the table and to the list of its
// map block; dropped when the table is full.
std::uint32_t layout::MapEffectTable::Add(const MapEffect* effect) {
    const std::uint32_t slot = FindFreeSlot();
    if (slot == 0) {
        return 0;
    }
    std::memcpy(&records[slot], effect, sizeof(MapEffect));
    const std::int32_t cell = CellOfPosition(effect->end_x, effect->end_y);
    return LinkIntoCell(static_cast<std::uint32_t>(cell), slot);
}

S3RE_METHOD(0x005450d0, layout::MapEffectTable::Spawn_5450d0);

// 0x5450d0: Adds one map effect of a fixed kind (35 ticks, graphics
// 0x30001; meaning unknown).
void layout::MapEffectTable::Spawn_5450d0(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                                          std::uint32_t a5) {
    MapEffect effect;
    MapEffect_Make_543ef0(&effect, a1, /*duration*/ 35, /*+0x06*/ 10, a2, a3, a4, a5, /*+0x2c*/ 0x30001,
                          /*+0x32*/ 2);
    this->Add(&effect);
}

S3RE_METHOD(0x00545120, layout::MapEffectTable::Spawn_545120);

// 0x545120: Adds one stationary map effect with the value 24 (0x18; record
// +0x34, meaning unknown) at a position.
void layout::MapEffectTable::Spawn_545120(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t,
                                          std::uint32_t) {
    MapEffect effect;
    MapEffect_Make_543f70(&effect, a1, a2, a3, /*+0x34*/ 24);
    this->Add(&effect);
}

namespace {

// 0x544f20 / MapEffects::Spawn_545070: a 16-tick flight from (a2, a3) to (a4, a5 + 5) and a stationary effect at the
// start; they differ only in the latter's value `kind` (record +0x34).
std::uint32_t SpawnPair(MapEffectTable* self, std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                        std::uint32_t a5, std::uint32_t kind) {
    MapEffect effect;
    MapEffect_Make_543930(&effect, a1, /*duration*/ 16, a2, a3, a4, a5 + 5, /*+0x2c*/ 0xd0026);
    self->Add(&effect);
    MapEffect_Make_543f70(&effect, a1, a2, a3, kind);
    return self->Add(&effect);
}

}  // namespace

S3RE_METHOD(0x00544f20, layout::MapEffectTable::Spawn_544f20);

// 0x544f20: Adds a moving effect (graphics 0xd0026) plus a stationary one with the value 93 (0x5d) at the start
// (probably a projectile and its launch effect).
void layout::MapEffectTable::Spawn_544f20(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                                          std::uint32_t a5) {
    SpawnPair(this, a1, a2, a3, a4, a5, 93);
}

S3RE_METHOD(0x00545070, layout::MapEffectTable::Spawn_545070);

// 0x545070: The same pair of effects as MapEffects::Spawn_544f20 with the value 99 (0x63) for the stationary one.
void layout::MapEffectTable::Spawn_545070(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                                          std::uint32_t a5) {
    SpawnPair(this, a1, a2, a3, a4, a5, 99);
}

S3RE_METHOD(0x00544f80, layout::MapEffectTable::Spawn_544f80);

// 0x544f80: Adds four staggered effects (graphics 0xd0031) around a position plus a stationary one with the value 93
// (0x5d) (probably a burst of sparks or smoke).
void layout::MapEffectTable::Spawn_544f80(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                                          std::uint32_t a5) {
    struct Burst {
        std::uint32_t delay;  // ticks after a1
        std::int32_t dx, dy;  // pixels from (a2, a3)
    };
    static constexpr Burst kBursts[4] = {{0, 10, -5}, {7, -2, 20}, {1, 0, 0}, {5, 20, 5}};
    MapEffect effect;
    for (const Burst& burst : kBursts) {
        MapEffect_Make_543930(&effect, a1 + burst.delay, /*duration*/ 9, a2 + static_cast<std::uint32_t>(burst.dx),
                              a3 + static_cast<std::uint32_t>(burst.dy), a4, a5, /*+0x2c*/ 0xd0031);
        this->Add(&effect);
    }
    MapEffect_Make_543f70(&effect, a1, a2, a3, /*+0x34*/ 93);
    this->Add(&effect);
}

S3RE_METHOD(0x00544dc0, layout::MapEffectTable::Spawn_544dc0);

// 0x544dc0: Adds one effect whose graphics and offsets depend on a variant 0..3 (probably a direction or a race).
void layout::MapEffectTable::Spawn_544dc0(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t a4,
                                          std::uint32_t a5, std::uint32_t a6, std::uint32_t a7) {
    static constexpr std::uint32_t kGraphics[4] = {0xd000f, 0x170016, 0x210015, 0x2b0014};
    const std::uint32_t* offsets0 = g_spawnOffsetsX;
    const std::uint32_t* offsets1 = g_spawnOffsetsY;
    MapEffect effect;
    MapEffect_Make_543ce0(&effect, 0, a3, offsets0[a2] + a1, offsets1[a2], a4, a5, a6, a7, kGraphics[a2],
                          /*+0x32*/ 12);
    this->Add(&effect);
}

S3RE_METHOD(0x00544e70, layout::MapEffectTable::Spawn_544e70);

// Adds a moving effect of 22 ticks and a stationary one; variant
// 3 (probably the Amazons) uses other graphics (0x2a0012, value 113) than
// the rest (0xc0012, 35).
std::uint32_t layout::MapEffectTable::Spawn_544e70(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3,
                                                   std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                                   std::uint32_t a7) {
    const bool three = static_cast<std::uint8_t>(a7) == 3;
    MapEffect effect;
    MapEffect_Make_5439a0(&effect, a1, /*duration*/ 22, a2, a3, a4, a5,
                          /*+0x2c*/ three ? 0x2a0012u : 0xc0012u, a6);
    this->Add(&effect);
    MapEffect_Make_543f70(&effect, a1, a2, a3, /*+0x34*/ three ? 113u : 35u);
    return this->Add(&effect);
}

S3RE_METHOD(0x00545860, layout::MapEffectTable::Spawn_545860);

// 0x545860: Adds three stationary effects with the value 112 (0x70) at one position, starting 20 ticks apart (probably
// a repeating animation). Returns 60 (probably the total duration).
std::uint32_t layout::MapEffectTable::Spawn_545860(std::uint32_t a1, std::uint32_t a2, std::uint32_t a3, std::uint32_t,
                                                   std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t,
                                                   std::uint32_t) {
    constexpr std::uint32_t kRepeats = 3;
    constexpr std::uint32_t kInterval = 20;  // ticks
    MapEffect effect;
    for (std::uint32_t n = 0; n < kRepeats; ++n) {
        MapEffect_Make_543f70(&effect, a1 + kInterval * n, a2, a3, /*+0x34*/ 112);
        this->Add(&effect);
    }
    return kRepeats * kInterval;
}

}  // namespace s3re::game
