#pragma once

// What landscape_surface.cpp offers the other files.

#include "game/class_types.h"
#include "game/framework/surface_copy.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t CLandscapeSurface_Create(framework::CLandscapeSurface* self, std::int32_t width, std::int32_t height,
                                       framework::CSimpleSurface* target, std::int32_t left, std::int32_t top,
                                       std::int32_t right, std::int32_t bottom);
framework::SurfaceCopyFn CLandscapeSurface_SetBlitFunction(framework::CLandscapeSurface* self,
                                                           framework::SurfaceCopyFn fn);

}  // namespace s3re::game
