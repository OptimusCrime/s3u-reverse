#pragma once

// What screen_element.cpp offers the other files.

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

gfx::CGraphicsData* Dialog_GraphicsData();
framework::CSurface* Dialog_Surface();
void* Dialog_Pen();
void* Dialog_Font(std::uint32_t index);
void* Dialog_PixelFormat(void* out);

}  // namespace s3re::game
