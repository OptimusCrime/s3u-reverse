#pragma once

// What logic_thread_members.cpp offers the other files.

#include "game/graphics/draw_data_layout.h"

#include <cstdint>

namespace s3re::game {

DrawExtraSprite* DrawExtraSprite_Construct_args(DrawExtraSprite* self, std::uint32_t a1, std::uint32_t a2,
                                                std::uint32_t a3, std::uint32_t a4, std::uint32_t a5, std::uint32_t a6,
                                                std::uint32_t a7, std::uint32_t a8, std::uint32_t a9);

}  // namespace s3re::game
