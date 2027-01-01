#pragma once

// What ai_small_helpers.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

layout::Building* AI_BuildingIfUsed_58e1c0(std::uint32_t id);
std::uint32_t AI_TileOwner(const std::uint16_t* x, const std::uint16_t* y);

}  // namespace s3re::game
