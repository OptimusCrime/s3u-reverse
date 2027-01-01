// The DirectSound wrapper classes: DirectX::CDirectSound, the buffer classes
// CDirectSoundBuffer, CPrimaryBuffer, CSecondaryBuffer and CSoundEffectBuffer, and the check that turns a failed call
// into an exception. The DirectSound they talk to is ours (host/sound_mixer.cpp).

#include "game/framework/direct_sound.h"
#include "game/framework/directx_sound.h"
#include "game/framework/win32_api_idioms.h"
#include "game/framework/directx_sound_layout.h"

#include "game/framework/framework_layout.h"
#include "game/globals.h"
#include "game/tables.h"
#include "game/texts.h"
#include "registration.h"
#include "system/program.h"

#include <cstdint>

namespace s3re::game {

namespace {

using framework::CDirectSound;
using framework::CDirectSoundBuffer;
using framework::CSecondaryBuffer;
using framework::CSoundEffectBuffer;

constexpr std::int32_t kNotImplemented = static_cast<std::int32_t>(0x80004001);  // E_NOTIMPL
constexpr std::int32_t kBufferLost = static_cast<std::int32_t>(0x88780096);      // DSERR_BUFFERLOST
constexpr std::uint32_t kStatusPlaying = 1;                                      // DSBSTATUS_PLAYING

constexpr std::uint32_t kPrimaryFlags = 0x81;    // DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRLVOLUME
constexpr std::uint32_t kSecondaryFlags = 0xe0;  // DSBCAPS_CTRLFREQUENCY | DSBCAPS_CTRLPAN | DSBCAPS_CTRLVOLUME

}  // namespace

S3RE_FUNCTION(0x005c1c10, DirectX_DSErrorText);

// The name of a DirectSound error code, for the error message of a failed sound call.
const char* DirectX_DSErrorText(std::int32_t hr) {
    for (const DSErrorName& entry : g_dsErrorNames.get()) {
        if (entry.code == static_cast<std::uint32_t>(hr)) {
            return entry.text;
        }
    }
    return texts::kDSUnknownError.c_str();
}

S3RE_FUNCTION(0x005c1c40, DirectX_CheckDSResult);

// Turns any DirectSound result but DS_OK, success codes included, into a CDirectSoundException with the code and the
// call's name.
std::uint32_t DirectX_CheckDSResult(void* /*self*/, std::int32_t hr, const char* where) {
    if (hr != 0) {
        throw new framework::CDirectSoundException(hr, where);
    }
    return 0;
}

// --- CDirectSound

S3RE_METHOD(0x005c1cc0, framework::CDirectSound::CDirectSound);

// Not connected yet; it becomes the one the sound buffers use.
framework::CDirectSound::CDirectSound() : sound(nullptr) { g_directSound = this; }

void framework::CDirectSound::ReleaseBuffers() {}

std::uint32_t framework::CDirectSound::Restore() { return 0; }

S3RE_METHOD(0x005c1da0, framework::CDirectSound::Disconnect);

// Releases the DirectSound object (after the subclass released its buffers).
void framework::CDirectSound::Disconnect() {
    ReleaseBuffers();
    sound->Release();
    sound = nullptr;
}

framework::CDirectSound::~CDirectSound() noexcept(false) {
    if (sound != nullptr) {
        Disconnect();
    }
    g_directSound = nullptr;
}

S3RE_METHOD(0x005c1d20, framework::CDirectSound::Connect);

// Loads dsound.dll and creates the DirectSound object for a sound device (null: the default device).
std::uint32_t framework::CDirectSound::Connect(const void* device) {
    void* const library = OpenLibrary(texts::kDsoundDll);
    if (library == nullptr) {
        DirectX_CheckDSResult(&this->sound, kNotImplemented, texts::kDSConnect1);
    }
    using CreateFn = std::int32_t (*)(const void* device, void** sound, void* outer);
    const auto create = framework::ProcedureAs<CreateFn>(FunctionInLibrary(library, texts::kDirectSoundCreate));
    if (create == nullptr) {
        DirectX_CheckDSResult(&this->sound, kNotImplemented, texts::kDSConnect2);
    }
    void* sound = this;
    const std::int32_t hr = create(device, &sound, nullptr);
    DirectX_CheckDSResult(&this->sound, hr, texts::kDSConnect3);
    this->sound = static_cast<framework::DirectSound*>(sound);
    return 0;
}

S3RE_METHOD(0x005c1f40, framework::CDirectSound::DSDuplicateSoundBuffer);

// Makes a second DirectSound buffer that shares an existing one's sound data (to play the same effect several times at
// once).
std::uint32_t framework::CDirectSound::DSDuplicateSoundBuffer(framework::DirectSoundBuffer* original,
                                                              framework::DirectSoundBuffer** copy) {
    const std::int32_t hr = sound->DuplicateSoundBuffer(original, copy);
    return DirectX_CheckDSResult(&sound, hr, texts::kDSDuplicateSoundBuffer);
}

// --- CDirectSoundBuffer

S3RE_METHOD(0x005c2030, framework::CDirectSoundBuffer::Release);

// Releases the DirectSound buffer and forgets it.
std::uint32_t framework::CDirectSoundBuffer::Release() {
    const std::uint32_t references = buffer->Release();
    buffer = nullptr;
    return references;
}

S3RE_METHOD(0x005c1fe0, framework::CDirectSoundBuffer::~CDirectSoundBuffer);

framework::CDirectSoundBuffer::~CDirectSoundBuffer() noexcept(false) {
    if (buffer != nullptr) {
        CDirectSoundBuffer::Release();
    }
}

S3RE_METHOD(0x005c1fb0, framework::CDirectSoundBuffer::CDirectSoundBuffer);

// Both share the DirectSound buffer, which gets one more reference.
framework::CDirectSoundBuffer::CDirectSoundBuffer(const CDirectSoundBuffer& other)
    : buffer(other.buffer), createFlags(other.createFlags) {
    if (buffer != nullptr) {
        buffer->AddRef();
    }
}

framework::CDirectSoundBuffer& framework::CDirectSoundBuffer::operator=(const CDirectSoundBuffer& other) {
    if (this != &other) {
        buffer = other.buffer;
        createFlags = other.createFlags;
        if (buffer != nullptr) {
            buffer->AddRef();
        }
    }
    return *this;
}

S3RE_METHOD(0x005c2000, framework::CDirectSoundBuffer::CheckResult);

// Checks the result of a call on a sound buffer: a lost buffer restores all sound buffers, other failures become the
// game's exception.
std::int32_t framework::CDirectSoundBuffer::CheckResult(std::int32_t hr, const char* where) {
    if (hr == kBufferLost) {
        RestoreAll();
        return hr;
    }
    return static_cast<std::int32_t>(DirectX_CheckDSResult(&buffer, hr, where));
}

S3RE_METHOD(0x005c2050, framework::CDirectSoundBuffer::SetCreateFlags);

// Sets extra DSBCAPS flags for when the buffer is created.
void framework::CDirectSoundBuffer::SetCreateFlags(std::uint32_t flags) { createFlags = flags; }

S3RE_FUNCTION(0x005c2060, DirectX_CDirectSoundBuffer_DSCreateSoundBuffer);

// Creates the DirectSound buffer from a buffer description through the game's DirectSound object.
framework::DirectSoundBuffer* DirectX_CDirectSoundBuffer_DSCreateSoundBuffer(
    framework::CDirectSoundBuffer* self, framework::SoundBufferDescription* description) {
    description->flags |= self->createFlags;
    CDirectSound* const owner = g_directSound.get();
    auto* buffer = static_cast<framework::DirectSoundBuffer*>(static_cast<void*>(description));
    const std::int32_t hr = owner->sound->CreateSoundBuffer(description, &buffer, nullptr);
    DirectX_CheckDSResult(&owner->sound, hr, texts::kDSCreateSoundBuffer);
    self->buffer = buffer;
    return buffer;
}

S3RE_METHOD(0x005c20b0, framework::CDirectSoundBuffer::DSGetStatus);

// Whether the buffer is playing.
std::uint32_t framework::CDirectSoundBuffer::DSGetStatus() {
    std::uint32_t status = 0;
    const std::int32_t hr = buffer->GetStatus(&status);
    CheckResult(hr, texts::kDSGetStatus);
    return (status & kStatusPlaying) != 0 ? 1 : 0;
}

S3RE_METHOD(0x005c20f0, framework::CDirectSoundBuffer::RestoreAll);

// A lost buffer restores every sound buffer through the DirectSound object (if the game is the active application).
std::uint32_t framework::CDirectSoundBuffer::RestoreAll() { return g_directSound.get()->RestoreIfActive(); }

S3RE_METHOD(0x005c2100, framework::CDirectSoundBuffer::DSRestore);

// Restores the memory of a lost DirectSound buffer.
std::uint32_t framework::CDirectSoundBuffer::DSRestore() {
    const std::int32_t hr = buffer->Restore();
    return static_cast<std::uint32_t>(CheckResult(hr, texts::kDSRestore));
}

S3RE_METHOD(0x005c2150, framework::CDirectSoundBuffer::DSGetVolume);

// Reads the buffer's volume (the game's master volume when used on the primary buffer).
std::int32_t framework::CDirectSoundBuffer::DSGetVolume(std::int32_t* volume) {
    const std::int32_t hr = buffer->GetVolume(volume);
    return CheckResult(hr, texts::kDSGetVolume);
}

// --- CPrimaryBuffer, CSecondaryBuffer, CSoundEffectBuffer

S3RE_METHOD(0x005c2180, framework::CPrimaryBuffer::CPrimaryBuffer);

framework::CPrimaryBuffer::CPrimaryBuffer() = default;

S3RE_METHOD(0x005c21c0, framework::CPrimaryBuffer::Create);

// Creates the primary DirectSound buffer.
framework::DirectSoundBuffer* framework::CPrimaryBuffer::Create() {
    framework::SoundBufferDescription desc{sizeof(framework::SoundBufferDescription), kPrimaryFlags, 0, 0, nullptr};
    return DirectX_CDirectSoundBuffer_DSCreateSoundBuffer(this, &desc);
}

S3RE_METHOD(0x005c2200, framework::CSecondaryBuffer::CSecondaryBuffer);

framework::CSecondaryBuffer::CSecondaryBuffer() = default;

framework::CSecondaryBuffer::CSecondaryBuffer(const CSecondaryBuffer& other) = default;

S3RE_METHOD(0x005c2220, framework::CSecondaryBuffer::Create);

// Creates a secondary DirectSound buffer for samples of the given format and size, with volume, pan and frequency
// control.
framework::DirectSoundBuffer* framework::CSecondaryBuffer::Create(framework::WaveFormat* format, std::uint32_t bytes) {
    framework::SoundBufferDescription desc{sizeof(framework::SoundBufferDescription), kSecondaryFlags, bytes, 0,
                                           format};
    return DirectX_CDirectSoundBuffer_DSCreateSoundBuffer(this, &desc);
}

S3RE_METHOD(0x005c28b0, framework::CSoundEffectBuffer::CSoundEffectBuffer);

framework::CSoundEffectBuffer::CSoundEffectBuffer(CSoundEffect* owner) : effect(owner) {}

framework::CSoundEffectBuffer::CSoundEffectBuffer(const CSoundEffectBuffer& other) = default;

}  // namespace s3re::game
