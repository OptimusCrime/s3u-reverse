#pragma once

// The map effects (smoke, arrows, the lights of a spell, sounds at a place): how a record is made. They are added to
// world->map_effects (layout::MapEffectTable).

#include "game/layout.h"
#include "game/world.h"

#include <cstdint>

namespace s3re::game {

using layout::EffectPlace;
using layout::WorkshopFire;

// The place of a tile.
EffectPlace EffectPlaceOf(CGameData* world, int x, int y);

// A graphics id: GFX file << 16 | sequence.
constexpr std::uint32_t EffectGraphic(int file, int sequence) { return file << 16 | sequence; }

// A picture that stays where it is for `duration` ticks and shows a new frame every tick.
layout::MapEffect EffectPicture(std::uint32_t tick, int duration, const EffectPlace& place, std::uint32_t graphic);
// Only a sound, no picture.
layout::MapEffect EffectSound(std::uint32_t tick, const EffectPlace& place, int sound);

// Shows the frames first .. first + count - 1, all of them once every `period` ticks.
void SetEffectFrames(layout::MapEffect& effect, int first, int count, int period);
inline void SetEffectFrames(layout::MapEffect& effect, int first, int count) {
    SetEffectFrames(effect, first, count, count);
}
// The effect moves from its place to `end` over its duration; `arc`: how high it rises on the way.
void SetEffectEnd(layout::MapEffect& effect, const EffectPlace& end, int arc = 0);

// Shows a picture or plays a sound at a tile.
inline void ShowPicture(CGameData* world, std::uint32_t tick, int duration, int x, int y, int graphic) {
    world->map_effects.Add(EffectPicture(tick, duration, EffectPlaceOf(world, x, y), graphic));
}
inline void PlaySoundAt(CGameData* world, std::uint32_t tick, int x, int y, int sound) {
    world->map_effects.Add(EffectSound(tick, EffectPlaceOf(world, x, y), sound));
}

}  // namespace s3re::game
