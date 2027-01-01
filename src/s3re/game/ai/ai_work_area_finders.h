#pragma once

// What ai_work_area_finders.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t AI_FindWoodcutterWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);
std::uint32_t AI_FindFarmWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);
std::uint32_t AI_FindFisheryWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);
std::uint32_t AI_FindRiceFarmWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);
std::uint32_t AI_FindVineyardWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);
std::uint32_t AI_FindStonecutterWorkArea(const layout::Building* building, std::uint16_t* x, std::uint16_t* y);

}  // namespace s3re::game
