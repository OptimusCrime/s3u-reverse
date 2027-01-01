#pragma once

// The DirectSound wrapper classes (directx_sound.cpp).

#include "game/framework/framework_layout.h"
#include <cstdint>

namespace s3re::game::framework {
struct WaveFormat;
}

namespace s3re::game {

const char* DirectX_DSErrorText(std::int32_t hr);
void DirectX_CheckDSResult(void* self, std::int32_t hr, const char* where);
void DirectX_CDirectSoundBuffer_DSCreateSoundBuffer(framework::CDirectSoundBuffer* self,
                                                    framework::SoundBufferDescription* description);

}  // namespace s3re::game
