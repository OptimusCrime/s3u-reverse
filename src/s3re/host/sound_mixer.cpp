// Our own DirectSound: the primary buffer, sound buffers with volume and pan,
// duplicates that share their samples. No Windows function is used here; the
// mix goes to a SoundOutput (sound_output.cpp).
//
// The game's sounds are PCM, 8 or 16 bits, mono, at 11,025 to 44,100 Hz
// (CMemorySoundFile halves them for the smaller sound formats). The mix is
// always 16-bit stereo at 44,100 Hz, with values between two samples taken on
// the straight line between them. Volume and pan are attenuations in hundredths
// of a decibel, as DirectSound documents them: a pan to the left (negative)
// makes the right side quieter and leaves the left as it is.
//
// Results are DirectSound's own (compared in sound_mixer_tests.cpp). Buffers are
// never lost, so Restore has nothing to do.

#include "host/sound_mixer.h"

#include "game/framework/direct_sound.h"
#include "game/framework/directx_sound_layout.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

namespace s3re::host {

namespace {

using game::framework::DirectSound;
using game::framework::DirectSoundBuffer;
using game::framework::SoundBufferDescription;
using game::framework::WaveFormat;

constexpr std::int32_t kOk = 0;
constexpr std::int32_t kInvalidParameter = static_cast<std::int32_t>(0x80070057);  // DSERR_INVALIDPARAM
constexpr std::int32_t kInvalidCall = static_cast<std::int32_t>(0x88780032);       // DSERR_INVALIDCALL
constexpr std::int32_t kBadFormat = static_cast<std::int32_t>(0x88780064);         // DSERR_BADFORMAT
constexpr std::int32_t kControlUnavailable = static_cast<std::int32_t>(0x8878001e);  // DSERR_CONTROLUNAVAIL
constexpr std::int32_t kNotSupported = static_cast<std::int32_t>(0x80004001);      // DSERR_UNSUPPORTED
constexpr std::int32_t kNoInterface = static_cast<std::int32_t>(0x80004002);       // E_NOINTERFACE

constexpr std::uint32_t kPrimaryBuffer = 0x01;  // DSBCAPS_PRIMARYBUFFER
constexpr std::uint32_t kControlPan = 0x40;     // DSBCAPS_CTRLPAN
constexpr std::uint32_t kControlVolume = 0x80;  // DSBCAPS_CTRLVOLUME

constexpr std::uint32_t kPlayLooping = 1;    // DSBPLAY_LOOPING
constexpr std::uint32_t kStatusPlaying = 1;  // DSBSTATUS_PLAYING
constexpr std::uint32_t kStatusLooping = 4;  // DSBSTATUS_LOOPING

constexpr std::int32_t kQuietest = -10000;  // DSBVOLUME_MIN, silence
constexpr std::int32_t kPanLimit = 10000;

constexpr std::uint16_t kPcm = 1;
constexpr std::uint32_t kLowestRate = 100;  // DSBFREQUENCY_MIN and MAX
constexpr std::uint32_t kHighestRate = 200000;
constexpr std::uint32_t kSmallestBuffer = 4;  // DSBSIZE_MIN
constexpr std::uint32_t kLargestBuffer = 0x0fffffff;

// The factor of an attenuation in hundredths of a decibel.
float Gain(std::int32_t attenuation) {
    return attenuation <= kQuietest ? 0.0f : static_cast<float>(std::pow(10.0, attenuation / 2000.0));
}

class Buffer;

// What the buffers and the output's thread share.
struct Mixer {
    std::mutex lock;
    std::vector<Buffer*> buffers;
    std::int32_t primaryVolume = 0;
    void* window = nullptr;
    IsAudible audible;

