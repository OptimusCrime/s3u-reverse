// DirectX::CSoundEffect (the original's DirectX\Dsound.cpp): one sample in a secondary DirectSound buffer (the
// "master"), plus duplicate buffers that share its memory so that the effect can play several times at once; and how
// lost buffers are filled again.

#include "game/framework/directx_com_start.h"
#include "game/framework/directx_gamebase.h"
#include "game/framework/win32_errors.h"
#include "containers/vector.h"
#include "game/framework/exceptions.h"
#include "game/framework/directx_sound.h"
#include "game/framework/app_not_active.h"
#include "game/framework/directx_sound_layout.h"

#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "game/strings.h"
#include "game/framework/direct_sound.h"
#include "game/framework/framework_layout.h"
#include "system/clock.h"
#include "system/compiler.h"

#include <cstdint>
#include <cstring>
#include <memory>
#include <utility>
#include <vector>

namespace s3re::game {

namespace {

using framework::CSoundEffect;
using framework::CSoundEffectBuffer;

constexpr std::uint32_t kStaticBuffer = 8;      // DSBCAPS_STATIC
constexpr std::uint32_t kPurgeInterval = 2500;  // ms between duplicate purges
constexpr std::int32_t kNewKey = -1;
std::int32_t CheckResult(framework::CDirectSoundBuffer* buffer, std::int32_t hr, const char* where) {
    return buffer->CheckResult(hr, where);
}

bool IsPlaying(framework::CSoundEffectBuffer* buffer) { return buffer->DSGetStatus() != 0; }

// The parts of a buffer that Lock gives: two, when the locked range goes past its end.
struct LockedParts {
    void* first;
    std::uint32_t firstBytes;
    void* second;
    std::uint32_t secondBytes;
};

void LockBuffer(framework::CSoundEffectBuffer* buffer, std::uint32_t bytes, LockedParts* parts) {
    const std::int32_t hr =
        buffer->buffer->Lock(0, bytes, &parts->first, &parts->firstBytes, &parts->second, &parts->secondBytes, 0);
    CheckResult(buffer, hr, texts::kDSLock);
}

void CopyIntoParts(const LockedParts& parts, const std::uint8_t* block) {
    std::memcpy(parts.first, block, parts.firstBytes);
    std::memcpy(parts.second, block + parts.firstBytes, parts.secondBytes);
}

void UnlockBuffer(framework::CSoundEffectBuffer* buffer, const LockedParts& parts) {
    const std::int32_t hr = buffer->buffer->Unlock(parts.first, parts.firstBytes, parts.second, parts.secondBytes);
    CheckResult(buffer, hr, texts::kDSUnlock);
}

// The sample from the effect's opened file.
std::vector<std::uint8_t> ReadSample(CSoundEffect* effect) {
    std::vector<std::uint8_t> block(effect->bytes);
    effect->file->Read(effect->bytes, block.data());
    effect->file->Close();
    return block;
}

void SetPan(framework::CSoundEffectBuffer* buffer, std::int32_t pan) {
    CheckResult(buffer, buffer->buffer->SetPan(pan), texts::kDSSetPan);
}

void SetVolume(framework::CSoundEffectBuffer* buffer, std::int32_t volume) {
    CheckResult(buffer, buffer->buffer->SetVolume(volume), texts::kDSSetVolume);
}

void PlayBuffer(framework::CSoundEffectBuffer* buffer, std::uint32_t flags) {
    CheckResult(buffer, buffer->buffer->Play(0, 0, flags), texts::kDSPlay);
}

}  // namespace

[[noreturn]] void framework::ThrowAppNotActive() { throw new framework::CAppNotActiveException(texts::kEmpty.c_str()); }

namespace {

bool ApplicationActive() {
    const auto* const application = static_cast<const framework::CDirectXApplication*>(DirectX_GetApplication());
    return (DirectX_CApplication_IsActive(application) & 0xFF) == 1;
}

}  // namespace

// --- CSoundEffect

S3RE_METHOD(0x005c2aa0, framework::CSoundEffect::CSoundEffect);

framework::CSoundEffect::CSoundEffect() : master(this), bytes(0), lastPurge(0) {}

S3RE_METHOD(0x005c2b00, framework::CSoundEffect::~CSoundEffect);

framework::CSoundEffect::~CSoundEffect() noexcept(false) { CSoundEffect::Unload(); }

S3RE_METHOD(0x005c2ce0, framework::CSoundEffect::Unload);

// Releases the effect's buffers and deletes its sound file.
void framework::CSoundEffect::Unload() {
    duplicates.Clear();
    master.Release();
    file.reset();
    bytes = 0;
}

S3RE_METHOD(0x005c2ba0, framework::CSoundEffect::Load);

// Loads a sample from a sound file into the effect's own DirectSound buffer (the effect keeps the file for restoring).
void framework::CSoundEffect::Load(std::unique_ptr<CSoundFile> soundFile, std::uint32_t /*unused*/) {
    CSoundEffect* const effect = this;
    effect->file = std::move(soundFile);
    effect->file->Open();
    effect->file->GetFormat(&effect->format, &effect->bytes);
    const std::vector<std::uint8_t> block = ReadSample(effect);
    effect->master.SetCreateFlags(kStaticBuffer);
    effect->master.Create(&effect->format, effect->bytes);
    LockedParts parts{nullptr, 0, nullptr, 0};
    LockBuffer(&effect->master, effect->bytes, &parts);
    CopyIntoParts(parts, block.data());
    UnlockBuffer(&effect->master, parts);
}

S3RE_METHOD(0x005c2d20, framework::CSoundEffect::Restore);

// Refills the effect's buffers from its file after DirectSound lost their memory.
std::uint32_t framework::CSoundEffect::Restore() {
    CSoundEffect* const effect = this;
    effect->file->Open();
    const std::vector<std::uint8_t> block = ReadSample(effect);
    effect->master.DSRestore();
    LockedParts parts{nullptr, 0, nullptr, 0};
    LockBuffer(&effect->master, effect->bytes, &parts);
    CopyIntoParts(parts, block.data());
    UnlockBuffer(&effect->master, parts);
    for (auto& [key, duplicate] : effect->duplicates) {
        duplicate.DSRestore();
        LockBuffer(&duplicate, effect->bytes, &parts);
        CopyIntoParts(parts, block.data());
        UnlockBuffer(&duplicate, parts);
    }
    return 0;
}

S3RE_METHOD(0x005c2fc0, framework::CSoundEffect::Play);

// Plays the effect with a volume and pan: on its own buffer if that is idle, else on a stopped duplicate, else on a new
// duplicate. Returns the key of the buffer used (0 for the effect's own).
std::int32_t framework::CSoundEffect::Play(std::int32_t volume, std::int32_t pan, std::uint32_t flags) {
    CSoundEffect* const effect = this;
    std::int32_t key = kNewKey;
    if (!IsPlaying(&effect->master)) {
        key = 0;
        SetPan(&effect->master, pan);
        SetVolume(&effect->master, volume);
        PlayBuffer(&effect->master, flags);
    } else {
        for (auto& [duplicateKey, duplicate] : effect->duplicates) {
            if (!IsPlaying(&duplicate)) {
                key = duplicateKey;
            }
        }
        if (key == kNewKey) {
            key = static_cast<std::int32_t>(g_soundDuplicateCounter);
            g_soundDuplicateCounter = g_soundDuplicateCounter + 1;
            effect->duplicates.Insert(key, CSoundEffectBuffer(nullptr));
            effect->master.DuplicateInto(effect->duplicates.Find(key));
        }
        CSoundEffectBuffer* const duplicate = effect->duplicates.Find(key);
        SetPan(duplicate, pan);
        SetVolume(duplicate, volume);
        PlayBuffer(duplicate, flags);
    }
    effect->PurgeStoppedDuplicates();
    return key;
}

S3RE_METHOD(0x005c3210, framework::CSoundEffect::PurgeStoppedDuplicates);

// At most every 2.5 s, deletes the duplicate buffers that have stopped; true when the effect is idle (no duplicates,
// its own buffer stopped), so that the sound data may delete it.
std::uint32_t framework::CSoundEffect::PurgeStoppedDuplicates() {
    CSoundEffect* const effect = this;
    containers::Vector<int> keys;
    std::uint8_t idle = 0;
    const std::uint32_t now = Milliseconds();
    if (now - effect->lastPurge >= kPurgeInterval) {
        effect->lastPurge = now;
        for (auto& [key, duplicate] : effect->duplicates) {
            if (!IsPlaying(&duplicate)) {
                keys.Append(key);
            }
        }
        for (const int key : keys) {
            effect->duplicates.Remove(key);
        }
    }
    if (effect->duplicates.empty() && !IsPlaying(&effect->master)) {
        idle = 1;
    }
    return idle;
}

// --- CSoundEffectBuffer, CDirectSound: restoring

S3RE_METHOD(0x005c28e0, framework::CSoundEffectBuffer::Restore);

// A lost effect buffer: refills its effect if the game is the active application, else throws "application not active".
std::uint32_t framework::CSoundEffectBuffer::Restore() {
    if (!ApplicationActive()) {
        framework::ThrowAppNotActive();
    }
    return effect->Restore();
}

std::uint32_t framework::CSoundEffectBuffer::RestoreAll() { return Restore(); }

S3RE_METHOD(0x005c1dc0, framework::CDirectSound::RestoreIfActive);

// Restores every sound buffer if the game is the active application, else throws.
std::uint32_t framework::CDirectSound::RestoreIfActive() {
    if (!ApplicationActive()) {
        framework::ThrowAppNotActive();
    }
    return Restore();
}

S3RE_METHOD(0x005c2a60, framework::CSoundEffectBuffer::DuplicateInto);

// Makes `dest` a duplicate of this buffer (a second DirectSound buffer on the same sample memory).
framework::CSoundEffect* framework::CSoundEffectBuffer::DuplicateInto(s3re::game::framework::CSoundEffectBuffer* dest) {
    *dest = *this;
    dest->buffer->Release();
    g_directSound.get()->DSDuplicateSoundBuffer(buffer, &dest->buffer);
    dest->effect = effect;
    return effect;
}

}  // namespace s3re::game
