#pragma once

// What ai_work_areas.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t AI_FindWaterworksWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);
std::uint32_t AI_HasSameTypeWorkAreaNear(std::uint32_t skip, const std::uint8_t* type, const std::uint8_t* player,
                                         const std::uint16_t* x, const std::uint16_t* y);

}  // namespace s3re::game
