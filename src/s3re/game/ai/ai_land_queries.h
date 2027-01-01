#pragma once

// What ai_land_queries.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

void AI_NextSparseMapOffset(std::int32_t* index, std::int32_t* dx, std::int32_t* dy);
bool AI_IsFarmLand(std::uint8_t player, std::uint16_t x, std::uint16_t y);
std::uint16_t AI_ResourceAmountNear(std::uint16_t x, std::uint16_t y, std::uint16_t kind);

}  // namespace s3re::game
