#pragma once

// What ai_work_area_finders.cpp offers the other files.

#include "game/ai/ai_layout.h"
#include "game/class_types.h"

#include <cstdint>
#include <optional>

namespace s3re::game {

std::optional<ai::SitePlace> AI_FindWoodcutterWorkArea(const layout::Building& building);
std::optional<ai::SitePlace> AI_FindFarmWorkArea(const layout::Building& building);
std::optional<ai::SitePlace> AI_FindFisheryWorkArea(const layout::Building& building);
std::optional<ai::SitePlace> AI_FindRiceFarmWorkArea(const layout::Building& building);
std::optional<ai::SitePlace> AI_FindVineyardWorkArea(const layout::Building& building);
std::optional<ai::SitePlace> AI_FindStonecutterWorkArea(const layout::Building& building);

using WorkAreaFinder = std::optional<ai::SitePlace> (*)(const layout::Building& building);
// Sends the work area a finder picks as the building's; without one (x, y), the building's own position.
void AI_SendFoundWorkArea(WorkAreaFinder finder, const layout::Building* building, std::uint32_t id, std::uint8_t owner,
                          std::uint16_t x, std::uint16_t y);

}  // namespace s3re::game
