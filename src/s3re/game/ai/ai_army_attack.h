#pragma once

// What ai_army_attack.cpp offers the other files.

#include "game/ai/ai_layout.h"
#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

void AI_StartAttack(std::uint32_t player, float ratio);
void AI_RecruitGeologistsAndThieves(ai::AiGroupOrders*);
void AI_ArmyState_TickAttackDelays(ai::AiArmyState* self);

}  // namespace s3re::game
