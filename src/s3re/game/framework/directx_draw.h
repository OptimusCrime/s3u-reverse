#pragma once

// The DirectDraw wrapper classes (DirectX\Ddraw.cpp; directx_draw.cpp):
// DirectX::CDirectDraw, the surface classes and CPalette. Our replacements,
// callable from other replacements and tests. Pointer arguments the game
// passes through to DirectDraw unchanged are plain pointers.

#include "game/framework/framework_layout.h"
#include <cstdint>

namespace s3re::game {

// ---- DirectX::CDirectDraw
s3re::game::framework::CDirectDraw* __fastcall DirectX_CDirectDraw_Construct(s3re::game::framework::CDirectDraw* self, void* edx, const s3re::game::framework::CDirectDraw* other);
framework::CDirectDraw* __fastcall DirectX_CDirectDraw_DeletingDestroy(s3re::game::framework::CDirectDraw* self, void* edx, std::uint32_t flags);
void __fastcall DirectX_CDirectDraw_Destroy(s3re::game::framework::CDirectDraw* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectDraw_DDDirectDrawEnumerate(void* self, void* edx, framework::DriverCallback* callback,
                                                                   void* context);
std::uint32_t __fastcall DirectX_CDirectDraw_Connect(framework::CDirectDraw* self, void* edx, const void* device);
std::uint32_t __fastcall DirectX_CDirectDraw_Disconnect(framework::CDirectDraw* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectDraw_DDCreateSurface(framework::CDirectDraw* self, void* edx, ddraw::SurfaceDesc* desc, ddraw::Surface** out);
std::uint32_t __fastcall DirectX_CDirectDraw_DDEnumDisplayModes(framework::CDirectDraw* self, void* edx, std::uint32_t flags,
                                                                ddraw::SurfaceDesc* desc, framework::CGameDrawer* context, s3re::game::framework::EnumModesFn callback);
std::uint32_t __fastcall DirectX_CDirectDraw_DDRestoreDisplayMode(framework::CDirectDraw* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectDraw_DDGetDisplayMode(framework::CDirectDraw* self, void* edx, ddraw::SurfaceDesc* desc);
std::uint32_t __fastcall DirectX_CDirectDraw_DDGetCaps(framework::CDirectDraw* self, void* edx, void* driverCaps, void* helCaps);
std::uint32_t __fastcall DirectX_CDirectDraw_DDWaitForVerticalBlank(framework::CDirectDraw* self, void* edx, std::uint32_t flags,
                                                                    void* event);
std::uint32_t __fastcall DirectX_CDirectDraw_RestoreLostSurfaces(framework::CDirectDraw* self, void* edx);

// ---- DirectX::CSimpleSurface / CSurface
std::int32_t __fastcall DirectX_CSimpleSurface_DDLock(framework::CSimpleSurface* self, void* edx, void* rect, ddraw::SurfaceDesc* desc, std::uint32_t flags,
                                                void* event);
std::uint32_t __fastcall DirectX_CSimpleSurface_Lock(framework::CSimpleSurface* self, void* edx, void* rect, ddraw::SurfaceDesc* desc, std::uint32_t flags);
std::int32_t __fastcall DirectX_CSimpleSurface_DDGetBltStatus(s3re::game::framework::CSimpleSurface* self, void* edx, std::uint32_t flags);
ddraw::Surface* __fastcall DirectX_CSimpleSurface_GetInterface(s3re::game::framework::CSimpleSurface* self, void* edx);
void __fastcall DirectX_CSurface_UseOwnInterfaceForDrawing(framework::CSurface* self, void* edx);
void __fastcall DirectX_CSimpleSurface_SetDirectDraw(s3re::game::framework::CSimpleSurface* self, void* edx, s3re::game::framework::CDirectDraw* owner);
std::uint32_t __fastcall DirectX_CSurface_DDGetSurfaceDesc(framework::CSurface* self, void* edx);
std::uint32_t __fastcall DirectX_CSurface_RestoreIfLost(framework::CSurface* self, void* edx);
void __fastcall DirectX_CSurface_SetCaps(framework::CSurface* self, void* edx, std::uint32_t caps);
void __fastcall DirectX_CSurface_SetPixelFormat(framework::CSurface* self, void* edx, const void* format);
std::int32_t __fastcall DirectX_CSurface_DDRestore(framework::CSurface* self, void* edx);

// ---- DirectX::CFlipSurface (`base` = the CSurface part where noted)
framework::CFlipSurface* __fastcall DirectX_CFlipSurface_Construct(s3re::game::framework::CFlipSurface* self, void* edx, std::uint32_t backBuffers,
                                                std::uint32_t mostDerived);
void* __fastcall DirectX_CFlipSurface_DeletingDestroy(framework::CSurface* base, void* edx, std::uint32_t flags);
void __fastcall DirectX_CFlipSurface_Destroy(void* base, void* edx);
framework::CSimpleSurface* __fastcall DirectX_CFlipSurface_GetBackBuffer(s3re::game::framework::CFlipSurface* self, void* edx);
std::int32_t __fastcall DirectX_CFlipSurface_Flip(s3re::game::framework::CFlipSurface* self, void* edx, s3re::game::ddraw::Surface* target);
std::int32_t __fastcall DirectX_CFlipSurface_DDFlip(s3re::game::framework::CFlipSurface* self, void* edx, s3re::game::ddraw::Surface* target, std::uint32_t flags);

// ---- DirectX::CPrimarySurface / CPrimaryFlipSurface
s3re::game::framework::CPrimarySurface* __fastcall DirectX_CPrimarySurface_Construct(s3re::game::framework::CPrimarySurface* self, void* edx, std::uint32_t mostDerived);
void* __fastcall DirectX_CPrimarySurface_DeletingDestroy(framework::CSurface* base, void* edx, std::uint32_t flags);
void __fastcall DirectX_CPrimarySurface_Create(s3re::game::framework::CPrimarySurface* self, void* edx);
s3re::game::framework::CPrimaryFlipSurface* __fastcall DirectX_CPrimaryFlipSurface_Construct(s3re::game::framework::CPrimaryFlipSurface* self, void* edx, std::uint32_t backBuffers,
                                                       std::uint32_t mostDerived);
void* __fastcall DirectX_CPrimaryFlipSurface_DeletingDestroy(framework::CSurface* base, void* edx, std::uint32_t flags);
void __fastcall DirectX_CPrimaryFlipSurface_Destroy(void* base, void* edx);
std::uint32_t __fastcall DirectX_CPrimaryFlipSurface_Create(s3re::game::framework::CPrimaryFlipSurface* self, void* edx);

// ---- DirectX::COffscreenSurface / COverlaySurface / CPalette
s3re::game::framework::COffscreenSurface* __fastcall DirectX_COffscreenSurface_Construct(s3re::game::framework::COffscreenSurface* self, void* edx);
framework::COffscreenSurface* __fastcall DirectX_COffscreenSurface_DeletingDestroy(s3re::game::framework::COffscreenSurface* self, void* edx, std::uint32_t flags);
void __fastcall DirectX_COffscreenSurface_Create(framework::COffscreenSurface* self, void* edx, std::uint32_t width,
                                                          std::uint32_t height);
std::uint32_t __fastcall DirectX_COffscreenSurface_RestoreIfLost(framework::COffscreenSurface* self, void* edx);
s3re::game::framework::COverlaySurface* __fastcall DirectX_COverlaySurface_Construct(s3re::game::framework::COverlaySurface* self, void* edx);
void __fastcall DirectX_COverlaySurface_Create(s3re::game::framework::COverlaySurface* self, void* edx, std::uint32_t width,
                                                        std::uint32_t height);
std::uint32_t __fastcall DirectX_COverlaySurface_Hide(s3re::game::framework::COverlaySurface* self, void* edx, framework::CSurface* destination);
std::uint32_t __fastcall DirectX_COverlaySurface_DDUpdateOverlay(s3re::game::framework::COverlaySurface* self, void* edx, void* sourceRect,
                                                                 s3re::game::framework::CSurface* destination, void* destinationRect,
                                                                 std::uint32_t flags, void* fx);
std::uint32_t __fastcall DirectX_CPalette_Release(s3re::game::framework::CPalette* self, void* edx);

extern decltype(&DirectX_CDirectDraw_Construct) Original_DirectX_CDirectDraw_Construct;
extern decltype(&DirectX_CDirectDraw_DeletingDestroy) Original_DirectX_CDirectDraw_DeletingDestroy;
extern decltype(&DirectX_CDirectDraw_Destroy) Original_DirectX_CDirectDraw_Destroy;
extern decltype(&DirectX_CDirectDraw_DDDirectDrawEnumerate) Original_DirectX_CDirectDraw_DDDirectDrawEnumerate;
extern decltype(&DirectX_CDirectDraw_Connect) Original_DirectX_CDirectDraw_Connect;
extern decltype(&DirectX_CDirectDraw_Disconnect) Original_DirectX_CDirectDraw_Disconnect;
extern decltype(&DirectX_CDirectDraw_DDCreateSurface) Original_DirectX_CDirectDraw_DDCreateSurface;
extern decltype(&DirectX_CDirectDraw_DDEnumDisplayModes) Original_DirectX_CDirectDraw_DDEnumDisplayModes;
extern decltype(&DirectX_CDirectDraw_DDRestoreDisplayMode) Original_DirectX_CDirectDraw_DDRestoreDisplayMode;
extern decltype(&DirectX_CDirectDraw_DDGetDisplayMode) Original_DirectX_CDirectDraw_DDGetDisplayMode;
extern decltype(&DirectX_CDirectDraw_DDGetCaps) Original_DirectX_CDirectDraw_DDGetCaps;
extern decltype(&DirectX_CDirectDraw_DDWaitForVerticalBlank) Original_DirectX_CDirectDraw_DDWaitForVerticalBlank;
extern decltype(&DirectX_CDirectDraw_RestoreLostSurfaces) Original_DirectX_CDirectDraw_RestoreLostSurfaces;
extern decltype(&DirectX_CSimpleSurface_DDLock) Original_DirectX_CSimpleSurface_DDLock;
extern decltype(&DirectX_CSimpleSurface_Lock) Original_DirectX_CSimpleSurface_Lock;
extern decltype(&DirectX_CSimpleSurface_DDGetBltStatus) Original_DirectX_CSimpleSurface_DDGetBltStatus;
extern decltype(&DirectX_CSimpleSurface_GetInterface) Original_DirectX_CSimpleSurface_GetInterface;
extern decltype(&DirectX_CSurface_UseOwnInterfaceForDrawing) Original_DirectX_CSurface_UseOwnInterfaceForDrawing;
extern decltype(&DirectX_CSimpleSurface_SetDirectDraw) Original_DirectX_CSimpleSurface_SetDirectDraw;
extern decltype(&DirectX_CSurface_DDGetSurfaceDesc) Original_DirectX_CSurface_DDGetSurfaceDesc;
extern decltype(&DirectX_CSurface_RestoreIfLost) Original_DirectX_CSurface_RestoreIfLost;
extern decltype(&DirectX_CSurface_SetCaps) Original_DirectX_CSurface_SetCaps;
extern decltype(&DirectX_CSurface_SetPixelFormat) Original_DirectX_CSurface_SetPixelFormat;
extern decltype(&DirectX_CSurface_DDRestore) Original_DirectX_CSurface_DDRestore;
extern decltype(&DirectX_CFlipSurface_Construct) Original_DirectX_CFlipSurface_Construct;
extern decltype(&DirectX_CFlipSurface_DeletingDestroy) Original_DirectX_CFlipSurface_DeletingDestroy;
extern decltype(&DirectX_CFlipSurface_Destroy) Original_DirectX_CFlipSurface_Destroy;
extern decltype(&DirectX_CFlipSurface_GetBackBuffer) Original_DirectX_CFlipSurface_GetBackBuffer;
extern decltype(&DirectX_CFlipSurface_Flip) Original_DirectX_CFlipSurface_Flip;
extern decltype(&DirectX_CFlipSurface_DDFlip) Original_DirectX_CFlipSurface_DDFlip;
extern decltype(&DirectX_CPrimarySurface_Construct) Original_DirectX_CPrimarySurface_Construct;
extern decltype(&DirectX_CPrimarySurface_DeletingDestroy) Original_DirectX_CPrimarySurface_DeletingDestroy;
extern decltype(&DirectX_CPrimarySurface_Create) Original_DirectX_CPrimarySurface_Create;
extern decltype(&DirectX_CPrimaryFlipSurface_Construct) Original_DirectX_CPrimaryFlipSurface_Construct;
extern decltype(&DirectX_CPrimaryFlipSurface_DeletingDestroy) Original_DirectX_CPrimaryFlipSurface_DeletingDestroy;
extern decltype(&DirectX_CPrimaryFlipSurface_Destroy) Original_DirectX_CPrimaryFlipSurface_Destroy;
extern decltype(&DirectX_CPrimaryFlipSurface_Create) Original_DirectX_CPrimaryFlipSurface_Create;
extern decltype(&DirectX_COffscreenSurface_Construct) Original_DirectX_COffscreenSurface_Construct;
extern decltype(&DirectX_COffscreenSurface_DeletingDestroy) Original_DirectX_COffscreenSurface_DeletingDestroy;
extern decltype(&DirectX_COffscreenSurface_Create) Original_DirectX_COffscreenSurface_Create;
extern decltype(&DirectX_COffscreenSurface_RestoreIfLost) Original_DirectX_COffscreenSurface_RestoreIfLost;
extern decltype(&DirectX_COverlaySurface_Construct) Original_DirectX_COverlaySurface_Construct;
extern decltype(&DirectX_COverlaySurface_Create) Original_DirectX_COverlaySurface_Create;
extern decltype(&DirectX_COverlaySurface_Hide) Original_DirectX_COverlaySurface_Hide;
extern decltype(&DirectX_COverlaySurface_DDUpdateOverlay) Original_DirectX_COverlaySurface_DDUpdateOverlay;
extern decltype(&DirectX_CPalette_Release) Original_DirectX_CPalette_Release;

}  // namespace s3re::game
