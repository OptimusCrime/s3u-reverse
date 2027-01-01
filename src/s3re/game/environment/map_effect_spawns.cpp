// Map effects made by settler jobs and soldiers, and the removal of effects (the table: map_effects.cpp).
//
// A flight takes (distance * K) ticks, its arc is (dx*dx + 4*dy*dy) / 12000 (or / 1500) high.

#include "game/environment/map_effects.h"
#include "game/enums/races.h"
#include "game/layout.h"
#include "game/tables.h"
#include "msvc6/truncate.h"
#include "registration.h"

#include <cmath>
#include <cstddef>
#include <cstdint>

namespace s3re::game {

using layout::MapEffect;
using layout::MapEffectTable;

namespace {

// MapEffect::SetLinks: -1 keeps a link as it is.
constexpr std::uint32_t kKeepLink = 0xffffffffu;
// RemoveMatching: x or y -1 means "anywhere" (all records are searched).
constexpr std::uint32_t kAnyPosition = 0xffffffffu;

// The graphics of the effects made here.
constexpr std::uint32_t kArrow = EffectGraphic(1, 100);        // + 0..5 by direction
constexpr std::uint32_t kBallistaShot = EffectGraphic(22, 8);  // + 0..5 by direction
constexpr std::uint32_t kCatapultShot = EffectGraphic(12, 8);
constexpr std::uint32_t kCannonShot = EffectGraphic(32, 8);
constexpr std::uint32_t kImpact = EffectGraphic(13, 49);  // where a shot lands
constexpr std::uint32_t kSmoke =
    EffectGraphic(13, 42);  // from a chimney: frames 0..5 it appears, 6..29 it rises, 30..35 it fades
constexpr std::uint32_t kForge = EffectGraphic(13, 43);  // a smith's fire

// Arc height = (dx*dx + 4*dy*dy) / divisor: a flat arc for arrows and most shots, a high one for the catapult's.
constexpr std::int32_t kFlatArcDivisor = 12000;
constexpr std::int32_t kHighArcDivisor = 1500;

// Signed division by 256 rounding towards zero of a product that wraps in 32 bits.
std::uint32_t Div256(std::uint32_t product) {
    return static_cast<std::uint32_t>(static_cast<std::int32_t>(product) / 256);
}

// |v| (INT_MIN stays INT_MIN).
std::uint32_t Abs(std::uint32_t v) { return static_cast<std::int32_t>(v) < 0 ? 0u - v : v; }

// _ftol(sqrt((double)(int32)squares) * factor), factor read from S3.EXE's data.
std::uint32_t FlightTime(std::uint32_t squares, const double& factorInData) {
    const double factor = factorInData;
    return static_cast<std::uint32_t>(
        msvc6::Truncated(std::sqrt(static_cast<double>(static_cast<std::int32_t>(squares))) * factor));
}

struct Flight {
    std::uint32_t dx, dy;
    std::uint32_t squares;  // dx*dx + dy*dy
    std::uint32_t arc;      // (dx*dx + 4*dy*dy) / divisor (signed)
    std::uint32_t time;     // FlightTime
};

Flight MakeFlight(const EffectPlace& from, const EffectPlace& to, std::int32_t divisor, const double& factor) {
    Flight f{};
    f.dx = to.screen_x - from.screen_x;
    f.dy = to.screen_y - from.screen_y;
    f.squares = f.dx * f.dx + f.dy * f.dy;
    f.arc = static_cast<std::uint32_t>(static_cast<std::int32_t>(f.dx * f.dx + 4 * (f.dy * f.dy)) / divisor);
    f.time = FlightTime(f.squares, factor);
    return f;
}

// The graphics id of a flight by direction: `base` + 0..5.
std::uint32_t DirectionGraphics(const Flight& f, std::uint32_t base) {
    const std::uint32_t adx = Abs(f.dx), twice = Abs(f.dy) + Abs(f.dy);
    const bool steep = static_cast<std::int32_t>(adx) <= static_cast<std::int32_t>(twice);
    const bool down = static_cast<std::int32_t>(f.dy) > 0;
    if (static_cast<std::int32_t>(f.dx) >= 0) {
        return !steep ? base + 4 : down ? base + 5 : base + 3;
    }
    return !steep ? base + 1 : down ? base + 0 : base + 2;
}

// A point of a flight, in 256ths of the way and raised by `lift` pixels; the tile (for the fog) is the start's.
EffectPlace PointOfFlight(const Flight& f, const EffectPlace& from, std::uint32_t part, std::uint32_t lift) {
    return {Div256(f.dx * part) + from.screen_x, Div256(f.dy * part) - lift + from.screen_y, from.tile_x, from.tile_y};
}

// The three stages of an arrow-like flight: the first quarter of the way, the middle half along the arc, the last
// quarter (in 256ths: 64, 128, 192). Each has its own frame.
void ThreeStages(MapEffectTable& effects, std::uint32_t tick, const Flight& f, std::uint32_t graphic,
                 const EffectPlace& from, const EffectPlace& to) {
    const std::uint32_t lift = Div256(f.arc * 64);
    const EffectPlace first = PointOfFlight(f, from, 64, lift);
    const EffectPlace second = PointOfFlight(f, from, 192, lift);
    const std::uint32_t quarter = Div256(f.time * 64);

    MapEffect rising = EffectPicture(tick, quarter, from, graphic);
    SetEffectEnd(rising, first);
    SetEffectFrames(rising, 0, 1);
    effects.Add(rising);

    MapEffect flying = EffectPicture(tick + quarter, Div256(f.time * 128), first, graphic);
    SetEffectEnd(flying, {second.screen_x, second.screen_y, to.tile_x, to.tile_y}, Div256(f.arc * 196));
    SetEffectFrames(flying, 1, 1);
    effects.Add(flying);

    MapEffect falling = EffectPicture(tick + Div256(f.time * 192), Div256(f.time * 50),
                                      {second.screen_x, second.screen_y, to.tile_x, to.tile_y}, graphic);
    SetEffectEnd(falling, to);
    SetEffectFrames(falling, 2, 1);
    effects.Add(falling);
}

// The sounds of a shot and of its impact, and the impact's picture.
void ShotAndImpact(MapEffectTable& effects, std::uint32_t tick, std::uint32_t time, std::uint32_t shotSound,
                   std::uint32_t impactSound, const EffectPlace& from, const EffectPlace& to) {
    effects.Add(EffectSound(tick, from, shotSound));
    effects.Add(EffectSound(tick + time, to, impactSound));
    EffectPlace impact = to;
    impact.tile_y += 3;
    effects.Add(EffectPicture(tick + time, 9, impact, kImpact));
}

}  // namespace

// 0x543fd0: Empties a map effect record when its effect is removed (all fields back to "unused").
void layout::MapEffect::Reset() {
    *this = MapEffect{};
    graphic = 0xffffffffu;
    colour = 0xff;
    brightness = 0xff;
    sound = 0xffffffffu;
}

// 0x545e40: Takes a map effect out of the list of its map block (before the record is freed).
void layout::MapEffectTable::Unlink(std::uint32_t slot) {
    MapEffect& record = records[slot];
    const std::uint32_t previous = record.previous;
    const std::uint32_t next = record.next;
    const std::uint32_t list = record.list;
    if (previous != 0) {
        records[previous].SetLinks(list, kKeepLink, next);
    } else {
        cell_heads[list] = next;
    }
    if (record.next != 0) {
        records[record.next].SetLinks(list, record.previous, kKeepLink);
    }
    record.SetLinks(0, 0, 0);
}

// 0x545c80: Removes the map effects that belong to something that goes away (matched by kind and id, probably a
// building being crushed), looking only near its position when one is given.
void layout::MapEffectTable::RemoveMatching(std::uint32_t kind, std::uint32_t id, std::uint32_t x, std::uint32_t y) {
    auto matches = [&](const MapEffect& r) {
        return r.source_kind == kind &&
               static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(r.source_id))) == id;
    };
    if (x != kAnyPosition && y != kAnyPosition) {
        const std::int32_t cell = CellOfPosition(static_cast<std::int32_t>(x), static_cast<std::int32_t>(y));
        std::uint32_t slot = cell_heads[cell];
        while (slot != 0) {
            MapEffect& record = records[slot];
            const std::uint32_t next = record.next;
            if (matches(record)) {
                this->Unlink(slot);
                record.Reset();
            }
            slot = next;
        }
        return;
    }
    for (std::int32_t slot = 0; slot <= slots_used; ++slot) {
        MapEffect& record = records[slot];
        if (matches(record)) {
            this->Unlink(static_cast<std::uint32_t>(slot));
            record.Reset();
        }
    }
}

