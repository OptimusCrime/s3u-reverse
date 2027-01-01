// Sound effects from the sound files (sound/sound_effects.cpp, framework/directx_sound_files.cpp; the format:
// re/sound_formats.md), with files made here and a sound device that only keeps what it is given.

#include "game/framework/direct_sound.h"
#include "game/framework/directx_sound_layout.h"
#include "game/globals.h"
#include "game/sound/sound_layout.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <map>
#include <memory>
#include <vector>

namespace s3re::game {
namespace {

using Bytes = std::vector<std::uint8_t>;
using framework::WaveFormat;

constexpr WaveFormat kMono16Bit{1, 1, 22050, 44100, 2, 16, 0};
constexpr WaveFormat kMono8Bit{1, 1, 22050, 22050, 1, 8, 0};
constexpr std::uint32_t kCopied = 1;
constexpr std::uint32_t kIn8Bits = 2;
constexpr std::uint32_t kIn8BitsAtHalfRate = 4;

void Put32(Bytes* to, std::uint32_t value) {
    for (int shift = 0; shift < 32; shift += 8) {
        to->push_back(static_cast<std::uint8_t>(value >> shift));
    }
}
void Put16(Bytes* to, int value) {
    to->push_back(static_cast<std::uint8_t>(value));
    to->push_back(static_cast<std::uint8_t>(value >> 8));
}
Bytes Samples(std::initializer_list<int> values) {
    Bytes bytes;
    for (const int value : values) {
        Put16(&bytes, value);
    }
    return bytes;
}

// --- One sample

struct Converted {
    WaveFormat format{};
    Bytes bytes;
};

Converted Read(const WaveFormat& format, const Bytes& samples, std::uint32_t conversion) {
    framework::CMemorySoundFile file(&format, samples.data(), static_cast<std::uint32_t>(samples.size()), conversion);
    Converted result;
    std::uint32_t size = 0;
    file.Open();
    file.GetFormat(&result.format, &size);
    result.bytes.resize(size);
    // In two parts: the second goes on where the first ended.
    const std::uint32_t half = size / 2;
    file.Read(half, result.bytes.data());
    file.Read(size - half, result.bytes.data() + half);
    return result;
}

TEST(SoundSamples, ASampleIsCopiedAsItIs) {
    const Bytes samples = Samples({1, -2, 300, -400});
    const Converted read = Read(kMono16Bit, samples, kCopied);
    EXPECT_EQ(read.bytes, samples);
    EXPECT_EQ(read.format.bitsPerSample, 16);
    EXPECT_EQ(read.format.samplesPerSec, 22050u);
}

TEST(SoundSamples, EightBitsAreTheUpperOnesAroundTheMiddle) {
    // 8-bit samples have no sign: silence is 128.
    const Converted read = Read(kMono16Bit, Samples({0, 32767, -32768, 256, -256, 255}), kIn8Bits);
    EXPECT_EQ(read.bytes, (Bytes{128, 255, 0, 129, 127, 128}));
    EXPECT_EQ(read.format.bitsPerSample, 8);
    EXPECT_EQ(read.format.blockAlign, 1);
    EXPECT_EQ(read.format.samplesPerSec, 22050u);
    EXPECT_EQ(read.format.avgBytesPerSec, 22050u);
}

TEST(SoundSamples, HalfTheRateTakesEverySecondSample) {
    const Converted read = Read(kMono16Bit, Samples({0, 1000, 256, 1000, 512, 1000, 768, 1000}), kIn8BitsAtHalfRate);
    EXPECT_EQ(read.bytes, (Bytes{128, 129, 130, 131}));
    EXPECT_EQ(read.format.samplesPerSec, 11025u);
    EXPECT_EQ(read.format.avgBytesPerSec, 11025u);
}

TEST(SoundSamples, ALowRateIsNotHalvedAndEightBitsStay) {
    WaveFormat slow = kMono16Bit;
    slow.samplesPerSec = 11025;
    slow.avgBytesPerSec = 22050;
    const Converted read = Read(slow, Samples({0, 256}), kIn8BitsAtHalfRate);
    EXPECT_EQ(read.bytes, (Bytes{128, 129}));
    EXPECT_EQ(read.format.samplesPerSec, 11025u);

    const Bytes already{1, 2, 3, 4};
    EXPECT_EQ(Read(kMono8Bit, already, kIn8BitsAtHalfRate).bytes, already);
}

// --- The sound files

// A buffer of the sound device; its copies share the samples.
class Buffer final : public framework::DirectSoundBuffer {
public:
    explicit Buffer(const framework::SoundBufferDescription& description)
        : format(*static_cast<const WaveFormat*>(description.format)),
          samples(std::make_shared<Bytes>(description.bytes)) {}

