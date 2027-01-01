#pragma once

// The DirectDraw wrapper classes (directx_draw.cpp).

#include "game/class_types.h"
#include "game/framework/framework_layout.h"
#include <cstdint>

namespace s3re::game {

void* DirectX_CFlipSurface_DeletingDestroy(framework::CSurface* base, std::uint32_t flags);

void* DirectX_CPrimaryFlipSurface_DeletingDestroy(framework::CSurface* base, std::uint32_t flags);
void DirectX_CPrimaryFlipSurface_Destroy(void* base);

}  // namespace s3re::game
