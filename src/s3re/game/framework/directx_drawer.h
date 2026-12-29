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
std::uint32_t SetMemberByte7CToOne(s3re::game::framework::CGameDrawer* self, std::uint32_t unused);
void DirectX_CGameDrawer_ReleaseSurfaces(framework::CGameDrawer* self, std::uint32_t unused);
std::uint32_t DirectX_CGameDrawer_RestoreSurfaces(framework::CGameDrawer* self);

}  // namespace s3re::game
