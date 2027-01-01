#pragma once

// What ai_area_records.cpp offers the other files.

#include "game/ai/ai_layout.h"

#include <cstdint>

namespace s3re::game {

std::shared_ptr<ai::AiLandEvaluation> AI_CEvaLand_Acquire();
std::uint32_t AI_IsForceProduction(std::uint32_t player, std::uint32_t area);
void AI_CEvaLand_ResetGlobals();

}  // namespace s3re::game
