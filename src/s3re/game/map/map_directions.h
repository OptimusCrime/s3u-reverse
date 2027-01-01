#pragma once

// What map_directions.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint32_t DirectionFromDelta(std::int32_t dx, std::int32_t dy);

}  // namespace s3re::game
