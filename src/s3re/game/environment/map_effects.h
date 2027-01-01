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
EffectPlace EffectPlaceOf(CGameData* world, std::uint32_t x, std::uint32_t y);

// A graphics id: GFX file << 16 | sequence.
constexpr std::uint32_t EffectGraphic(std::uint32_t file, std::uint32_t sequence) { return file << 16 | sequence; }

// A picture that stays where it is for `duration` ticks and shows a new frame every tick.
layout::MapEffect EffectPicture(std::uint32_t tick, std::uint32_t duration, const EffectPlace& place,
                                std::uint32_t graphic);
// Only a sound, no picture.
layout::MapEffect EffectSound(std::uint32_t tick, const EffectPlace& place, std::uint32_t sound);

// Shows the frames first .. first + count - 1, all of them once every `period` ticks.
void SetEffectFrames(layout::MapEffect& effect, std::uint32_t first, std::uint32_t count, std::uint32_t period);
inline void SetEffectFrames(layout::MapEffect& effect, std::uint32_t first, std::uint32_t count) {
    SetEffectFrames(effect, first, count, count);
}
// The effect moves from its place to `end` over its duration; `arc`: how high it rises on the way.
void SetEffectEnd(layout::MapEffect& effect, const EffectPlace& end, std::uint32_t arc = 0);

}  // namespace s3re::game