    void Fill(std::int16_t* samples, std::size_t frames);
};

class Buffer final : public DirectSoundBuffer {
public:
    Buffer(std::shared_ptr<Mixer> mixer, std::uint32_t flags, const WaveFormat* format, std::uint32_t bytes)
        : mixer_(std::move(mixer)), flags_(flags) {
        if (format != nullptr) {
            format_ = *format;
            const std::uint8_t silence = format_.bitsPerSample == 8 ? 0x80 : 0;
            samples_ = std::make_shared<std::vector<std::uint8_t>>(bytes, silence);
        }
        Join();
    }
    // A duplicate: the same samples, the settings as they are now, stopped.
    Buffer(const Buffer& other)
        : mixer_(other.mixer_), flags_(other.flags_), format_(other.format_), samples_(other.samples_),
          volume_(other.volume_), pan_(other.pan_) {
        Join();
    }
    Buffer& operator=(const Buffer&) = delete;

    bool Primary() const { return (flags_ & kPrimaryBuffer) != 0; }

    std::int32_t __stdcall QueryInterface(const void*, void** object) override {
        *object = nullptr;
        return kNoInterface;
    }
    std::uint32_t __stdcall AddRef() override {
        std::lock_guard guard(mixer_->lock);
        return ++references_;
    }
    std::uint32_t __stdcall Release() override {
        const std::shared_ptr<Mixer> mixer = mixer_;  // (outlives the buffer)
        {
            std::lock_guard guard(mixer->lock);
            if (--references_ > 0) {
                return references_;
            }
            std::erase(mixer->buffers, this);
        }
        delete this;
        return 0;
    }

    std::int32_t __stdcall GetCaps() override { return kNotSupported; }
    std::int32_t __stdcall GetCurrentPosition() override { return kNotSupported; }
    std::int32_t __stdcall GetFormat() override { return kNotSupported; }
    std::int32_t __stdcall GetPan() override { return kNotSupported; }
    std::int32_t __stdcall GetFrequency() override { return kNotSupported; }
    std::int32_t __stdcall Initialize() override { return kNotSupported; }
    std::int32_t __stdcall SetCurrentPosition() override { return kNotSupported; }
    std::int32_t __stdcall SetFrequency() override { return kNotSupported; }

    std::int32_t __stdcall GetVolume(std::int32_t* volume) override {
        if (volume == nullptr) {
            return kInvalidParameter;
        }
        if ((flags_ & kControlVolume) == 0) {
            return kControlUnavailable;
        }
        std::lock_guard guard(mixer_->lock);
        *volume = Primary() ? mixer_->primaryVolume : volume_;
        return kOk;
    }
    std::int32_t __stdcall SetVolume(std::int32_t volume) override {
        if (volume < kQuietest || volume > 0) {
            return kInvalidParameter;
        }
        if ((flags_ & kControlVolume) == 0) {
            return kControlUnavailable;
        }
        std::lock_guard guard(mixer_->lock);
        (Primary() ? mixer_->primaryVolume : volume_) = volume;
        return kOk;
    }
    std::int32_t __stdcall SetPan(std::int32_t pan) override {
        if (pan < -kPanLimit || pan > kPanLimit) {
            return kInvalidParameter;
        }
        if ((flags_ & kControlPan) == 0) {
            return kControlUnavailable;
        }
        std::lock_guard guard(mixer_->lock);
        pan_ = pan;
        return kOk;
    }

    std::int32_t __stdcall GetStatus(std::uint32_t* status) override {
        if (status == nullptr) {
            return kInvalidParameter;
        }
        std::lock_guard guard(mixer_->lock);
        *status = !playing_ ? 0 : kStatusPlaying | (looping_ ? kStatusLooping : 0);
        return kOk;
    }

    // (The mix has one format; the primary buffer's is accepted and not used.)
    std::int32_t __stdcall SetFormat(const void* format) override {
        if (!Primary()) {
            return kInvalidCall;
        }
        return format == nullptr ? kInvalidParameter : kOk;
    }

