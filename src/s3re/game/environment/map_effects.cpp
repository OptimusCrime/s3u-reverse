// Map effects: smoke, splashes, arrows, sparks, the lights of a spell. The table (world->map_effects) has 5000 records and
// lists of them per 256x256-pixel cell of the map.

#include "game/environment/map_effects.h"
#include "game/debug_log.h"
#include "game/enums/races.h"
#include "game/layout.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"

#include <cstdint>

namespace s3re::game {

using layout::MapEffect;
using layout::MapEffectTable;

namespace {

// "None" in a record: no graphic and no sound, no colour.
constexpr std::uint32_t kUnset32 = 0xffffffffu;
constexpr std::uint8_t kUnset8 = 0xff;
// MapEffect::SetLinks: -1 keeps a link as it is.
constexpr std::uint32_t kKeepLink = 0xffffffffu;

}  // namespace

// 0x543830: Sets up an empty map effect record (probably a visual effect on the map) when the effect table is created.
void layout::MapEffect::DefaultConstruct() {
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
}

S3RE_METHOD(0x00543830, layout::MapEffect::DefaultConstruct);

// 0x544290: Links a map effect record into the list of a map block; -1 leaves a link as it is.
void layout::MapEffect::SetLinks(std::uint32_t list, std::uint32_t previous, std::uint32_t next) {
    this->list = list;
    if (previous != kKeepLink) {
        this->previous = previous;
    }
    if (next != kKeepLink) {
        this->next = next;
    }
}

S3RE_METHOD(0x00544290, layout::MapEffect::SetLinks);

// ---------------------------------------------------------------- making a record

// The original has a function per combination of what can be given; all of them fill in every field (0x543880).
S3RE_METHOD(0x00543880, EffectPicture);
S3RE_METHOD(0x00543930, EffectPicture);
S3RE_METHOD(0x005439a0, EffectPicture);    // + the colour
S3RE_METHOD(0x00543a10, SetEffectEnd);     // + where it moves to, the frames
S3RE_METHOD(0x00543aa0, SetEffectEnd);     // + where it moves to in an arc, the frames
S3RE_METHOD(0x00543b40, EffectPicture);    // + the building it belongs to
S3RE_METHOD(0x00543bc0, SetEffectFrames);  // + the building, the frames
S3RE_METHOD(0x00543c40, SetEffectEnd);     // + where it moves to in an arc, the number of frames
S3RE_METHOD(0x00543ce0, SetEffectFrames);  // + the building, the number of frames
S3RE_METHOD(0x00543d60, SetEffectFrames);  // + the building, the number of frames, the period
S3RE_METHOD(0x00543df0, SetEffectFrames);  // + the building, the frames, the period
S3RE_METHOD(0x00543e80, EffectPicture);    // + the brightness
S3RE_METHOD(0x00543ef0, SetEffectFrames);  // + the number of frames, the period
S3RE_METHOD(0x00543f70, EffectSound);

EffectPlace EffectPlaceOf(CGameData* world, std::uint32_t x, std::uint32_t y) {
    return {world->TileScreenX(x, y), world->TileScreenY(x, y), x, y};
}

MapEffect EffectPicture(std::uint32_t tick, std::uint32_t duration, const EffectPlace& place, std::uint32_t graphic) {
    MapEffect effect{};
    effect.start_tick = tick;
    effect.duration = static_cast<std::int16_t>(duration);
    effect.start_x = static_cast<std::int32_t>(place.screen_x);
    effect.start_y = static_cast<std::int32_t>(place.screen_y);
    effect.start_tile_x = place.tile_x;
    effect.start_tile_y = place.tile_y;
    SetEffectEnd(effect, place);
    effect.graphic = graphic;
    SetEffectFrames(effect, 0, duration);
    effect.colour = kUnset8;
    effect.sound = kUnset32;
    return effect;
}

MapEffect EffectSound(std::uint32_t tick, const EffectPlace& place, std::uint32_t sound) {
    MapEffect effect{};
    effect.start_tick = tick;
    effect.duration = -1;  // not known: until the sound has been played
    effect.anim_period = 1;
    effect.start_x = effect.end_x = static_cast<std::int32_t>(place.screen_x);
    effect.start_y = effect.end_y = static_cast<std::int32_t>(place.screen_y);
    effect.graphic = kUnset32;
    effect.colour = kUnset8;
    effect.sound = sound;
    return effect;
}

void SetEffectFrames(MapEffect& effect, std::uint32_t first, std::uint32_t count, std::uint32_t period) {
    effect.first_frame = static_cast<std::uint16_t>(first);
    effect.frame_count = static_cast<std::uint16_t>(count);
    effect.anim_period = static_cast<std::uint16_t>(period);
}

void SetEffectEnd(MapEffect& effect, const EffectPlace& end, std::uint32_t arc) {
    effect.end_x = static_cast<std::int32_t>(end.screen_x);
    effect.end_y = static_cast<std::int32_t>(end.screen_y);
    effect.end_tile_x = end.tile_x;
    effect.end_tile_y = end.tile_y;
    effect.arc = static_cast<std::int16_t>(arc);
}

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
void layout::MapEffectTable::LinkIntoCell(std::uint32_t cell, std::uint32_t slot) {
    MapEffect& record = records[slot];
    record.SetLinks(cell, 0, cell_heads[cell]);
    if (record.next != 0) {
        records[record.next].SetLinks(cell, slot, kKeepLink);
    }
    cell_heads[cell] = slot;
}

S3RE_METHOD(0x005445e0, layout::MapEffectTable::Add);

// 0x5445e0: Adds a map effect to the table and to the list of the map block it ends in; dropped when the table is full.
void layout::MapEffectTable::Add(const MapEffect& effect) {
    const std::uint32_t slot = FindFreeSlot();
    if (slot == 0) {
        return;
    }
    records[slot] = effect;
    const std::int32_t cell = CellOfPosition(effect.end_x, effect.end_y);
    LinkIntoCell(static_cast<std::uint32_t>(cell), slot);
}

// ---------------------------------------------------------------- effects without a settler

namespace {

// Sounds of these effects (numbers of CSoundData's effects).
constexpr std::uint32_t kSoundGeologistSign = 24;
constexpr std::uint32_t kSoundUnitDies = 35;
constexpr std::uint32_t kSoundCrash = 93;
constexpr std::uint32_t kSoundShipSinks = 99;
constexpr std::uint32_t kSoundGong = 112;
constexpr std::uint32_t kSoundAmazonUnitDies = 113;

constexpr std::uint32_t kDust = EffectGraphic(13, 38);
constexpr std::uint32_t kBurst = EffectGraphic(13, 49);

// A cloud of dust of 16 ticks, its fog five tiles further down, and a sound.
void SpawnDust(MapEffectTable& effects, std::uint32_t tick, const EffectPlace& place, std::uint32_t sound) {
    EffectPlace dust = place;
    dust.tile_y += 5;
    effects.Add(EffectPicture(tick, 16, dust, kDust));
    effects.Add(EffectSound(tick, place, sound));
}

}  // namespace

S3RE_METHOD(0x005450d0, layout::MapEffectTable::SpawnNoticeMarker);
S3RE_METHOD(0x00545120, layout::MapEffectTable::SpawnGeologistSignSound);
S3RE_METHOD(0x00544f20, layout::MapEffectTable::SpawnBuildingCrushed);
S3RE_METHOD(0x00545070, layout::MapEffectTable::SpawnShipSunk);
S3RE_METHOD(0x00544f80, layout::MapEffectTable::SpawnCatapultDestroyed);
S3RE_METHOD(0x00544dc0, layout::MapEffectTable::SpawnMillSails);
S3RE_METHOD(0x00544e70, layout::MapEffectTable::SpawnDyingUnit);
S3RE_METHOD(0x00545860, layout::MapEffectTable::SpawnGongSounds);

// 0x5450d0: The marker where a message took the player: two frames that change every 5 ticks, for 35 ticks.
void layout::MapEffectTable::SpawnNoticeMarker(std::uint32_t tick, const EffectPlace& place) {
    MapEffect marker = EffectPicture(tick, 35, place, EffectGraphic(3, 1));
    SetEffectFrames(marker, 0, 2, 10);
    Add(marker);
}

// 0x545120: The sound of a geologist putting up a sign.
void layout::MapEffectTable::SpawnGeologistSignSound(std::uint32_t tick, const EffectPlace& place) {
    Add(EffectSound(tick, place, kSoundGeologistSign));
}

// 0x544f20: A building is torn down or destroyed.
void layout::MapEffectTable::SpawnBuildingCrushed(std::uint32_t tick, const EffectPlace& place) {
    SpawnDust(*this, tick, place, kSoundCrash);
}

// 0x545070: A ship was hit and sinks.
void layout::MapEffectTable::SpawnShipSunk(std::uint32_t tick, const EffectPlace& place) {
    SpawnDust(*this, tick, place, kSoundShipSinks);
}

// 0x544f80: A catapult was hit and breaks: four bursts around it, one after the other, and a sound.
void layout::MapEffectTable::SpawnCatapultDestroyed(std::uint32_t tick, const EffectPlace& place) {
    struct Burst {
        std::uint32_t delay;  // ticks
        std::int32_t dx, dy;  // pixels from the catapult
    };
    static constexpr Burst kBursts[4] = {{0, 10, -5}, {7, -2, 20}, {1, 0, 0}, {5, 20, 5}};
    for (const Burst& burst : kBursts) {
        EffectPlace at = place;
        at.screen_x += static_cast<std::uint32_t>(burst.dx);
        at.screen_y += static_cast<std::uint32_t>(burst.dy);
        Add(EffectPicture(tick + burst.delay, 9, at, kBurst));
    }
    Add(EffectSound(tick, place, kSoundCrash));
}

// 0x544dc0: The sails of a mill turn while the miller grinds; when they start and for how long depends on the race.
void layout::MapEffectTable::SpawnMillSails(std::uint32_t tick, Race race, std::uint32_t building,
                                            const EffectPlace& place) {
    static constexpr std::uint32_t kSails[4] = {EffectGraphic(13, 15), EffectGraphic(23, 22), EffectGraphic(33, 21),
                                                EffectGraphic(43, 20)};
    const std::uint32_t r = Value(race);
    MapEffect sails = EffectPicture(tick + g_millSailsDelay[r], g_millSailsTicks[r], place, kSails[r]);
    SetEffectFrames(sails, 0, 12);
    sails.source_id = static_cast<std::uint16_t>(building);
    Add(sails);
}

// 0x544e70: A unit without health left disappears (in its player's colour, 22 ticks), with a sound; Amazons have their
// own of both.
void layout::MapEffectTable::SpawnDyingUnit(std::uint32_t tick, const EffectPlace& place, std::uint32_t colour,
                                            Race race) {
    const bool amazon = race == Race::Amazon;
    MapEffect unit = EffectPicture(tick, 22, place, amazon ? EffectGraphic(42, 18) : EffectGraphic(12, 18));
    unit.colour = static_cast<std::uint8_t>(colour);
    Add(unit);
    Add(EffectSound(tick, place, amazon ? kSoundAmazonUnitDies : kSoundUnitDies));
}

// 0x545860: The Amazons' gong is struck three times, every 20 ticks. Returns how long that takes.
std::uint32_t layout::MapEffectTable::SpawnGongSounds(std::uint32_t tick, const EffectPlace& place) {
    constexpr std::uint32_t kStrokes = 3;
    constexpr std::uint32_t kInterval = 20;  // ticks
    for (std::uint32_t n = 0; n < kStrokes; ++n) {
        Add(EffectSound(tick + kInterval * n, place, kSoundGong));
    }
    return kStrokes * kInterval;
}

}  // namespace s3re::game
