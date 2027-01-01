#pragma once

// The DirectDraw wrapper classes (directx_draw.cpp).

#include "game/class_types.h"
#include "game/framework/framework_layout.h"
#include <cstdint>

namespace s3re::game {

std::uint32_t DirectX_CDirectDraw_DDDirectDrawEnumerate(void* self, framework::DriverCallback* callback, void* context);
std::uint32_t DirectX_CDirectDraw_DDEnumDisplayModes(framework::CDirectDraw* self, std::uint32_t flags,
                                                     ddraw::SurfaceDesc* desc, framework::CGameDrawer* context,
                                                     s3re::game::framework::EnumModesFn callback);

void* DirectX_CFlipSurface_DeletingDestroy(framework::CSurface* base, std::uint32_t flags);
framework::CSimpleSurface* DirectX_CFlipSurface_GetBackBuffer(s3re::game::framework::CFlipSurface* self);
std::int32_t DirectX_CFlipSurface_Flip(s3re::game::framework::CFlipSurface* self, s3re::game::ddraw::Surface* target);
std::int32_t DirectX_CFlipSurface_DDFlip(s3re::game::framework::CFlipSurface* self, s3re::game::ddraw::Surface* target,
                                         std::uint32_t flags);

void DirectX_CPrimarySurface_Create(s3re::game::framework::CPrimarySurface* self);
void* DirectX_CPrimaryFlipSurface_DeletingDestroy(framework::CSurface* base, std::uint32_t flags);
void DirectX_CPrimaryFlipSurface_Destroy(void* base);
std::uint32_t DirectX_CPrimaryFlipSurface_Create(s3re::game::framework::CPrimaryFlipSurface* self);

std::uint32_t DirectX_CPalette_Release(s3re::game::framework::CPalette* self);

}  // namespace s3re::game