    std::int32_t __stdcall Lock(std::uint32_t offset, std::uint32_t bytes, void** first, std::uint32_t* firstBytes,
                                void** second, std::uint32_t* secondBytes, std::uint32_t flags) override {
        if (Primary()) {
            return kInvalidCall;
        }
        // (The flags, "from the write cursor" and "the entire buffer", are not taken:
        // Windows refuses the second as well, and the game passes none.)
        if (first == nullptr || firstBytes == nullptr || flags != 0) {
            return kInvalidParameter;
        }
        std::lock_guard guard(mixer_->lock);
        const auto size = static_cast<std::uint32_t>(samples_->size());
        if (offset >= size || bytes == 0 || bytes > size) {
            return kInvalidParameter;
        }
        const std::uint32_t straight = (std::min)(bytes, size - offset);
        *first = samples_->data() + offset;
        *firstBytes = straight;
        if (second != nullptr) {
            *second = straight < bytes ? samples_->data() : nullptr;
        }
        if (secondBytes != nullptr) {
            *secondBytes = second != nullptr ? bytes - straight : 0;
        }
        return kOk;
    }
    std::int32_t __stdcall Unlock(void* first, std::uint32_t, void*, std::uint32_t) override {
        return Primary() ? kInvalidCall : first == nullptr ? kInvalidParameter : kOk;
    }
    std::int32_t __stdcall Restore() override { return kOk; }

    // A buffer that plays already goes on where it is.
    std::int32_t __stdcall Play(std::uint32_t reserved, std::uint32_t, std::uint32_t flags) override {
        if (reserved != 0 || (Primary() && (flags & kPlayLooping) == 0)) {
            return kInvalidParameter;
        }
        std::lock_guard guard(mixer_->lock);
        playing_ = true;
        looping_ = (flags & kPlayLooping) != 0;
        return kOk;
    }
    std::int32_t __stdcall Stop() override {
        std::lock_guard guard(mixer_->lock);
        playing_ = false;
        looping_ = false;
        return kOk;
    }

    // Adds the next frames to `sum`, or only moves on when `silent`. (Under the lock.)
    void Mix(float* sum, std::size_t frames, bool silent) {
        if (!playing_ || Primary()) {
            return;
        }
        const std::uint64_t count = samples_->size() / format_.blockAlign;
        const std::uint64_t step = (static_cast<std::uint64_t>(format_.samplesPerSec) << 32) / kMixRate;
        const float volume = Gain(volume_ + mixer_->primaryVolume);
        const float left = volume * Gain((std::min)(0, -pan_));
        const float right = volume * Gain((std::min)(0, pan_));
        for (std::size_t k = 0; k < frames; ++k) {
            if (position_ >> 32 >= count) {
                if (!looping_) {
                    playing_ = false;
                    position_ = 0;
                    return;
                }
                position_ -= count << 32;
            }
            if (!silent) {
                const std::uint64_t at = position_ >> 32;
                const std::uint64_t after = at + 1 < count ? at + 1 : looping_ ? 0 : at;
                const float part = static_cast<float>(position_ & 0xffffffff) / 4294967296.0f;
                const std::uint32_t other = format_.channels > 1 ? 1 : 0;
                sum[2 * k] += left * Between(Sample(at, 0), Sample(after, 0), part);
                sum[2 * k + 1] += right * Between(Sample(at, other), Sample(after, other), part);
            }
            position_ += step;
        }
    }

private:
    ~Buffer() = default;

    void Join() {
        std::lock_guard guard(mixer_->lock);
        mixer_->buffers.push_back(this);
    }

    static float Between(float a, float b, float part) { return a + (b - a) * part; }

    float Sample(std::uint64_t frame, std::uint32_t channel) const {
        const std::uint8_t* const at = samples_->data() + frame * format_.blockAlign;
        if (format_.bitsPerSample == 8) {
            return static_cast<float>((at[channel] - 0x80) * 256);
        }
        std::int16_t value;
        std::memcpy(&value, at + channel * 2, sizeof(value));
        return value;
    }

