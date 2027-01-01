#pragma once

// What directx_com_start.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t DirectX_CApplication_IsActive(const framework::CDirectXApplication* self);

}  // namespace s3re::game
