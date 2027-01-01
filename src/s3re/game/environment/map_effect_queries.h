#pragma once

// What map_effect_queries.cpp offers the other files.

#include "game/class_types.h"
#include "game/graphics/draw_data_layout.h"
#include "game/layout.h"

#include <cstdint>

namespace s3re::game {

std::int32_t MapEffects_CollectVisible(layout::MapEffectTable* self, CGameData* world, std::int32_t tick,
                                       std::int32_t left, std::int32_t top, std::int32_t right, std::int32_t bottom,
                                       DrawExtraSprite* out, std::int32_t max);
layout::MapEffectTable* MapEffects_Construct(layout::MapEffectTable* self);

}  // namespace s3re::game