// 0x545150: An arrow flies from a bowman to its target, 10 ticks from now, in three stages.
void layout::MapEffectTable::SpawnArrow(std::uint32_t tick, const EffectPlace& from, const EffectPlace& to) {
    const Flight f = MakeFlight(from, to, kFlatArcDivisor, g_flightFactor05);
    ThreeStages(*this, tick + 10, f, DirectionGraphics(f, kArrow), from, to);
}

// 0x5453f0: An Egyptian ballista's shot, in three stages, with the sounds and the impact. Returns when it lands, in
// ticks from now.
std::uint32_t layout::MapEffectTable::SpawnBallistaShot(std::uint32_t tick, const EffectPlace& from,
                                                        const EffectPlace& to) {
    constexpr std::uint32_t kDelay = 3;
    const Flight f = MakeFlight(from, to, kFlatArcDivisor, g_flightFactor05);
    ThreeStages(*this, tick + kDelay, f, DirectionGraphics(f, kBallistaShot), from, to);
    ShotAndImpact(*this, tick + kDelay, f.time, 85, 89, from, to);
    return f.time + kDelay;
}

// 0x5458d0: A Roman catapult's shot on a high arc, in three stages, with the sounds and the impact. Returns when it
// lands, in ticks from now.
std::uint32_t layout::MapEffectTable::SpawnCatapultShot(std::uint32_t tick, const EffectPlace& from,
                                                        const EffectPlace& to) {
    constexpr std::uint32_t kDelay = 2;
    constexpr std::uint32_t kFrames = 12;
    const std::uint32_t start = tick + kDelay;
    const Flight f = MakeFlight(from, to, kHighArcDivisor, g_flightFactor0);
    const std::uint32_t lift = Div256(f.arc * 160);
    const EffectPlace first = PointOfFlight(f, from, 64, lift);
    EffectPlace second = PointOfFlight(f, from, 192, lift);
    const std::uint32_t quarter = Div256(f.time * 64);

    MapEffect rising = EffectPicture(start, quarter, from, kCatapultShot);
    SetEffectEnd(rising, first);
    SetEffectFrames(rising, 0, kFrames);
    Add(rising);

    second.tile_x = to.tile_x;
    second.tile_y = to.tile_y;
    MapEffect flying = EffectPicture(start + quarter, Div256(f.time * 128), first, kCatapultShot);
    SetEffectEnd(flying, second, Div256(f.arc * 80));
    SetEffectFrames(flying, 0, kFrames);
    Add(flying);

    MapEffect falling = EffectPicture(start + Div256(f.time * 192), quarter, second, kCatapultShot);
    SetEffectEnd(falling, to);
    SetEffectFrames(falling, 0, kFrames);
    Add(falling);

    ShotAndImpact(*this, start, f.time, 84, 88, from, to);
    return f.time + kDelay;
}