    std::shared_ptr<Mixer> mixer_;
    std::uint32_t references_ = 1;
    std::uint32_t flags_;
    WaveFormat format_{};
    std::shared_ptr<std::vector<std::uint8_t>> samples_;
    std::int32_t volume_ = 0;
    std::int32_t pan_ = 0;
    bool playing_ = false;
    bool looping_ = false;
    std::uint64_t position_ = 0;  // in frames, 32 bits behind the point
};

void Mixer::Fill(std::int16_t* samples, std::size_t frames) {
    std::vector<float> sum(frames * 2, 0.0f);
    std::lock_guard guard(lock);
    const bool silent = audible != nullptr && !audible(window);
    for (Buffer* const buffer : buffers) {
        buffer->Mix(sum.data(), frames, silent);
    }
    for (std::size_t k = 0; k < sum.size(); ++k) {
        samples[k] = static_cast<std::int16_t>(std::lround(std::clamp(sum[k], -32768.0f, 32767.0f)));
    }
}

bool Playable(const WaveFormat& format) {
    return format.formatTag == kPcm && (format.channels == 1 || format.channels == 2) &&
           (format.bitsPerSample == 8 || format.bitsPerSample == 16) &&
           format.blockAlign == format.channels * format.bitsPerSample / 8 && format.samplesPerSec >= kLowestRate &&
           format.samplesPerSec <= kHighestRate;
}

class Sound final : public DirectSound {
public:
    explicit Sound(IsAudible audible) : mixer_(std::make_shared<Mixer>()) { mixer_->audible = std::move(audible); }

    bool Open(const OpenOutput& open) {
        output_.reset(open([mixer = mixer_](std::int16_t* samples, std::size_t frames) { mixer->Fill(samples, frames); }));
        return output_ != nullptr;
    }

    std::int32_t __stdcall QueryInterface(const void*, void** object) override {
        *object = nullptr;
        return kNoInterface;
    }
    std::uint32_t __stdcall AddRef() override { return ++references_; }
    std::uint32_t __stdcall Release() override {
        const std::uint32_t left = --references_;
        if (left == 0) {
            delete this;
        }
        return left;
    }

    std::int32_t __stdcall CreateSoundBuffer(const SoundBufferDescription* description, DirectSoundBuffer** buffer,
                                             void*) override {
        if (buffer == nullptr) {
            return kInvalidParameter;
        }
        *buffer = nullptr;
        if (description == nullptr) {
            return kInvalidParameter;
        }
        const bool primary = (description->flags & kPrimaryBuffer) != 0;
        if (primary ? description->bytes != 0 || description->format != nullptr
                    : description->format == nullptr || description->bytes < kSmallestBuffer ||
                          description->bytes > kLargestBuffer) {
            return kInvalidParameter;
        }
        if (!primary && !Playable(*description->format)) {
            return kBadFormat;
        }
        *buffer = new Buffer(mixer_, description->flags, description->format, description->bytes);
        return kOk;
    }
    std::int32_t __stdcall GetCaps() override { return kNotSupported; }
    std::int32_t __stdcall DuplicateSoundBuffer(DirectSoundBuffer* original, DirectSoundBuffer** copy) override {
        if (original == nullptr || copy == nullptr) {
            return kInvalidParameter;
        }
        const auto* const buffer = static_cast<const Buffer*>(original);
        if (buffer->Primary()) {
            *copy = nullptr;
            return kInvalidCall;
        }
        *copy = new Buffer(*buffer);
        return kOk;
    }
    std::int32_t __stdcall SetCooperativeLevel(SystemWindow* window, std::uint32_t level) override {
        if (window == nullptr || level == 0) {
            return kInvalidParameter;
        }
        std::lock_guard guard(mixer_->lock);
        mixer_->window = window;
        return kOk;
    }

private:
    ~Sound() = default;

    std::uint32_t references_ = 1;
    std::shared_ptr<Mixer> mixer_;
    std::unique_ptr<SoundOutput> output_;
};

}  // namespace

DirectSound* CreateOwnDirectSound(const OpenOutput& open, IsAudible audible) {
    auto* const sound = new Sound(std::move(audible));
    if (!sound->Open(open)) {
        sound->Release();
        return nullptr;
    }
    return sound;
}

}  // namespace s3re::host
