// portable_sound_check FILE: the mix of our own DirectSound (s3re/host/sound_mixer.cpp) of random
// buffers, volumes and pans, played and stopped at random, as a line in FILE for every 10 ms. It
// must be the same on every system (tools/check_portable_system.py); on Windows
// OwnDirectSound_MatchesWindows compares the calls with DirectSound itself.

#include "game/framework/direct_sound.h"
#include "game/framework/wave_format.h"
#include "host/sound_mixer.h"

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
#include <utility>
#include <vector>

using namespace s3re;
using namespace s3re::game::framework;

namespace {

std::mt19937 g_random(1);

int Upto(int last) { return static_cast<int>(g_random() % static_cast<unsigned>(last + 1)); }

// An output that plays nothing: the check asks for the frames itself.
struct ByHand : host::SoundOutput {};
host::FillSound g_fill;
host::SoundOutput* OpenByHand(host::FillSound fill) {
    g_fill = std::move(fill);
    return new ByHand;
}

DirectSoundBuffer* NewBuffer(DirectSound* sound) {
    constexpr std::uint32_t kRates[] = {11025, 22050, 44100, 8000};
    WaveFormat format{};
    format.formatTag = 1;
    format.channels = static_cast<std::uint16_t>(1 + Upto(1));
    format.samplesPerSec = kRates[Upto(3)];
    format.bitsPerSample = Upto(1) != 0 ? 16 : 8;
    format.blockAlign = static_cast<std::uint16_t>(format.channels * format.bitsPerSample / 8);
    format.avgBytesPerSec = format.samplesPerSec * format.blockAlign;
    constexpr std::uint32_t kPanAndVolume = 0xe0;
    const std::uint32_t bytes = static_cast<std::uint32_t>(1 + Upto(20000)) * format.blockAlign * 4;
    const SoundBufferDescription description{sizeof(SoundBufferDescription), kPanAndVolume, bytes, 0, &format};
    DirectSoundBuffer* buffer = nullptr;
    void* data = nullptr;
    void* rest = nullptr;
    std::uint32_t size = 0;
    std::uint32_t restSize = 0;
    if (sound->CreateSoundBuffer(&description, &buffer, nullptr) != 0 ||
        buffer->Lock(0, bytes, &data, &size, &rest, &restSize, 0) != 0) {
        return nullptr;
    }
    for (std::uint32_t k = 0; k < size; ++k) {
        static_cast<std::uint8_t*>(data)[k] = static_cast<std::uint8_t>(g_random());
    }
    buffer->Unlock(data, size, rest, restSize);
    return buffer;
}

}  // namespace

int main(int count, char** arguments) {
    if (count < 2) {
        std::printf("portable_sound_check FILE\n");
        return 2;
    }
    std::ofstream results(arguments[1], std::ios::binary);
    DirectSound* const sound = host::CreateOwnDirectSound(&OpenByHand, nullptr);
    std::vector<DirectSoundBuffer*> buffers;
    for (int k = 0; k < 12; ++k) {
        DirectSoundBuffer* buffer = nullptr;
        if (k % 3 == 2) {
            sound->DuplicateSoundBuffer(buffers.back(), &buffer);
        } else {
            buffer = NewBuffer(sound);
        }
        if (buffer == nullptr) {
            return 1;
        }
        buffers.push_back(buffer);
    }
    for (int block = 0; block < 6000; ++block) {
        DirectSoundBuffer* const buffer = buffers[static_cast<std::size_t>(Upto(11))];
        switch (Upto(20)) {
        case 0:
        case 1: buffer->Play(0, 0, Upto(3) == 0 ? 1 : 0); break;
        case 2: buffer->Stop(); break;
        case 3:
        case 4: buffer->SetVolume(-Upto(3000)); break;
        case 5: buffer->SetPan(Upto(20000) - 10000); break;
        default: break;
        }
        std::int16_t samples[host::kMixRate / 100 * 2];
        g_fill(samples, std::size(samples) / 2);
        std::uint32_t digest = 2166136261;
        for (const std::int16_t sample : samples) {
            digest = (digest ^ static_cast<std::uint16_t>(sample)) * 16777619;
        }
        std::uint32_t status = 0;
        buffer->GetStatus(&status);
        results << block << ": " << digest << ' ' << samples[0] << ' ' << samples[1] << ' ' << status << '\n';
    }
    for (DirectSoundBuffer* const buffer : buffers) {
        buffer->Release();
    }
    sound->Release();
    return 0;
}