    std::int32_t QueryInterface(const void* /*id*/, void** /*object*/) override { return -1; }
    std::uint32_t AddRef() override { return ++references_; }
    std::uint32_t Release() override {
        const std::uint32_t left = --references_;
        if (left == 0) {
            delete this;
        }
        return left;
    }
    std::int32_t GetCaps() override { return 0; }
    std::int32_t GetCurrentPosition() override { return 0; }
    std::int32_t GetFormat() override { return 0; }
    std::int32_t GetVolume(std::int32_t* /*volume*/) override { return 0; }
    std::int32_t GetPan() override { return 0; }
    std::int32_t GetFrequency() override { return 0; }
    std::int32_t GetStatus(std::uint32_t* status) override {
        *status = playing ? 1 : 0;
        return 0;
    }
    std::int32_t Initialize() override { return 0; }
    // In two parts, as when the area goes round the buffer's end.
    std::int32_t Lock(std::uint32_t /*offset*/, std::uint32_t bytes, void** first, std::uint32_t* firstBytes,
                      void** second, std::uint32_t* secondBytes, std::uint32_t /*flags*/) override {
        *first = samples->data();
        *firstBytes = bytes / 2;
        *second = samples->data() + bytes / 2;
        *secondBytes = bytes - bytes / 2;
        return 0;
    }
    std::int32_t Play(std::uint32_t /*reserved*/, std::uint32_t /*priority*/, std::uint32_t /*flags*/) override {
        playing = true;
        return 0;
    }
    std::int32_t SetCurrentPosition() override { return 0; }
    std::int32_t SetFormat(const void* /*format*/) override { return 0; }
    std::int32_t SetVolume(std::int32_t /*volume*/) override { return 0; }
    std::int32_t SetPan(std::int32_t /*pan*/) override { return 0; }
    std::int32_t SetFrequency() override { return 0; }
    std::int32_t Stop() override { return 0; }
    std::int32_t Unlock(void* /*first*/, std::uint32_t /*firstBytes*/, void* /*second*/,
                        std::uint32_t /*secondBytes*/) override {
        return 0;
    }
    std::int32_t Restore() override { return 0; }

    WaveFormat format;
    std::shared_ptr<Bytes> samples;
    bool playing = false;

private:
    ~Buffer() = default;
    std::uint32_t references_ = 1;
};

class Device final : public framework::DirectSound {
public:
    std::int32_t QueryInterface(const void* /*id*/, void** /*object*/) override { return -1; }
    std::uint32_t AddRef() override { return 1; }
    std::uint32_t Release() override { return 1; }  // (the test's own)
    std::int32_t CreateSoundBuffer(const framework::SoundBufferDescription* description,
                                   framework::DirectSoundBuffer** buffer, void* /*outer*/) override {
        ++created;
        *buffer = new Buffer(*description);
        return 0;
    }
    std::int32_t GetCaps() override { return 0; }
    std::int32_t DuplicateSoundBuffer(framework::DirectSoundBuffer* original,
                                      framework::DirectSoundBuffer** copy) override {
        *copy = new Buffer(*static_cast<Buffer*>(original));
        return 0;
    }
    std::int32_t SetCooperativeLevel(SystemWindow* /*window*/, std::uint32_t /*level*/) override { return 0; }

