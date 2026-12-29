#pragma once

// The DirectDraw wrapper classes (DirectX\Ddraw.cpp; directx_draw.cpp):
// DirectX::CDirectDraw, the surface classes and CPalette. Our replacements,
// callable from other replacements and tests. Pointer arguments the game
// passes through to DirectDraw unchanged are plain pointers.

#include "game/framework/framework_layout.h"
#include <cstdint>

namespace s3re::game {

// ---- DirectX::CDirectDraw
std::uint32_t DirectX_CDirectDraw_DDDirectDrawEnumerate(void* self, framework::DriverCallback* callback,
                                                        void* context);
std::uint32_t DirectX_CDirectDraw_Connect(framework::CDirectDraw* self, const void* device);
std::uint32_t DirectX_CDirectDraw_Disconnect(framework::CDirectDraw* self);
std::uint32_t DirectX_CDirectDraw_DDEnumDisplayModes(framework::CDirectDraw* self, std::uint32_t flags,
                                                     ddraw::SurfaceDesc* desc, framework::CGameDrawer* context, s3re::game::framework::EnumModesFn callback);
std::uint32_t DirectX_CDirectDraw_RestoreLostSurfaces(framework::CDirectDraw* self);

// ---- DirectX::CSimpleSurface / CSurface
std::uint32_t DirectX_CSurface_RestoreIfLost(framework::CSurface* self);

// ---- DirectX::CFlipSurface (`base` = the CSurface part where noted)
framework::CFlipSurface* DirectX_CFlipSurface_Construct(s3re::game::framework::CFlipSurface* self, std::uint32_t backBuffers,
                                                std::uint32_t mostDerived);
void* DirectX_CFlipSurface_DeletingDestroy(framework::CSurface* base, std::uint32_t flags);
void DirectX_CFlipSurface_Destroy(void* base);
framework::CSimpleSurface* DirectX_CFlipSurface_GetBackBuffer(s3re::game::framework::CFlipSurface* self);
std::int32_t DirectX_CFlipSurface_Flip(s3re::game::framework::CFlipSurface* self, s3re::game::ddraw::Surface* target);
std::int32_t DirectX_CFlipSurface_DDFlip(s3re::game::framework::CFlipSurface* self, s3re::game::ddraw::Surface* target, std::uint32_t flags);

// ---- DirectX::CPrimarySurface / CPrimaryFlipSurface
s3re::game::framework::CPrimarySurface* DirectX_CPrimarySurface_Construct(s3re::game::framework::CPrimarySurface* self, std::uint32_t mostDerived);
void* DirectX_CPrimarySurface_DeletingDestroy(framework::CSurface* base, std::uint32_t flags);
void DirectX_CPrimarySurface_Create(s3re::game::framework::CPrimarySurface* self);
s3re::game::framework::CPrimaryFlipSurface* DirectX_CPrimaryFlipSurface_Construct(s3re::game::framework::CPrimaryFlipSurface* self, std::uint32_t backBuffers,
                                                       std::uint32_t mostDerived);
void* DirectX_CPrimaryFlipSurface_DeletingDestroy(framework::CSurface* base, std::uint32_t flags);
void DirectX_CPrimaryFlipSurface_Destroy(void* base);
std::uint32_t DirectX_CPrimaryFlipSurface_Create(s3re::game::framework::CPrimaryFlipSurface* self);

// ---- DirectX::COffscreenSurface / COverlaySurface / CPalette
std::uint32_t DirectX_COffscreenSurface_RestoreIfLost(framework::COffscreenSurface* self);
std::uint32_t DirectX_CPalette_Release(s3re::game::framework::CPalette* self);

}  // namespace s3re::game
