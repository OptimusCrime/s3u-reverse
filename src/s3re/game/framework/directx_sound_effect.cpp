// DirectX::CSoundEffect (DirectX\Dsound.cpp; RTTI name): one sample in a
// secondary DirectSound buffer (the "master"), plus duplicate buffers that
// share its memory so that the effect can play several times at once; the
// duplicates' WCValSkipListDict<int, CSoundEffectBuffer> template code; the
// restore-if-active entries of CSoundEffectBuffer and CDirectSound. Layout:
// directx_sound_layout.h; COM slots are byte offsets into
// IDirectSoundBuffer's vtable.
//
// CSoundEffect::CSoundEffect (0x005c2aa0): the dictionary (WCSkipNonTempBase
//   0x60b9f0 with (3, 8, 0), vtable 0x65cf70, its key/value pair's buffer
//   CSoundEffectBuffer(0), vtable 0x65cf54), the master CSoundEffectBuffer(
//   this), +0xb8 = +0xbc = 0, vtable 0x65cf4c (+0xa0 and the format are not
//   set). EAX = this.
// ~CSoundEffect (0x005c2b00): vtable, Unload, ~CDirectSoundBuffer(master),
//   the dictionary's destructor (inlined 0x5c33e0). Callers ignore EAX.
// Unload (0x005c2ce0, vtable slot 0): the dictionary cleared (0x60bd80,
//   which destroys the duplicate buffers), master.Release (virtual slot 1),
//   the file deleted (its virtual slot 0 with 1), +0xa0 = +0xb8 = 0. EAX
//   unused: its only caller is ~CSoundEffect (0x5c2b2b).
// Load (0x005c2ba0): (CSoundFile* file, unused) ret 8: +0xa0 = file;
//   file->Open; GetFormat(&format, &bytes); a temporary block of `bytes`
//   (null: ThrowOutOfMemory("TempBuffer", Dsound.cpp, line 787)); Read(bytes,
//   block); Close; master.SetCreateFlags(DSBCAPS_STATIC), CSecondaryBuffer::
//   Create(format, bytes); Lock(0, bytes, ...) of the whole buffer, the block
//   copied into both parts, Unlock (both checked by CheckResult, "DSLock" /
//   "DSUnlock"); the block freed.
// Restore (0x005c2d20): reloads the sample (Open, a block, Read, Close as
//   in Load, line 827), master.DSRestore (slot 2), fills it as Load does;
//   then for every duplicate: DSRestore, Lock, copy, Unlock, each on its own
//   copy of the duplicate (iterator value 0x5c3640) that is destroyed
//   afterwards. EAX unused.
// Play (0x005c2fc0): (volume, pan, flags) ret 0Ch: if the master is not
//   playing (DSGetStatus): SetPan(pan), SetVolume(volume), Play(0, 0, flags)
//   on it, key 0. Otherwise the key of the last stopped duplicate (key -1
//   if none: a new key from g_soundDuplicateCounter 0x7a0c00, post-
//   incremented, and master.DuplicateInto(the new entry)); then SetPan,
//   SetVolume and Play on that duplicate (each looked up anew: the inlined
//   find/insert twice, operator[] once). Then PurgeStoppedDuplicates. EAX =
//   the key (0 for the master).
// PurgeStoppedDuplicates (0x005c3210): () -> bool (AL). At most once per
//   2,500 ms (timeGetTime against +0xbc, which becomes now): the keys of
//   the stopped duplicates are collected in a WCValOrderedVector<int>(10,
//   5) and removed from the dictionary (0x60be20, which destroys them).
//   True if no duplicate is left and the master is not playing.
// CSoundEffectBuffer::Restore (0x005c28e0, vtable slot 3, what CheckResult
//   calls on DSERR_BUFFERLOST) and CDirectSound slot 1 (0x005c1dc0, what
//   RestoreAll calls): if the application is active (0x5b8c00, 0x5b8c40):
//   effect->Restore / this->slot 3 (CSoundData::Restore); otherwise throw new
//   CAppNotActiveException(string(""), 1) (0x18 bytes; ThrowInfo 0x67aee8;
//   null if operator new fails).
// CSoundEffectBuffer::DuplicateInto (0x005c2a60): (CSoundEffectBuffer* dest)
//   ret 4: dest = *this (operator= 0x5c2120), dest effect = this effect,
//   IUnknown::Release of dest's buffer (unchecked: the reference operator=
//   took), DSDuplicateSoundBuffer(this buffer, &dest buffer), dest effect
//   again. EAX = the effect.
//
// Quirks kept: Load and Restore pass uninitialized locals to Lock (Load's
// first size starts as its `file` argument's slot); if Lock reports
// DSERR_BUFFERLOST (CheckResult restores and returns instead of throwing)
// without writing them, the copies use these values (ours start with the
// file pointer and zeros). Play's lookups write through a null value when
// an insert fails. Known difference: the throwers' message string leaks
// when the exception unwinds (the original's frame frees it), as in the
// other throwers (win32_errors.cpp).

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

