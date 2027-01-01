#pragma once

#include "game/ai/ai_layout.h"
// What ai_work_area_finders.cpp offers the other files.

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

}  // namespace s3re::game
