#pragma once

// The DirectSound wrapper classes (directx_sound.cpp): our replacements,
// callable from other replacements and tests.

#include "game/framework/framework_layout.h"
#include <cstdint>

namespace s3re::game::framework { struct WaveFormat; }

namespace s3re::game {

using DSErrorTextFn = const char*(__fastcall*)(std::int32_t hr);
using CheckDSResultFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::int32_t hr, const char* where);
using DSThisFn = void*(__fastcall*)(void* self, void* edx);
using DSValueFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using DSDeletingFn = void*(__fastcall*)(void* self, void* edx, std::uint32_t flags);
using DSConnectFn = std::uint32_t(__fastcall*)(void* self, void* edx, const void* device);
using DSDuplicateFn = std::uint32_t(__fastcall*)(void* self, void* edx, void* original, void** copy);
using DSCopyFn = void*(__fastcall*)(void* self, void* edx, const void* other);
using DSCheckResultFn = std::int32_t(__fastcall*)(void* self, void* edx, std::int32_t hr, const char* where);
using DSSetFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t value);
using DSCreateFn = void*(__fastcall*)(void* self, void* edx, void* desc);
using DSGetVolumeFn = std::int32_t(__fastcall*)(void* self, void* edx, std::int32_t* volume);
using DSPrimaryCreateFn = void*(__fastcall*)(void* self, void* edx);
using DSSecondaryCreateFn = void*(__fastcall*)(void* self, void* edx, const void* format, std::uint32_t bytes);

