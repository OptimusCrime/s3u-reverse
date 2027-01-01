#pragma once

// What ai_land_queries.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

void AI_NextSparseMapOffset(std::int32_t* index, std::int32_t* dx, std::int32_t* dy);
std::uint32_t AI_IsFarmLand(const std::uint8_t* player, const std::uint16_t* x, const std::uint16_t* y);
std::uint32_t AI_ResourceAmountNear(std::uint32_t x, std::uint32_t y, std::uint32_t kind);

}  // namespace s3re::game
