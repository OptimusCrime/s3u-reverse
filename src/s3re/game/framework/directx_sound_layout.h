#pragma once

// Layouts of the DirectSound effect classes (DirectX\Dsound.cpp; names from
// RTTI): the sound file wrappers DirectX::CSoundFile / CMemorySoundFile, the
// effect DirectX::CSoundEffect with its dictionary of duplicate buffers,
// and DirectX::CDirectSoundException. Code: directx_sound_files.cpp,
// directx_sound_effect.cpp; the buffer classes: framework_layout.h.

#include "game/fileformats/map_file.h"
#include "game/framework/framework_layout.h"
#include "msvc6/string.h"
#include "msvc6/virtual_class.h"
#include "watcom/value_skip_list.h"

#include <cstddef>
#include <cstdint>

namespace s3re::game::framework {

// WAVEFORMATEX as the game copies it (0x12 bytes, cbSize included).
#pragma pack(push, 1)
struct WaveFormat {
    std::uint16_t formatTag;       // +0x00 1 = PCM
    std::uint16_t channels;        // +0x02
    std::uint32_t samplesPerSec;   // +0x04
    std::uint32_t avgBytesPerSec;  // +0x08
    std::uint16_t blockAlign;      // +0x0c
    std::uint16_t bitsPerSample;   // +0x0e
    std::uint16_t extraSize;       // +0x10 cbSize
};
#pragma pack(pop)
static_assert(sizeof(WaveFormat) == 0x12);

// DirectX::CSoundFile (vtable 0x65cf08: 0 scalar deleting destructor,
// 1..4 pure: Open, Close, GetFormat, Read): an abstract sound source with
// a name.
struct CSoundFile {
    explicit CSoundFile(const msvc6::String* fileName);  // 0x5c2270
    CSoundFile(const CSoundFile&) = delete;
    CSoundFile& operator=(const CSoundFile&) = delete;
    virtual ~CSoundFile() noexcept(false);                                             // slot 0 (0x5c23b0); 0x5c23d0
    virtual void Open() = 0;                                                           // slot 1
    virtual void Close() = 0;                                                          // slot 2
    virtual void GetFormat(WaveFormat* format, std::uint32_t* bytes) = 0;              // slot 3
    virtual void* Read(std::uint32_t count, void* dest) = 0;                           // slot 4
    S3RE_GAME_HEAP_OPERATORS

    // (the vptr)          // +0x00
    msvc6::String name;    // +0x04
};
static_assert(sizeof(void*) != 4 || offsetof(CSoundFile, name) == 0x04);
static_assert(sizeof(void*) != 4 || sizeof(CSoundFile) == 0x14);

// DirectX::CMemorySoundFile (0x38 bytes, vtable 0x65cf20: 0 scalar deleting
// destructor 0x5c2780, 1 Open and 2 Close 0x5c27b0 (rewind), 3 GetFormat
// 0x5c27c0, 4 Read 0x5c2800): a sample in memory (the mapped SND file).
#pragma pack(push, 1)
struct CMemorySoundFile : CSoundFile {
    CMemorySoundFile(const void* sourceFormat, const void* samples, std::uint32_t sampleBytes,
                     std::uint32_t conversion);  // 0x5c24e0
    // No destructor of its own (slot 0, 0x5c2780: ~CSoundFile through a jump).
    void Open() override { Rewind(); }   // slot 1 (0x5c27b0)
    void Close() override { Rewind(); }  // slot 2 (0x5c27b0)
    void GetFormat(WaveFormat* format, std::uint32_t* bytes) override;           // slot 3 (0x5c27c0)
    void* Read(std::uint32_t count, void* dest) override;                        // slot 4 (0x5c2800)

