#pragma once

// The DirectSound wrapper classes (directx_sound.cpp).

#include "game/framework/framework_layout.h"
#include <cstdint>

namespace s3re::game::framework {
struct WaveFormat;
}

namespace s3re::game {

const char* DirectX_DSErrorText(int hr);
void DirectX_CheckDSResult(int hr, const char* where);

}  // namespace s3re::game
