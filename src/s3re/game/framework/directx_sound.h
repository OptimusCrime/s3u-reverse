#pragma once

// The DirectSound wrapper classes (directx_sound.cpp): our replacements,
// callable from other replacements and tests.

#include "game/framework/framework_layout.h"
#include <cstdint>

namespace s3re::game::framework { struct WaveFormat; }

namespace s3re::game {

const char* DirectX_DSErrorText(std::int32_t hr);
std::uint32_t DirectX_CheckDSResult(void* self, std::int32_t hr, const char* where);
framework::CDirectSound* DirectX_CDirectSound_Construct(s3re::game::framework::CDirectSound* self);
void DirectX_CDirectSound_Destroy(s3re::game::framework::CDirectSound* self);
framework::CDirectSound* DirectX_CDirectSound_DeletingDestroy(s3re::game::framework::CDirectSound* self, std::uint32_t flags);
std::uint32_t DirectX_CDirectSound_Connect(framework::CDirectSound* self, const void* device);
void DirectX_CDirectSound_Disconnect(framework::CDirectSound* self);
std::uint32_t DirectX_CDirectSound_DSDuplicateSoundBuffer(framework::CDirectSound* self,
                                                                    framework::DirectSoundBuffer* original,
                                                                    framework::DirectSoundBuffer** copy);
std::uint32_t DirectX_CDirectSoundBuffer_Release(framework::CDirectSoundBuffer* self);
void DirectX_CDirectSoundBuffer_Destroy(s3re::game::framework::CDirectSoundBuffer* self);
framework::CDirectSoundBuffer* DirectX_CDirectSoundBuffer_DeletingDestroy(s3re::game::framework::CDirectSoundBuffer* self, std::uint32_t flags);
framework::CPrimaryBuffer* DirectX_CPrimaryBuffer_DeletingDestroy(s3re::game::framework::CPrimaryBuffer* self, std::uint32_t flags);
framework::CDirectSoundBuffer* DirectX_CDirectSoundBuffer_CopyConstruct(s3re::game::framework::CDirectSoundBuffer* self, const s3re::game::framework::CDirectSoundBuffer* other);
s3re::game::framework::CDirectSoundBuffer* DirectX_CDirectSoundBuffer_Assign(framework::CDirectSoundBuffer* self, const s3re::game::framework::CDirectSoundBuffer* other);
std::int32_t DirectX_CDirectSoundBuffer_CheckResult(framework::CDirectSoundBuffer* self, std::int32_t hr,
                                                    const char* where);
void DirectX_CDirectSoundBuffer_SetCreateFlags(framework::CDirectSoundBuffer* self, std::uint32_t flags);
framework::DirectSoundBuffer* DirectX_CDirectSoundBuffer_DSCreateSoundBuffer(
    framework::CDirectSoundBuffer* self, framework::SoundBufferDescription* description);
std::uint32_t DirectX_CDirectSoundBuffer_DSGetStatus(framework::CDirectSoundBuffer* self);
std::uint32_t DirectX_CDirectSoundBuffer_RestoreAll(void* self);
std::uint32_t DirectX_CDirectSoundBuffer_DSRestore(framework::CDirectSoundBuffer* self);
std::int32_t DirectX_CDirectSoundBuffer_DSGetVolume(framework::CDirectSoundBuffer* self, std::int32_t* volume);
framework::CPrimaryBuffer* DirectX_CPrimaryBuffer_Construct(s3re::game::framework::CPrimaryBuffer* self);
framework::DirectSoundBuffer* DirectX_CPrimaryBuffer_Create(s3re::game::framework::CPrimaryBuffer* self);
framework::CSecondaryBuffer* DirectX_CSecondaryBuffer_Construct(s3re::game::framework::CSecondaryBuffer* self);
framework::DirectSoundBuffer* DirectX_CSecondaryBuffer_Create(s3re::game::framework::CSecondaryBuffer* self, framework::WaveFormat* format, std::uint32_t bytes);
framework::CSoundEffectBuffer* DirectX_CSoundEffectBuffer_Construct(s3re::game::framework::CSoundEffectBuffer* self, framework::CSoundEffect* effect);

}  // namespace s3re::game
