#pragma once

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

std::uint32_t DirectX_CGameApp_AddThread(framework::CGameApp* self, framework::CGameThread* thread);

}  // namespace s3re::game
