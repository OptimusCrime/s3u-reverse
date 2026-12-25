#pragma once

// DirectX::CGameDrawer members, CDisplayMode and
// CGameDrawThread::RequestFullRedraw (directx_drawer.cpp): our
// replacements, callable from other replacements and tests.

#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include <cstdint>

namespace s3re::game {

ddraw::SurfaceDesc* __fastcall DirectX_CDisplayMode_Construct(ddraw::SurfaceDesc* self, void* edx, const void* desc);
std::uint32_t __fastcall DirectX_CDisplayMode_IsEqual(const ddraw::SurfaceDesc* self, void* edx, const ddraw::SurfaceDesc* other);
void* __fastcall ReturnThis(void* self, void* edx);
std::uint32_t __fastcall DirectX_CGameDrawer_Initialize(framework::CGameDrawer* self, void* edx, void* window);
std::uint32_t __fastcall DirectX_CGameDrawer_CreateOnDevice(framework::CGameDrawer* self, void* edx, void* device);
std::uint32_t __fastcall DirectX_CGameDrawer_Connect(framework::CGameDrawer* self, void* edx, const void* guid);
void __fastcall DirectX_CGameDrawer_Disconnect(s3re::game::framework::CGameDrawer* self, void* edx);
void __fastcall DirectX_CGameDrawer_AddSurface(framework::CGameDrawer* self, void* edx, void* surface);
void __fastcall DirectX_CGameDrawer_SetPrimarySurface(framework::CGameDrawer* self, void* edx, framework::CPrimarySurface* primary);
framework::CSurface* __fastcall DirectX_CGameDrawer_RemoveSurface(framework::CGameDrawer* self, void* edx, void* surface);
std::uint32_t __fastcall SetMemberByte7CToOne(s3re::game::framework::CGameDrawer* self, void* edx, std::uint32_t unused);
std::uint32_t __fastcall DirectX_CGameDrawer_ReleaseSurfaces(framework::CGameDrawer* self, void* edx, std::uint32_t unused);
s3re::watcom::IsvSListIter* __fastcall WCListIterBase_Construct(s3re::watcom::IsvSListIter* self, void* edx, s3re::watcom::IsvSList* list);
std::uint32_t __fastcall DirectX_CGameDrawer_RestoreSurfaces(framework::CGameDrawer* self, void* edx);
std::uint32_t __fastcall DirectX_CGameDrawer_ReleasePalettes(framework::CGameDrawer* self, void* edx, std::uint32_t unused);
std::uint32_t __fastcall DirectX_CGameDrawThread_RequestFullRedraw(framework::CGameDrawThread* self, void* edx);

extern decltype(&DirectX_CDisplayMode_Construct) Original_DirectX_CDisplayMode_Construct;
extern decltype(&DirectX_CDisplayMode_IsEqual) Original_DirectX_CDisplayMode_IsEqual;
extern decltype(&ReturnThis) Original_ReturnThis;
extern decltype(&DirectX_CGameDrawer_Initialize) Original_DirectX_CGameDrawer_Initialize;
extern decltype(&DirectX_CGameDrawer_CreateOnDevice) Original_DirectX_CGameDrawer_CreateOnDevice;
extern decltype(&DirectX_CGameDrawer_Connect) Original_DirectX_CGameDrawer_Connect;
extern decltype(&DirectX_CGameDrawer_Disconnect) Original_DirectX_CGameDrawer_Disconnect;
extern decltype(&DirectX_CGameDrawer_AddSurface) Original_DirectX_CGameDrawer_AddSurface;
extern decltype(&DirectX_CGameDrawer_SetPrimarySurface) Original_DirectX_CGameDrawer_SetPrimarySurface;
extern decltype(&DirectX_CGameDrawer_RemoveSurface) Original_DirectX_CGameDrawer_RemoveSurface;
extern decltype(&SetMemberByte7CToOne) Original_SetMemberByte7CToOne;
extern decltype(&DirectX_CGameDrawer_ReleaseSurfaces) Original_DirectX_CGameDrawer_ReleaseSurfaces;
extern decltype(&WCListIterBase_Construct) Original_WCListIterBase_Construct;
extern decltype(&DirectX_CGameDrawer_RestoreSurfaces) Original_DirectX_CGameDrawer_RestoreSurfaces;
extern decltype(&DirectX_CGameDrawer_ReleasePalettes) Original_DirectX_CGameDrawer_ReleasePalettes;
extern decltype(&DirectX_CGameDrawThread_RequestFullRedraw) Original_DirectX_CGameDrawThread_RequestFullRedraw;

}  // namespace s3re::game
