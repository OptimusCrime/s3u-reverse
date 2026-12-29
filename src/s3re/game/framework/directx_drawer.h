#pragma once

// DirectX::CGameDrawer members, CDisplayMode and
// CGameDrawThread::RequestFullRedraw (directx_drawer.cpp): our
// replacements, callable from other replacements and tests.

#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include <cstdint>

namespace s3re::game {

ddraw::SurfaceDesc* DirectX_CDisplayMode_Construct(ddraw::SurfaceDesc* self, const void* desc);
std::uint32_t DirectX_CDisplayMode_IsEqual(const ddraw::SurfaceDesc* self, const ddraw::SurfaceDesc* other);
void* ReturnThis(void* self);
std::uint32_t DirectX_CGameDrawer_Initialize(framework::CGameDrawer* self, void* window);
std::uint32_t DirectX_CGameDrawer_CreateOnDevice(framework::CGameDrawer* self, void* device);
std::uint32_t DirectX_CGameDrawer_Connect(framework::CGameDrawer* self, const void* guid);
void DirectX_CGameDrawer_Disconnect(s3re::game::framework::CGameDrawer* self);
void DirectX_CGameDrawer_AddSurface(framework::CGameDrawer* self, void* surface);
void DirectX_CGameDrawer_SetPrimarySurface(framework::CGameDrawer* self, framework::CPrimarySurface* primary);
framework::CSurface* DirectX_CGameDrawer_RemoveSurface(framework::CGameDrawer* self, void* surface);
std::uint32_t SetMemberByte7CToOne(s3re::game::framework::CGameDrawer* self, std::uint32_t unused);
void DirectX_CGameDrawer_ReleaseSurfaces(framework::CGameDrawer* self, std::uint32_t unused);
s3re::watcom::IsvSListIter* WCListIterBase_Construct(s3re::watcom::IsvSListIter* self, s3re::watcom::IsvSList* list);
std::uint32_t DirectX_CGameDrawer_RestoreSurfaces(framework::CGameDrawer* self);
std::uint32_t DirectX_CGameDrawer_ReleasePalettes(framework::CGameDrawer* self, std::uint32_t unused);
std::uint32_t DirectX_CGameDrawThread_RequestFullRedraw(framework::CGameDrawThread* self);


}  // namespace s3re::game