    WaveFormat format;        // +0x14 as converted by the constructor
    std::uint8_t pad26[2];    // +0x26
    const std::uint8_t* data;  // +0x28 the PCM data
    std::uint32_t bytes;      // +0x2c the size Read delivers in total
    std::uint32_t position;   // +0x30 bytes of `data` already read
    std::uint32_t mode;       // +0x34 1 copy, 2 16 -> 8 bit, 4 16 -> 8 bit and half the rate

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CMemorySoundFile* Construct(const void* format, const void* data, std::uint32_t bytes, std::uint32_t mode);
    void Rewind();
    // </generated methods>
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(CMemorySoundFile, format) == 0x14);
static_assert(sizeof(void*) != 4 || offsetof(CMemorySoundFile, data) == 0x28);
static_assert(sizeof(void*) != 4 || offsetof(CMemorySoundFile, mode) == 0x34);
static_assert(sizeof(void*) != 4 || sizeof(CMemorySoundFile) == 0x38);

// A sound effect's duplicate buffers by key (vtable 0x65cf54).
using EffectBufferDict = watcom::WCValSkipListDict<int, CSoundEffectBuffer>;
static_assert(sizeof(void*) != 4 || sizeof(EffectBufferDict) == 0x8c);

// DirectX::CSoundEffect (0xc0 bytes, vtable 0x65cf4c: 0 Unload 0x5c2ce0):
// one sample in a secondary buffer, plus duplicates of it for playing it
// several times at once.
#pragma pack(push, 1)
struct CSoundEffect {
    CSoundEffect();                                // 0x5c2aa0
    CSoundEffect(const CSoundEffect&) = delete;
    CSoundEffect& operator=(const CSoundEffect&) = delete;
    ~CSoundEffect() noexcept(false);               // 0x5c2b00 (not virtual)
    virtual void Unload();                         // slot 0 (0x5c2ce0)
    S3RE_GAME_HEAP_OPERATORS

    // (the vptr)                 // +0x00
    EffectBufferDict duplicates;  // +0x04 key -> duplicate buffer (keys from g_soundDuplicateCounter)
    CSoundEffectBuffer master;    // +0x90 the buffer the sample is loaded into
    CSoundFile* file;             // +0xa0 (owned; not set by the constructor)
    WaveFormat format;            // +0xa4 from the file
    std::uint8_t padb6[2];        // +0xb6
    std::uint32_t bytes;          // +0xb8 the sample's size in the buffer
    std::uint32_t lastPurge;      // +0xbc timeGetTime of the last duplicate purge

    // <generated methods: python tools/class_methods.py gen>
    s3re::game::framework::CSoundEffect* Construct();
    void Destroy();
    void Load(s3re::game::framework::CSoundFile* file, std::uint32_t unused);
    std::int32_t Play(std::int32_t volume, std::int32_t pan, std::uint32_t flags);
    std::uint32_t PurgeStoppedDuplicates();
    std::uint32_t Restore();
    // </generated methods>
};
#pragma pack(pop)
static_assert(sizeof(void*) != 4 || offsetof(CSoundEffect, duplicates) == 0x04);
static_assert(sizeof(void*) != 4 || offsetof(CSoundEffect, master) == 0x90);
static_assert(sizeof(void*) != 4 || offsetof(CSoundEffect, file) == 0xa0);
static_assert(sizeof(void*) != 4 || offsetof(CSoundEffect, format) == 0xa4);
static_assert(sizeof(void*) != 4 || offsetof(CSoundEffect, bytes) == 0xb8);
static_assert(sizeof(void*) != 4 || offsetof(CSoundEffect, lastPurge) == 0xbc);
static_assert(sizeof(void*) != 4 || sizeof(CSoundEffect) == 0xc0);

// DirectX::CDirectSoundException (0x20 bytes, vtable 0x65cea4: 0 scalar
// deleting destructor, 1 Describe; virtual base Win32::CRunTimeError via
// the vbtable 0x65ceac).
struct CDirectSoundException : CRunTimeError {
    CDirectSoundException(std::int32_t result, const char* where);         // 0x5c15d0
    msvc6::String* Describe(msvc6::String* result) override;  // 0x5c1930

    std::int32_t result;  // +0x18 the HRESULT
    const char* where;    // +0x1c the call's name ("CDirectSoundBuffer::DSPlay", ...)
};
static_assert(sizeof(void*) != 4 || sizeof(CDirectSoundException) == 0x20);

}  // namespace s3re::game::framework
#include "game/framework/sound_effect_methods.h"
#include "game/framework/memory_sound_file_methods.h"