// 0x545730: An Asian cannon's shot in one arc, with the sounds and the impact. Returns when it lands, in ticks from now.
std::uint32_t layout::MapEffectTable::SpawnCannonShot(std::uint32_t tick, const EffectPlace& from,
                                                      const EffectPlace& to) {
    constexpr std::uint32_t kDelay = 8;
    const Flight f = MakeFlight(from, to, kFlatArcDivisor, g_flightFactor2);
    MapEffect ball = EffectPicture(tick + kDelay, f.time, from, kCannonShot);
    SetEffectEnd(ball, to, f.arc);
    SetEffectFrames(ball, 0, 12);
    Add(ball);
    ShotAndImpact(*this, tick + kDelay, f.time, 86, 90, from, to);
    return f.time + kDelay;
}

// 0x545b90: What a race's war machine shoots with. Returns how long it takes, in ticks.
std::uint32_t layout::MapEffectTable::SpawnShot(std::uint32_t tick, Race race, const EffectPlace& from,
                                                const EffectPlace& to) {
    switch (race) {
    case Race::Roman: return SpawnCatapultShot(tick, from, to);
    case Race::Egyptian: return SpawnBallistaShot(tick, from, to);
    case Race::Asian: return SpawnCannonShot(tick, from, to);
    case Race::Amazon: return SpawnGongSounds(tick, from);
    default: return 0;
    }
}

