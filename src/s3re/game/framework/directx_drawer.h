#pragma once

// DirectX::CGameDrawer members, CDisplayMode and
// CGameDrawThread::RequestFullRedraw (directx_drawer.cpp): our
// replacements, callable from other replacements and tests.

#include "game/class_types.h"
#include "game/framework/framework_layout.h"
#include "game/framework/thread_layout.h"
#include <cstdint>

namespace s3re::game {

ddraw::SurfaceDesc* DirectX_CDisplayMode_Construct(ddraw::SurfaceDesc* self, const void* desc);
void* ReturnThis(void* self);
std::uint32_t SetMemberByte7CToOne(s3re::game::framework::CGameDrawer* self, std::uint32_t unused);

}  // namespace s3re::game
