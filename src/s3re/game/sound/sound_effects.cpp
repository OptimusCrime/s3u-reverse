// The cache of sound effects: made from a mapped sample on first use, deleted when they have stopped playing. Format:
// re/sound_formats.md.

#include "containers/vector.h"
#include "game/sound/sound_layout.h"

#include "game/debug_log.h"
#include "game/file_view.h"
#include "game/globals.h"
#include "game/texts.h"
#include "msvc6/random.h"
#include "registration.h"
#include "msvc6/game_heap.h"
#include "game/call.h"
#include "game/framework/directx_sound_layout.h"
#include "system/clock.h"
#include "game/framework/game_new.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>

namespace s3re::game {

namespace {

using framework::CSoundEffect;
using sound::CSoundData;
using sound::SndSample;
using sound::SndSound;

constexpr std::uint32_t kAnyVariant = 0xffffffff;
constexpr std::uint32_t kPurgeInterval = 60000;   // ms between full purges
constexpr std::uint32_t kKeepPlayedAgo = 300000;  // the "exactly 300 s ago" exception (quirk)

const SndSound* SoundOf(const CSoundData* sound, std::uint32_t file, std::uint32_t index) {
    return AtFileOffset<SndSound>(sound->views[file], sound->tables[file]->sounds[index]);
}

bool PurgeStoppedDuplicates(CSoundEffect* effect) {
    return static_cast<std::uint8_t>(effect->PurgeStoppedDuplicates()) != 0;
}

// The collection pass over every effect (id -1).
void CollectStoppedEffects(CSoundData* sound, containers::Vector<unsigned>* keys, std::uint32_t now) {
    for (const auto& [key, effect] : sound->effects) {
        if (!PurgeStoppedDuplicates(effect.get())) {
            continue;
        }
        if (now - sound->lastUse.ValueOf(key) != kKeepPlayedAgo) {
            keys->Append(key);
        }
    }
}

// The collection pass over one sound's variants.
void CollectStoppedVariants(CSoundData* sound, containers::Vector<unsigned>* keys, std::uint32_t id,
                            std::uint32_t variant) {
    const std::int32_t file = static_cast<std::int32_t>(id) >> 16;  // sar in this function
    const SndSound* const entry = SoundOf(sound, static_cast<std::uint32_t>(file), id & 0xffff);
    for (std::uint32_t v = 0; v < entry->count; ++v) {
        if (variant != kAnyVariant && variant != v) {
            continue;
        }
        const std::uint32_t key = (id << 24) | v;
        CSoundEffect* const effect = sound->effects.ValueOf(key).get();
        if (PurgeStoppedDuplicates(effect)) {
            keys->Append(key);
        }
    }
}

}  // namespace

S3RE_METHOD(0x005ff700, sound::CSoundData::PurgeEffects);

// Deletes sound effects that have stopped playing (all of them about once a minute, or the variants of one sound), to
// free the memory of their DirectSound buffers.
void sound::CSoundData::PurgeEffects(std::uint32_t id, std::uint32_t variant, std::uint32_t keep) {
    CSoundData* const sound = this;
    const std::uint32_t now = Milliseconds();
    if (id == kAnyVariant && static_cast<std::int32_t>(now - sound->createdTime - kPurgeInterval) <= 0) {
        return;
    }
    containers::Vector<unsigned> keys;
    sound->createdTime = now;
    if (id == kAnyVariant) {
        CollectStoppedEffects(sound, &keys, now);
    } else {
        CollectStoppedVariants(sound, &keys, id, variant);
    }
    for (const unsigned key : keys) {
        if (key == keep) {
            continue;
        }
        sound->effects.Remove(key);
        sound->lastUse.Remove(key);
    }
}

namespace {

// The body of GetEffect (inside the original's try block). `logged` is the
// value the catch block would log.
CSoundEffect* GetEffectBody(CSoundData* sound, std::uint32_t id, std::uint32_t variant, std::uint32_t* logged) {
    if (sound->enabled == 0) {
        return nullptr;
    }
    const std::uint32_t file = id >> 16;
    const SndSound* const entry = SoundOf(sound, file, id & 0xffff);
    if (variant == kAnyVariant) {
        const auto random = static_cast<std::uint32_t>(static_cast<std::int32_t>(msvc6::Rand()));
        variant = random % entry->count;
    }
    const std::uint32_t key = (id << 24) | variant;
    *logged = key;
    if (!sound->effects.Contains(key)) {
        const auto* const sample = AtFileOffset<SndSample>(sound->views[file], entry->variants[variant]);
        auto effect = std::make_unique<framework::CSoundEffect>();
        effect->Load(std::make_unique<framework::CMemorySoundFile>(sample->format, sample->data, sample->size - 0x16,
                                                                   sound->format),
                     1);
        sound->effects.Insert(key, std::move(effect));
    }
    CSoundEffect* const effect = sound->effects.ValueOf(key).get();
    std::uint32_t& lastUse = sound->lastUse.ValueOf(key);
    lastUse = Milliseconds();
    sound->PurgeEffects(kAnyVariant, kAnyVariant, key);
    return effect;
}

}  // namespace

S3RE_METHOD(0x005ff4f0, sound::CSoundData::GetEffect);

// The sound effect object of a sound (and variant) for playing, created from the SND file on first use and cached.
framework::CSoundEffect* sound::CSoundData::GetEffect(std::uint32_t id, std::uint32_t variant) {
    std::uint32_t logged = id;
    try {
        return GetEffectBody(this, id, variant, &logged);
    } catch (...) {
        DebugLog(texts::kGetEffectException, logged);
        throw;
    }
}

}  // namespace s3re::game
