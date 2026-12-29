#pragma once

// The DirectDraw wrapper classes (DirectX\Ddraw.cpp; directx_draw.cpp):
// DirectX::CDirectDraw, the surface classes and CPalette. Our replacements,
// callable from other replacements and tests. Pointer arguments the game
// passes through to DirectDraw unchanged are plain pointers.

#include "game/framework/framework_layout.h"
#include <cstdint>

namespace s3re::game {

// ---- DirectX::CDirectDraw
s3re::game::framework::CDirectDraw* DirectX_CDirectDraw_Construct(s3re::game::framework::CDirectDraw* self, const s3re::game::framework::CDirectDraw* other);
framework::CDirectDraw* DirectX_CDirectDraw_DeletingDestroy(s3re::game::framework::CDirectDraw* self, std::uint32_t flags);
void DirectX_CDirectDraw_Destroy(s3re::game::framework::CDirectDraw* self);
std::uint32_t DirectX_CDirectDraw_DDDirectDrawEnumerate(void* self, framework::DriverCallback* callback,
                                                        void* context);
std::uint32_t DirectX_CDirectDraw_Connect(framework::CDirectDraw* self, const void* device);
std::uint32_t DirectX_CDirectDraw_Disconnect(framework::CDirectDraw* self);
std::uint32_t DirectX_CDirectDraw_DDCreateSurface(framework::CDirectDraw* self, ddraw::SurfaceDesc* desc, ddraw::Surface** out);
std::uint32_t DirectX_CDirectDraw_DDEnumDisplayModes(framework::CDirectDraw* self, std::uint32_t flags,
                                                     ddraw::SurfaceDesc* desc, framework::CGameDrawer* context, s3re::game::framework::EnumModesFn callback);
std::uint32_t DirectX_CDirectDraw_DDRestoreDisplayMode(framework::CDirectDraw* self);
std::uint32_t DirectX_CDirectDraw_DDGetDisplayMode(framework::CDirectDraw* self, ddraw::SurfaceDesc* desc);
std::uint32_t DirectX_CDirectDraw_DDGetCaps(framework::CDirectDraw* self, void* driverCaps, void* helCaps);
std::uint32_t DirectX_CDirectDraw_DDWaitForVerticalBlank(framework::CDirectDraw* self, std::uint32_t flags,
                                                         void* event);
std::uint32_t DirectX_CDirectDraw_RestoreLostSurfaces(framework::CDirectDraw* self);

// ---- DirectX::CSimpleSurface / CSurface
std::int32_t DirectX_CSimpleSurface_DDLock(framework::CSimpleSurface* self, void* rect, ddraw::SurfaceDesc* desc, std::uint32_t flags,
                                                void* event);
std::uint32_t DirectX_CSimpleSurface_Lock(framework::CSimpleSurface* self, void* rect, ddraw::SurfaceDesc* desc, std::uint32_t flags);
std::int32_t DirectX_CSimpleSurface_DDGetBltStatus(s3re::game::framework::CSimpleSurface* self, std::uint32_t flags);
ddraw::Surface* DirectX_CSimpleSurface_GetInterface(s3re::game::framework::CSimpleSurface* self);
void DirectX_CSurface_UseOwnInterfaceForDrawing(framework::CSurface* self);
void DirectX_CSimpleSurface_SetDirectDraw(s3re::game::framework::CSimpleSurface* self, s3re::game::framework::CDirectDraw* owner);
std::uint32_t DirectX_CSurface_DDGetSurfaceDesc(framework::CSurface* self);
std::uint32_t DirectX_CSurface_RestoreIfLost(framework::CSurface* self);
void DirectX_CSurface_SetCaps(framework::CSurface* self, std::uint32_t caps);
void DirectX_CSurface_SetPixelFormat(framework::CSurface* self, const void* format);
std::int32_t DirectX_CSurface_DDRestore(framework::CSurface* self);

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
s3re::game::framework::COffscreenSurface* DirectX_COffscreenSurface_Construct(s3re::game::framework::COffscreenSurface* self);
framework::COffscreenSurface* DirectX_COffscreenSurface_DeletingDestroy(s3re::game::framework::COffscreenSurface* self, std::uint32_t flags);
void DirectX_COffscreenSurface_Create(framework::COffscreenSurface* self, std::uint32_t width,
                                                          std::uint32_t height);
std::uint32_t DirectX_COffscreenSurface_RestoreIfLost(framework::COffscreenSurface* self);
s3re::game::framework::COverlaySurface* DirectX_COverlaySurface_Construct(s3re::game::framework::COverlaySurface* self);
void DirectX_COverlaySurface_Create(s3re::game::framework::COverlaySurface* self, std::uint32_t width,
                                                        std::uint32_t height);
std::uint32_t DirectX_COverlaySurface_Hide(s3re::game::framework::COverlaySurface* self, framework::CSurface* destination);
std::uint32_t DirectX_COverlaySurface_DDUpdateOverlay(s3re::game::framework::COverlaySurface* self, void* sourceRect,
                                                      s3re::game::framework::CSurface* destination, void* destinationRect,
                                                      std::uint32_t flags, void* fx);
std::uint32_t DirectX_CPalette_Release(s3re::game::framework::CPalette* self);


}  // namespace s3re::game
