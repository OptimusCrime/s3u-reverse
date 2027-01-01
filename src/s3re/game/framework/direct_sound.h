#pragma once

// The DirectSound interfaces the game uses (dsound.h of the DirectX SDK), answered by host/sound_mixer.cpp. The return
// values are HRESULTs. Methods the game doesn't call have no parameters here.

#include "game/class_types.h"
#include "game/framework/component.h"

#include <cstdint>

namespace s3re::game::framework {

struct WaveFormat;

// DSBUFFERDESC (DirectX 5).
struct SoundBufferDescription {
    std::uint32_t size;   // dwSize
    std::uint32_t flags;  // DSBCAPS_*
    std::uint32_t bytes;  // dwBufferBytes
    std::uint32_t reserved;
    const WaveFormat* format;
};

// IDirectSoundBuffer.
struct DirectSoundBuffer : IUnknownVirtuals {
    virtual std::int32_t GetCaps() = 0;
    virtual std::int32_t GetCurrentPosition() = 0;
    virtual std::int32_t GetFormat() = 0;
    virtual std::int32_t GetVolume(std::int32_t* volume) = 0;
    virtual std::int32_t GetPan() = 0;
    virtual std::int32_t GetFrequency() = 0;
    virtual std::int32_t GetStatus(std::uint32_t* status) = 0;
    virtual std::int32_t Initialize() = 0;
    virtual std::int32_t Lock(std::uint32_t offset, std::uint32_t bytes, void** first, std::uint32_t* firstBytes,
                              void** second, std::uint32_t* secondBytes, std::uint32_t flags) = 0;
    virtual std::int32_t Play(std::uint32_t reserved, std::uint32_t priority, std::uint32_t flags) = 0;
    virtual std::int32_t SetCurrentPosition() = 0;
    virtual std::int32_t SetFormat(const void* format) = 0;
    virtual std::int32_t SetVolume(std::int32_t volume) = 0;
    virtual std::int32_t SetPan(std::int32_t pan) = 0;
    virtual std::int32_t SetFrequency() = 0;
    virtual std::int32_t Stop() = 0;
    virtual std::int32_t Unlock(void* first, std::uint32_t firstBytes, void* second, std::uint32_t secondBytes) = 0;
    virtual std::int32_t Restore() = 0;
};

// IDirectSound.
struct DirectSound : IUnknownVirtuals {
    virtual std::int32_t CreateSoundBuffer(const SoundBufferDescription* description, DirectSoundBuffer** buffer,
                                           void* outer) = 0;
    virtual std::int32_t GetCaps() = 0;
    virtual std::int32_t DuplicateSoundBuffer(DirectSoundBuffer* original, DirectSoundBuffer** copy) = 0;
    virtual std::int32_t SetCooperativeLevel(SystemWindow* window, std::uint32_t level) = 0;
};

}  // namespace s3re::game::framework
