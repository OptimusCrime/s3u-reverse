#pragma once

#include "game/ai/ai_layout.h"
// What ai_work_areas.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>
#include <optional>

namespace s3re::game {

std::optional<ai::SitePlace> AI_FindWaterworksWorkArea(const layout::Building& building);
bool AI_HasSameTypeWorkAreaNear(std::uint32_t skip, std::uint8_t type, std::uint8_t player, std::uint16_t x,
                                std::uint16_t y);

}  // namespace s3re::game