const char* __fastcall DirectX_DSErrorText(std::int32_t hr);
std::uint32_t __fastcall DirectX_CheckDSResult(void* self, void* edx, std::int32_t hr, const char* where);
framework::CDirectSound* __fastcall DirectX_CDirectSound_Construct(s3re::game::framework::CDirectSound* self, void* edx);
void __fastcall DirectX_CDirectSound_Destroy(s3re::game::framework::CDirectSound* self, void* edx);
framework::CDirectSound* __fastcall DirectX_CDirectSound_DeletingDestroy(s3re::game::framework::CDirectSound* self, void* edx, std::uint32_t flags);
std::uint32_t __fastcall DirectX_CDirectSound_Connect(framework::CDirectSound* self, void* edx, const void* device);
void __fastcall DirectX_CDirectSound_Disconnect(framework::CDirectSound* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectSound_DSDuplicateSoundBuffer(framework::CDirectSound* self, void* edx,
                                                                    framework::DirectSoundBuffer* original,
                                                                    framework::DirectSoundBuffer** copy);
std::uint32_t __fastcall DirectX_CDirectSoundBuffer_Release(framework::CDirectSoundBuffer* self, void* edx);
void __fastcall DirectX_CDirectSoundBuffer_Destroy(s3re::game::framework::CDirectSoundBuffer* self, void* edx);
framework::CDirectSoundBuffer* __fastcall DirectX_CDirectSoundBuffer_DeletingDestroy(s3re::game::framework::CDirectSoundBuffer* self, void* edx, std::uint32_t flags);
framework::CDirectSoundBuffer* __fastcall DirectX_CPrimaryBuffer_DeletingDestroy(s3re::game::framework::CDirectSoundBuffer* self, void* edx, std::uint32_t flags);
framework::CDirectSoundBuffer* __fastcall DirectX_CDirectSoundBuffer_CopyConstruct(s3re::game::framework::CDirectSoundBuffer* self, void* edx, const s3re::game::framework::CDirectSoundBuffer* other);
s3re::game::framework::CDirectSoundBuffer* __fastcall DirectX_CDirectSoundBuffer_Assign(framework::CDirectSoundBuffer* self, void* edx, const s3re::game::framework::CDirectSoundBuffer* other);
std::int32_t __fastcall DirectX_CDirectSoundBuffer_CheckResult(framework::CDirectSoundBuffer* self, void* edx, std::int32_t hr,
                                                               const char* where);
void __fastcall DirectX_CDirectSoundBuffer_SetCreateFlags(framework::CDirectSoundBuffer* self, void* edx, std::uint32_t flags);
framework::DirectSoundBuffer* __fastcall DirectX_CDirectSoundBuffer_DSCreateSoundBuffer(
    framework::CDirectSoundBuffer* self, void* edx, framework::SoundBufferDescription* description);
std::uint32_t __fastcall DirectX_CDirectSoundBuffer_DSGetStatus(framework::CDirectSoundBuffer* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectSoundBuffer_RestoreAll(void* self, void* edx);
std::uint32_t __fastcall DirectX_CDirectSoundBuffer_DSRestore(framework::CDirectSoundBuffer* self, void* edx);
std::int32_t __fastcall DirectX_CDirectSoundBuffer_DSGetVolume(framework::CDirectSoundBuffer* self, void* edx, std::int32_t* volume);
framework::CDirectSoundBuffer* __fastcall DirectX_CPrimaryBuffer_Construct(s3re::game::framework::CDirectSoundBuffer* self, void* edx);
framework::DirectSoundBuffer* __fastcall DirectX_CPrimaryBuffer_Create(s3re::game::framework::CDirectSoundBuffer* self, void* edx);
framework::CDirectSoundBuffer* __fastcall DirectX_CSecondaryBuffer_Construct(s3re::game::framework::CDirectSoundBuffer* self, void* edx);
framework::DirectSoundBuffer* __fastcall DirectX_CSecondaryBuffer_Create(s3re::game::framework::CDirectSoundBuffer* self, void* edx, framework::WaveFormat* format, std::uint32_t bytes);
framework::CSoundEffectBuffer* __fastcall DirectX_CSoundEffectBuffer_Construct(s3re::game::framework::CSoundEffectBuffer* self, void* edx, framework::CSoundEffect* effect);

extern decltype(&DirectX_DSErrorText) Original_DirectX_DSErrorText;
extern CheckDSResultFn Original_DirectX_CheckDSResult;
extern decltype(&DirectX_CDirectSound_Construct) Original_DirectX_CDirectSound_Construct;
extern decltype(&DirectX_CDirectSound_Destroy) Original_DirectX_CDirectSound_Destroy;
extern decltype(&DirectX_CDirectSound_DeletingDestroy) Original_DirectX_CDirectSound_DeletingDestroy;
extern decltype(&DirectX_CDirectSound_Connect) Original_DirectX_CDirectSound_Connect;
extern decltype(&DirectX_CDirectSound_Disconnect) Original_DirectX_CDirectSound_Disconnect;
extern decltype(&DirectX_CDirectSound_DSDuplicateSoundBuffer) Original_DirectX_CDirectSound_DSDuplicateSoundBuffer;
extern decltype(&DirectX_CDirectSoundBuffer_Release) Original_DirectX_CDirectSoundBuffer_Release;
extern decltype(&DirectX_CDirectSoundBuffer_Destroy) Original_DirectX_CDirectSoundBuffer_Destroy;
extern decltype(&DirectX_CDirectSoundBuffer_DeletingDestroy) Original_DirectX_CDirectSoundBuffer_DeletingDestroy;
extern decltype(&DirectX_CPrimaryBuffer_DeletingDestroy) Original_DirectX_CPrimaryBuffer_DeletingDestroy;
extern decltype(&DirectX_CDirectSoundBuffer_CopyConstruct) Original_DirectX_CDirectSoundBuffer_CopyConstruct;
extern decltype(&DirectX_CDirectSoundBuffer_Assign) Original_DirectX_CDirectSoundBuffer_Assign;
extern decltype(&DirectX_CDirectSoundBuffer_CheckResult) Original_DirectX_CDirectSoundBuffer_CheckResult;
extern decltype(&DirectX_CDirectSoundBuffer_SetCreateFlags) Original_DirectX_CDirectSoundBuffer_SetCreateFlags;
extern decltype(&DirectX_CDirectSoundBuffer_DSCreateSoundBuffer) Original_DirectX_CDirectSoundBuffer_DSCreateSoundBuffer;
extern decltype(&DirectX_CDirectSoundBuffer_DSGetStatus) Original_DirectX_CDirectSoundBuffer_DSGetStatus;
extern decltype(&DirectX_CDirectSoundBuffer_RestoreAll) Original_DirectX_CDirectSoundBuffer_RestoreAll;
extern decltype(&DirectX_CDirectSoundBuffer_DSRestore) Original_DirectX_CDirectSoundBuffer_DSRestore;
extern decltype(&DirectX_CDirectSoundBuffer_DSGetVolume) Original_DirectX_CDirectSoundBuffer_DSGetVolume;
extern decltype(&DirectX_CPrimaryBuffer_Construct) Original_DirectX_CPrimaryBuffer_Construct;
extern decltype(&DirectX_CPrimaryBuffer_Create) Original_DirectX_CPrimaryBuffer_Create;
extern decltype(&DirectX_CSecondaryBuffer_Construct) Original_DirectX_CSecondaryBuffer_Construct;
extern decltype(&DirectX_CSecondaryBuffer_Create) Original_DirectX_CSecondaryBuffer_Create;
extern decltype(&DirectX_CSoundEffectBuffer_Construct) Original_DirectX_CSoundEffectBuffer_Construct;

}  // namespace s3re::game
