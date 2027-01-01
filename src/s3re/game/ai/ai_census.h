#pragma once

// What ai_census.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t AI_StartPositionWalkRegion(std::uint32_t player);
std::uint32_t AI_Census_CountBuildings(ai::AiAgentData* self);
ai::AiAgentData* AI_Census_ComputeTeamStrength(ai::AiAgentData* self);
ai::AiAgentData* AI_Census_Construct(ai::AiAgentData* self);

}  // namespace s3re::game
