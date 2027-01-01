#pragma once

// What ai_census_settlers.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t AI_Census_CountSettlers(ai::AiAgentData* self);

}  // namespace s3re::game
