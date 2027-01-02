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
    virtual int GetCaps() = 0;
    virtual int GetCurrentPosition() = 0;
    virtual int GetFormat() = 0;
    virtual int GetVolume(int* volume) = 0;
    virtual int GetPan() = 0;
    virtual int GetFrequency() = 0;
    virtual int GetStatus(std::uint32_t* status) = 0;
    virtual int Initialize() = 0;
    virtual int Lock(std::uint32_t offset, std::uint32_t bytes, void** first, std::uint32_t* firstBytes, void** second,
                     std::uint32_t* secondBytes, std::uint32_t flags) = 0;
    virtual int Play(std::uint32_t reserved, std::uint32_t priority, std::uint32_t flags) = 0;
    virtual int SetCurrentPosition() = 0;
    virtual int SetFormat(const void* format) = 0;
    virtual int SetVolume(int volume) = 0;
    virtual int SetPan(int pan) = 0;
    virtual int SetFrequency() = 0;
    virtual int Stop() = 0;
    virtual int Unlock(void* first, std::uint32_t firstBytes, void* second, std::uint32_t secondBytes) = 0;
    virtual int Restore() = 0;
};

// IDirectSound.
struct DirectSound : IUnknownVirtuals {
    virtual int CreateSoundBuffer(const SoundBufferDescription* description, DirectSoundBuffer** buffer,
                                  void* outer) = 0;
    virtual int GetCaps() = 0;
    virtual int DuplicateSoundBuffer(DirectSoundBuffer* original, DirectSoundBuffer** copy) = 0;
    virtual int SetCooperativeLevel(SystemWindow* window, std::uint32_t level) = 0;
};

}  // namespace s3re::game::framework
