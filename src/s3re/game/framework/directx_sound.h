#pragma once

// The DirectSound wrapper classes (directx_sound.cpp): our replacements,
// callable from other replacements and tests.

#include "game/framework/framework_layout.h"
#include <cstdint>

namespace s3re::game::framework { struct WaveFormat; }

namespace s3re::game {

const char* DirectX_DSErrorText(std::int32_t hr);
std::uint32_t DirectX_CheckDSResult(void* self, std::int32_t hr, const char* where);
s3re::game::framework::CDirectSoundBuffer* DirectX_CDirectSoundBuffer_Assign(framework::CDirectSoundBuffer* self, const s3re::game::framework::CDirectSoundBuffer* other);
framework::DirectSoundBuffer* DirectX_CDirectSoundBuffer_DSCreateSoundBuffer(
    framework::CDirectSoundBuffer* self, framework::SoundBufferDescription* description);
std::uint32_t DirectX_CDirectSoundBuffer_RestoreAll(void* self);

}  // namespace s3re::game