namespace {

// Pixels.
struct Offset {
    std::int32_t x, y;
};

EffectPlace Moved(EffectPlace place, Offset offset) {
    place.screen_x += static_cast<std::uint32_t>(offset.x);
    place.screen_y += static_cast<std::uint32_t>(offset.y);
    return place;
}

// A smelter's furnace by race and metal. Times in ticks.
struct Furnace {
    std::uint32_t graphic;
    std::uint32_t start;       // after the smelter took the coal
    std::uint32_t glow;        // how long its last frame stays
    std::uint32_t smoke_lead;  // how long before `start` the smoke begins
    Offset chimney;
};
constexpr Furnace kFurnaces[4][2] = {
    // iron, gold
    {{EffectGraphic(13, 37), 50, 94, 35, {-38, -70}}, {EffectGraphic(13, 36), 50, 88, 38, {-38, -72}}},
    {{EffectGraphic(23, 37), 70, 90, 41, {-26, -39}}, {EffectGraphic(23, 36), 50, 110, 25, {-27, -42}}},
    {{EffectGraphic(33, 39), 50, 120, 25, {-31, -65}}, {EffectGraphic(33, 38), 50, 102, 36, {-41, -41}}},
    {{EffectGraphic(43, 40), 50, 94, 35, {-24, -82}}, {EffectGraphic(43, 39), 50, 88, 38, {-32, -82}}},
};

// The fire or smoke of a workshop by race and WorkshopFire. Times in ticks.
struct Fire {
    Offset offset;
    std::uint32_t start;
    std::uint32_t duration;
};
constexpr Fire kFires[4][4] = {
    // toolsmith, weaponsmith, baker, charcoal burner (Roman only)
    {{{-37, -14}, 98, 45}, {{-33, -14}, 46, 50}, {{-15, -39}, 200, 120}, {{-17, -37}, 80, 630}},
    {{{-27, -7}, 95, 45}, {{-34, -4}, 15, 40}, {{34, -17}, 248, 120}, {{0, 0}, 0, 0}},
    {{{-29, 2}, 54, 45}, {{-34, -1}, 88, 40}, {{-10, -20}, 219, 120}, {{0, 0}, 0, 0}},
    {{{-43, -17}, 98, 45}, {{-43, -13}, 46, 50}, {{36, -66}, 200, 120}, {{0, 0}, 0, 0}},
};

// Smoke: 6 ticks appearing, then rising over and over, 6 ticks fading.
void AddSmoke(MapEffectTable& effects, std::uint32_t start, std::uint32_t duration, std::uint32_t period,
              std::uint32_t building, const EffectPlace& place) {
    constexpr std::uint32_t kFadeTicks = 6;
    const auto add = [&](std::uint32_t from, std::uint32_t ticks, std::uint32_t firstFrame, std::uint32_t frames,
                         std::uint32_t framePeriod) {
        MapEffect smoke = EffectPicture(from, ticks, place, kSmoke);
        SetEffectFrames(smoke, firstFrame, frames, framePeriod);
        smoke.source_id = static_cast<std::uint16_t>(building);
        effects.Add(smoke);
    };
    add(start, kFadeTicks, 0, 6, 6);
    add(start + kFadeTicks, duration - 2 * kFadeTicks, 6, 24, period);
    add(start + duration - kFadeTicks, kFadeTicks, 30, 6, 6);
}

}  // namespace

// 0x544630: A smelter's furnace is opened, glows and smokes.
void layout::MapEffectTable::SpawnSmelterFurnace(std::uint32_t tick, Race race, bool gold, std::uint32_t building,
                                                 const EffectPlace& place) {
    constexpr std::uint32_t kOpeningTicks = 25;
    const Furnace& furnace = kFurnaces[Value(race)][gold ? 1 : 0];
    const std::uint32_t opening = tick + furnace.start;

    MapEffect door = EffectPicture(opening, kOpeningTicks, place, furnace.graphic);
    door.source_id = static_cast<std::uint16_t>(building);
    Add(door);

    MapEffect glow = EffectPicture(opening + kOpeningTicks, furnace.glow, place, furnace.graphic);
    SetEffectFrames(glow, kOpeningTicks - 1, 1);
    glow.source_id = static_cast<std::uint16_t>(building);
    Add(glow);

    AddSmoke(*this, opening - furnace.smoke_lead, furnace.smoke_lead + kOpeningTicks, 48, building,
             Moved(place, furnace.chimney));
}

// 0x5449f0: The fire of a smith's forge, or the smoke of a baker's oven and a charcoal burner's kiln.
void layout::MapEffectTable::SpawnWorkshopFire(std::uint32_t tick, Race race, WorkshopFire kind, std::uint32_t building,
                                               const EffectPlace& place) {
    const Fire& fire = kFires[Value(race)][Value(kind)];
    const EffectPlace at = Moved(place, fire.offset);
    const std::uint32_t start = tick + fire.start;
    if (kind == WorkshopFire::Toolsmith || kind == WorkshopFire::Weaponsmith) {
        MapEffect forge = EffectPicture(start, fire.duration, at, kForge);
        SetEffectFrames(forge, 0, 40, 80);
        forge.source_id = static_cast<std::uint16_t>(building);
        Add(forge);
        return;
    }
    AddSmoke(*this, start, fire.duration, 72, building, at);
}

S3RE_METHOD(0x00543fd0, layout::MapEffect::Reset);
S3RE_METHOD(0x00545e40, layout::MapEffectTable::Unlink);
S3RE_METHOD(0x00545c80, layout::MapEffectTable::RemoveMatching);
S3RE_METHOD(0x00545150, layout::MapEffectTable::SpawnArrow);
S3RE_METHOD(0x005453f0, layout::MapEffectTable::SpawnBallistaShot);
S3RE_METHOD(0x005458d0, layout::MapEffectTable::SpawnCatapultShot);
S3RE_METHOD(0x00545730, layout::MapEffectTable::SpawnCannonShot);
S3RE_METHOD(0x00545b90, layout::MapEffectTable::SpawnShot);
S3RE_METHOD(0x00544630, layout::MapEffectTable::SpawnSmelterFurnace);
S3RE_METHOD(0x005449f0, layout::MapEffectTable::SpawnWorkshopFire);

}  // namespace s3re::game
