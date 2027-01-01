#pragma once

// What directx_surface_copy.cpp offers the other files.

#include "game/class_types.h"
#include "game/framework/surface_copy.h"

namespace s3re::game {

framework::SurfaceCopyFn SurfaceCopy_SelectFastest(framework::CSimpleSurface* src, framework::CSimpleSurface* dst);

}  // namespace s3re::game
