#pragma once

// What ai_battle_spells.cpp offers the other files.

#include "game/ai/ai_layout.h"

#include <cstdint>

namespace s3re::game {

void AI_CastBattleSpells(ai::AiGroupOrders* self, std::uint32_t player);

}  // namespace s3re::game
