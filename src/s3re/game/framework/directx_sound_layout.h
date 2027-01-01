#pragma once

// The sound effects (the original's DirectX\Dsound.cpp; names from its RTTI): where samples come from, an effect with
// its duplicate buffers, and the exception of a failed call. Code: directx_sound_files.cpp, directx_sound_effect.cpp;
// the buffer classes: framework_layout.h.

#include "containers/dictionary.h"
#include "game/fileformats/map_file.h"
#include "game/framework/framework_layout.h"
#include "game/framework/wave_format.h"
#include "msvc6/virtual_class.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <memory>

namespace s3re::game::framework {

// DirectX::CSoundFile: an abstract sound source with a name.
struct CSoundFile {
    explicit CSoundFile(const std::string& fileName);  // 0x5c2270
    CSoundFile(const CSoundFile&) = delete;
    CSoundFile& operator=(const CSoundFile&) = delete;
    virtual ~CSoundFile() noexcept(false);  // 0x5c23d0
    virtual void Open() = 0;
    virtual void Close() = 0;
    virtual void GetFormat(WaveFormat* format, std::uint32_t* bytes) = 0;
    virtual void Read(std::uint32_t count, void* dest) = 0;

    std::string name;
};

// DirectX::CMemorySoundFile: a sample in memory (the mapped SND file).
#pragma pack(push, 1)
struct CMemorySoundFile : CSoundFile {
    CMemorySoundFile(const void* sourceFormat, const void* samples, std::uint32_t sampleBytes,
                     std::uint32_t conversion);                         // 0x5c24e0
    void Open() override { Rewind(); }                                  // 0x5c27b0
    void Close() override { Rewind(); }                                 // 0x5c27b0
    void GetFormat(WaveFormat* format, std::uint32_t* bytes) override;  // 0x5c27c0
    void Read(std::uint32_t count, void* dest) override;                // 0x5c2800

    WaveFormat format;  // as converted by the constructor
    std::uint8_t pad26[2];
    const std::uint8_t* data;  // the PCM data
    std::uint32_t bytes;       // the size Read delivers in total
    std::uint32_t position;    // bytes of `data` already read
    std::uint32_t mode;        // 1 copy, 2 16 -> 8 bit, 4 16 -> 8 bit and half the rate

    void Rewind();
};
#pragma pack(pop)

// DirectX::CSoundEffect: one sample in a secondary buffer, plus duplicates of it for playing it several times at once.
struct CSoundEffect {
    CSoundEffect();  // 0x5c2aa0
    CSoundEffect(const CSoundEffect&) = delete;
    CSoundEffect& operator=(const CSoundEffect&) = delete;
    ~CSoundEffect() noexcept(false);  // 0x5c2b00
    virtual void Unload();            // 0x5c2ce0

    // the duplicates by their keys (from g_soundDuplicateCounter)
    containers::Dictionary<std::int32_t, CSoundEffectBuffer> duplicates;
    CSoundEffectBuffer master;  // the buffer the sample is loaded into
    std::unique_ptr<CSoundFile> file;
    WaveFormat format;  // from the file
    std::uint8_t padb6[2];
    std::uint32_t bytes;      // the sample's size in the buffer
    std::uint32_t lastPurge;  // timeGetTime of the last duplicate purge

    void Load(std::unique_ptr<CSoundFile> soundFile, std::uint32_t unused);
    void Play(std::int32_t volume, std::int32_t pan, std::uint32_t flags);
    std::uint32_t PurgeStoppedDuplicates();
    std::uint32_t Restore();
};

// DirectX::CDirectSoundException: a failed DirectSound call.
struct CDirectSoundException : CRunTimeError {
    CDirectSoundException(std::int32_t result, const char* where);  // 0x5c15d0
    std::string Describe() const override;                          // 0x5c1930
    std::uint32_t GetCode() const override { return static_cast<std::uint32_t>(result); }

    std::int32_t result;  // the HRESULT
    const char* where;    // the call's name ("CDirectSoundBuffer::DSPlay", ...)
};

}  // namespace s3re::game::framework
