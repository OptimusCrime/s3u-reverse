#pragma once

// What drawer_queues.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

std::uint32_t CDrawer_AddHitArea(std::uint32_t kind, std::uint32_t x, std::uint32_t y, std::uint32_t value1,
                                 std::uint32_t value2);

}  // namespace s3re::game
