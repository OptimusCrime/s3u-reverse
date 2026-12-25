#pragma once

// The DirectSound interfaces the game uses (dsound.h of the DirectX SDK):
// the methods in the order of their vtables. The return values are
// HRESULTs. Methods the game doesn't call have no parameters here.

#include "game/framework/direct_play.h"

#include <cstdint>

namespace s3re::game::framework {

struct WaveFormat;

// DSBUFFERDESC (DirectX 5).
struct SoundBufferDescription {
    std::uint32_t size;    // dwSize
    std::uint32_t flags;   // DSBCAPS_*
    std::uint32_t bytes;   // dwBufferBytes
    std::uint32_t reserved;
    const WaveFormat* format;
};
static_assert(sizeof(void*) != 4 || sizeof(SoundBufferDescription) == 0x14);

// IDirectSoundBuffer.
struct DirectSoundBuffer : IUnknownVirtuals {
    virtual std::int32_t __stdcall GetCaps() = 0;                               // +0x0c
    virtual std::int32_t __stdcall GetCurrentPosition() = 0;                    // +0x10
    virtual std::int32_t __stdcall GetFormat() = 0;                             // +0x14
    virtual std::int32_t __stdcall GetVolume(std::int32_t* volume) = 0;         // +0x18
    virtual std::int32_t __stdcall GetPan() = 0;                                // +0x1c
    virtual std::int32_t __stdcall GetFrequency() = 0;                          // +0x20
    virtual std::int32_t __stdcall GetStatus(std::uint32_t* status) = 0;        // +0x24
    virtual std::int32_t __stdcall Initialize() = 0;                            // +0x28
    virtual std::int32_t __stdcall Lock(std::uint32_t offset, std::uint32_t bytes, void** first,
                                        std::uint32_t* firstBytes, void** second, std::uint32_t* secondBytes,
                                        std::uint32_t flags) = 0;               // +0x2c
    virtual std::int32_t __stdcall Play(std::uint32_t reserved, std::uint32_t priority, std::uint32_t flags) = 0;  // +0x30
    virtual std::int32_t __stdcall SetCurrentPosition() = 0;                    // +0x34
    virtual std::int32_t __stdcall SetFormat(const void* format) = 0;           // +0x38
    virtual std::int32_t __stdcall SetVolume(std::int32_t volume) = 0;          // +0x3c
    virtual std::int32_t __stdcall SetPan(std::int32_t pan) = 0;                // +0x40
    virtual std::int32_t __stdcall SetFrequency() = 0;                          // +0x44
    virtual std::int32_t __stdcall Stop() = 0;                                  // +0x48
    virtual std::int32_t __stdcall Unlock(void* first, std::uint32_t firstBytes, void* second,
                                          std::uint32_t secondBytes) = 0;       // +0x4c
    virtual std::int32_t __stdcall Restore() = 0;                               // +0x50
};

// IDirectSound.
struct DirectSound : IUnknownVirtuals {
    virtual std::int32_t __stdcall CreateSoundBuffer(const SoundBufferDescription* description,
                                                     DirectSoundBuffer** buffer, void* outer) = 0;  // +0x0c
    virtual std::int32_t __stdcall GetCaps() = 0;                                                   // +0x10
    virtual std::int32_t __stdcall DuplicateSoundBuffer(DirectSoundBuffer* original,
                                                        DirectSoundBuffer** copy) = 0;              // +0x14
    virtual std::int32_t __stdcall SetCooperativeLevel(SystemWindow* window, std::uint32_t level) = 0;  // +0x18
};

}  // namespace s3re::game::framework
