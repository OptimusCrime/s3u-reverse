// The routines that copy rectangles between two surfaces
// (framework/directx_surface_copy.cpp). CDrawer::InitSurfaces chooses the
// fastest one on this machine for the screen copy (CDrawer::flip_callback)
// and for the landscape (CLandscapeSurface::blit).
#pragma once

#include "system/geometry.h"

#include <cstdint>

namespace s3re::game::framework {

struct CSimpleSurface;

using SurfaceCopyFn = std::uint32_t(__fastcall*)(CSimpleSurface* src, CSimpleSurface* dst, std::uint32_t count,
                                                 const PixelRect* srcRects, const PixelRect* dstRects);

}  // namespace s3re::game::framework