namespace s3re::game {

// Our replacements called here.
void Win32_ThrowOutOfMemory(const char* text, const char* file,
                            std::int32_t line);  // framework/win32_errors.cpp
// framework/directx_gamebase.cpp
s3re::game::framework::CApplication* DirectX_GetApplication();
// framework/directx_com_start.cpp
std::uint32_t DirectX_CApplication_IsActive(const s3re::game::framework::CDirectXApplication* self);

namespace {

using framework::CDirectSoundBuffer;
using framework::CSoundEffect;
using framework::CSoundEffectBuffer;

constexpr std::uint32_t kStaticBuffer = 8;     // DSBCAPS_STATIC
constexpr std::uint32_t kLineLoadBlock = 787;  // Dsound.cpp lines of the ThrowOutOfMemory calls
constexpr std::uint32_t kLineRestoreBlock = 827;
constexpr std::uint32_t kPurgeInterval = 2500;  // ms between duplicate purges
constexpr std::int32_t kNewKey = -1;
std::int32_t CheckResult(framework::CDirectSoundBuffer* buffer, std::int32_t hr, const char* where) {
    return buffer->CheckResult(hr, where);
}

bool IsPlaying(framework::CSoundEffectBuffer* buffer) { return buffer->DSGetStatus() != 0; }

// The locked parts of a buffer (Lock's out values).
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

// The sample read from the effect's file into a new block (Load, Restore).
std::uint8_t* ReadSample(CSoundEffect* effect, std::uint32_t line) {
    auto* const block = static_cast<std::uint8_t*>(msvc6::GameOperatorNew(effect->bytes));
    if (block == nullptr) {
        Win32_ThrowOutOfMemory(texts::kTempBuffer.c_str(), texts::kDsoundCppFile.c_str(), line);
    }
    effect->file->Read(effect->bytes, block);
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

// "throw new CAppNotActiveException(string(""), 1)" (also used by the
// DirectDraw wrappers: app_not_active.h).
[[noreturn]] void framework::ThrowAppNotActive() { throw new framework::CAppNotActiveException(texts::kEmpty.c_str()); }

namespace {

bool ApplicationActive() {
    // The application object is the game's DirectX::CApplication.
    const auto* const application = static_cast<const framework::CDirectXApplication*>(DirectX_GetApplication());
    return (DirectX_CApplication_IsActive(application) & 0xFF) == 1;
}

}  // namespace

// ---------------------------------------------------------------------------
// CSoundEffect
// ---------------------------------------------------------------------------

S3RE_METHOD(0x005c2aa0, framework::CSoundEffect::CSoundEffect);

// Purpose: constructor of a sound effect (no sample loaded yet).
framework::CSoundEffect::CSoundEffect() : master(this), bytes(0), lastPurge(0) {}

S3RE_METHOD(0x005c2b00, framework::CSoundEffect::Destroy);

// Purpose: destructor of a sound effect: releases its buffers and file.
void framework::CSoundEffect::Destroy() { this->~CSoundEffect(); }

framework::CSoundEffect::~CSoundEffect() noexcept(false) { CSoundEffect::Unload(); }

S3RE_METHOD(0x005c2ce0, framework::CSoundEffect::Unload);

// Purpose: releases the effect's buffers and deletes its sound file.
void framework::CSoundEffect::Unload() {
    duplicates.Clear();
    master.Release();
    delete file;
    file = nullptr;
    bytes = 0;
}

S3RE_METHOD(0x005c2ba0, framework::CSoundEffect::Load);

// Purpose: loads a sample from a sound file into the effect's own
// DirectSound buffer (the effect keeps the file for restoring).
void framework::CSoundEffect::Load(framework::CSoundFile* file, std::uint32_t /*unused*/) {
    CSoundEffect* const effect = this;
    effect->file = file;
    effect->file->Open();
    effect->file->GetFormat(&effect->format, &effect->bytes);
    std::uint8_t* const block = ReadSample(effect, kLineLoadBlock);
    effect->master.SetCreateFlags(kStaticBuffer);
    effect->master.Create(&effect->format, effect->bytes);
    LockedParts parts{nullptr, 0, nullptr, 0};
    LockBuffer(&effect->master, effect->bytes, &parts);
    CopyIntoParts(parts, block);
    UnlockBuffer(&effect->master, parts);
    msvc6::GameOperatorDelete(block);
}

S3RE_METHOD(0x005c2d20, framework::CSoundEffect::Restore);

// Purpose: refills the effect's buffers from its file after DirectSound
// lost their memory.
std::uint32_t framework::CSoundEffect::Restore() {
    CSoundEffect* const effect = this;
    effect->file->Open();
    std::uint8_t* const block = ReadSample(effect, kLineRestoreBlock);
    effect->master.DSRestore();
    LockedParts parts{nullptr, 0, nullptr, 0};  // uninitialized in the original
    LockBuffer(&effect->master, effect->bytes, &parts);
    CopyIntoParts(parts, block);
    UnlockBuffer(&effect->master, parts);
    for (auto& [key, duplicate] : effect->duplicates) {
        duplicate.DSRestore();
        LockBuffer(&duplicate, effect->bytes, &parts);
        CopyIntoParts(parts, block);
        UnlockBuffer(&duplicate, parts);
    }
    msvc6::GameOperatorDelete(block);
    return 0;  // callers ignore EAX
}

S3RE_METHOD(0x005c2fc0, framework::CSoundEffect::Play);

// Purpose: plays the effect with a volume and pan: on its own buffer if
// that is idle, else on a stopped duplicate, else on a new duplicate.
// Returns the key of the buffer used (0 for the effect's own).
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

// Purpose: at most every 2.5 s, deletes the duplicate buffers that have
// stopped; true when the effect is idle (no duplicates, its own buffer
// stopped), so that the sound data may delete it.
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
    return idle;  // AL (callers test only AL); the vector is destroyed on the way out
}

// ---------------------------------------------------------------------------
// CSoundEffectBuffer, CDirectSound: restoring
// ---------------------------------------------------------------------------

S3RE_METHOD(0x005c28e0, framework::CSoundEffectBuffer::Restore);

// Purpose: a lost effect buffer: refills its effect if the game is the
// active application, else throws "application not active".
std::uint32_t framework::CSoundEffectBuffer::Restore() {
    if (!ApplicationActive()) {
        framework::ThrowAppNotActive();
    }
    return effect->Restore();
}

std::uint32_t framework::CSoundEffectBuffer::RestoreAll() { return Restore(); }

S3RE_METHOD(0x005c1dc0, framework::CDirectSound::RestoreIfActive);

// Purpose: restores every sound buffer (the subclass's slot 3, CSoundData::
// Restore) if the game is the active application, else throws.
std::uint32_t framework::CDirectSound::RestoreIfActive() {
    if (!ApplicationActive()) {
        framework::ThrowAppNotActive();
    }
    return Restore();
}

S3RE_METHOD(0x005c2a60, framework::CSoundEffectBuffer::DuplicateInto);

// Purpose: makes `dest` a duplicate of this buffer (a second DirectSound
// buffer on the same sample memory).
framework::CSoundEffect* framework::CSoundEffectBuffer::DuplicateInto(s3re::game::framework::CSoundEffectBuffer* dest) {
    *dest = *this;
    dest->buffer->Release();
    g_directSound.get()->DSDuplicateSoundBuffer(buffer, &dest->buffer);
    dest->effect = effect;
    return effect;
}

}  // namespace s3re::game
