#pragma once

// The DirectSound wrapper classes (directx_sound.cpp).

#include "game/framework/framework_layout.h"
#include <cstdint>

namespace s3re::game::framework {
struct WaveFormat;
}

namespace s3re::game {

const char* DirectX_DSErrorText(std::int32_t hr);
void DirectX_CheckDSResult(std::int32_t hr, const char* where);

}  // namespace s3re::game
