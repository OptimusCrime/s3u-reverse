#pragma once

// What ai_economy_snapshot.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t AI_AreaPopulation(const std::uint16_t* area);
std::uint32_t T_ECONOMY_AGENT_TakeAreaSnapshot(ai::EconomyAgent* agent);

}  // namespace s3re::game
