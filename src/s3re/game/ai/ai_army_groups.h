#pragma once

// What ai_army_groups.cpp offers the other files.

#include "game/ai/ai_layout.h"
#include "game/class_types.h"

namespace s3re::game {

ai::AiGroupOrders* AI_Army_Army(ai::AiGroupOrders* self);
ai::AiArmyState* AI_ArmyState_ArmyState(ai::AiArmyState* self);

}  // namespace s3re::game
