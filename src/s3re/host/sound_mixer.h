#pragma once

// Our own DirectSound (sound_mixer.cpp): the part of it the game uses, mixed
// here. For systems without DirectSound; on Windows only when asked for
// (S3RE_OWN_SOUND=1).

#include <cstddef>
#include <cstdint>
#include <functional>

namespace s3re::game::framework {
struct DirectSound;
}

namespace s3re::host {

inline constexpr std::uint32_t kMixRate = 44100;  // frames per second, 16-bit stereo

// What plays the mix: a stream that asks for the next frames (2 samples each)
// whenever it needs them, from a thread of its own, until it is destroyed.
struct SoundOutput {
    virtual ~SoundOutput() = default;
};
using FillSound = std::function<void(std::int16_t* samples, std::size_t frames)>;
// The system's (sound_output.cpp); null without a sound device.
SoundOutput* OpenSoundOutput(FillSound fill);

// `open` makes the output and `audible` says whether the game's window
// (SetCooperativeLevel's) is the active one: a background program is silent.
using OpenOutput = std::function<SoundOutput*(FillSound)>;
using IsAudible = std::function<bool(void* window)>;
// Null when there is no output.
game::framework::DirectSound* CreateOwnDirectSound(const OpenOutput& open, IsAudible audible);

// DirectSoundCreate with ours, and whether the game is to use it.
std::int32_t __stdcall OwnDirectSoundCreate(const void* device, void** sound, void* outer);
bool UseOwnDirectSound();

}  // namespace s3re::host