    int created = 0;
};

// A sound file: the header, the table, each sound with its variants.
Bytes SoundFile(const std::vector<std::vector<Bytes>>& sounds) {
    constexpr std::uint32_t kHeaderSize = 0x1c;
    const auto count = static_cast<std::uint32_t>(sounds.size());
    Bytes body;  // behind the table
    std::vector<std::uint32_t> places;
    const std::uint32_t bodyStart = kHeaderSize + 8 + 4 * count;
    for (const std::vector<Bytes>& variants : sounds) {
        places.push_back(bodyStart + static_cast<std::uint32_t>(body.size()));
        Put32(&body, static_cast<std::uint32_t>(variants.size()));
        std::uint32_t at = places.back() + 4 + 4 * static_cast<std::uint32_t>(variants.size());
        for (const Bytes& samples : variants) {
            Put32(&body, at);
            at += 0x16 + static_cast<std::uint32_t>(samples.size());
        }
        for (const Bytes& samples : variants) {
            Put32(&body, 0x16 + static_cast<std::uint32_t>(samples.size()));
            const auto* const format = reinterpret_cast<const std::uint8_t*>(&kMono16Bit);
            body.insert(body.end(), format, format + sizeof(kMono16Bit));
            body.insert(body.end(), samples.begin(), samples.end());
        }
    }
    Bytes file;
    for (const std::uint32_t word : {0x11544u, 2u, 0u, kHeaderSize, bodyStart + static_cast<std::uint32_t>(body.size()),
                                     0xffffffffu, kHeaderSize, 0x11f74u}) {
        Put32(&file, word);
    }
    Put16(&file, static_cast<int>(8 + 4 * count));
    Put16(&file, static_cast<int>(count));
    for (const std::uint32_t place : places) {
        Put32(&file, place);
    }
    file.insert(file.end(), body.begin(), body.end());
    return file;
}

class SoundFiles : public testing::Test {
protected:
    SoundFiles() {
        sound_.sound = &device_;
        sound_.format = kCopied;
        sound_.enabled = 1;
        Use(0, &first_);
        Use(1, &second_);
    }
    ~SoundFiles() noexcept override {
        sound_.effects.Clear();
        sound_.sound = nullptr;
        for (std::uint8_t*& view : sound_.views) {
            view = nullptr;  // (nothing is mapped)
        }
    }
    void Use(std::size_t number, Bytes* file) {
        sound_.views[number] = file->data();
        sound_.tables[number] = reinterpret_cast<const sound::SndTable*>(file->data() + sizeof(sound::SndFileHeader));
    }
    static const Buffer& BufferOf(const framework::CSoundEffect* effect) {
        return *static_cast<const Buffer*>(effect->master.buffer);
    }

    Bytes first_ = SoundFile({{Samples({1, 2, 3})}, {Samples({10, 11}), Samples({20, 21, 22, 23}), Samples({30})}});
    Bytes second_ = SoundFile({{Samples({7})}, {Samples({8, 8})}, {Samples({9, 9, 9})}});
    Device device_;
    sound::CSoundData sound_;
};

TEST_F(SoundFiles, AnEffectHasTheSamplesOfItsSoundAndVariant) {
    EXPECT_EQ(*BufferOf(sound_.GetEffect(0, 0)).samples, Samples({1, 2, 3}));
    EXPECT_EQ(*BufferOf(sound_.GetEffect(1, 1)).samples, Samples({20, 21, 22, 23}));
    EXPECT_EQ(*BufferOf(sound_.GetEffect(1, 2)).samples, Samples({30}));
    // The upper half of the number is the file's.
    const Buffer& other = BufferOf(sound_.GetEffect(0x10002, 0));
    EXPECT_EQ(*other.samples, Samples({9, 9, 9}));
    EXPECT_EQ(other.format.samplesPerSec, 22050u);
}

TEST_F(SoundFiles, AnEffectIsMadeOnce) {
    const framework::CSoundEffect* const effect = sound_.GetEffect(1, 1);
    EXPECT_EQ(sound_.GetEffect(1, 1), effect);
    EXPECT_EQ(device_.created, 1);
    EXPECT_NE(sound_.GetEffect(1, 0), effect);
    EXPECT_EQ(device_.created, 2);
}

TEST_F(SoundFiles, AnyVariantIsOneOfTheSounds) {
    constexpr std::uint32_t kAny = 0xffffffff;
    std::map<std::size_t, int> seen;  // by the sample's size
    for (int i = 0; i < 200; ++i) {
        ++seen[BufferOf(sound_.GetEffect(1, kAny)).samples->size()];
    }
    EXPECT_EQ(seen.size(), 3u);  // all of them, and nothing else
    EXPECT_EQ(seen.count(2) + seen.count(4) + seen.count(8), 3u);
}

TEST_F(SoundFiles, WithoutASoundDeviceThereIsNoEffect) {
    sound_.enabled = 0;
    EXPECT_EQ(sound_.GetEffect(0, 0), nullptr);
}

TEST_F(SoundFiles, AnEffectThatPlaysIsPlayedAgainOnACopy) {
    framework::CSoundEffect* const effect = sound_.GetEffect(0, 0);
    effect->Play(0, 0, 0);
    EXPECT_TRUE(BufferOf(effect).playing);
    EXPECT_EQ(effect->duplicates.size(), 0u);
    effect->Play(0, 0, 0);
    ASSERT_EQ(effect->duplicates.size(), 1u);
    for (const auto& [key, duplicate] : effect->duplicates) {
        EXPECT_EQ(static_cast<const Buffer*>(duplicate.buffer)->samples, BufferOf(effect).samples);
    }
}

}  // namespace
}  // namespace s3re::game
