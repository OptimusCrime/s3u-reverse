// Tests of our own DirectSound (host/sound_mixer.cpp).
//
// OwnDirectSound_MatchesWindows: the same script of calls, right and wrong ones,
// through Windows' DirectSound and through ours; every result becomes a line of
// text and the two texts must be equal. (Without a sound device only ours runs.)
// The other tests look at the mixed samples: Windows gives no way to get at its
// own mix, so these compare with what DirectSound documents.

#include "host/sound_mixer.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "game/framework/direct_sound.h"
#include "game/framework/directx_sound_layout.h"
#include "log.h"
#include "test/difftest.h"

#if S3RE_WITH_TESTS

namespace s3re::host {

namespace {

using game::framework::DirectSound;
using game::framework::DirectSoundBuffer;
using game::framework::SoundBufferDescription;
using game::framework::WaveFormat;

constexpr std::uint32_t kPrimaryFlags = 0x81;    // as the game's (directx_sound.cpp)
constexpr std::uint32_t kSecondaryFlags = 0xe0;
constexpr std::uint32_t kLooping = 1;

WaveFormat Format(std::uint32_t rate, std::uint16_t bits, std::uint16_t channels = 1) {
    WaveFormat format{};
    format.formatTag = 1;
    format.channels = channels;
    format.samplesPerSec = rate;
    format.bitsPerSample = bits;
    format.blockAlign = static_cast<std::uint16_t>(channels * bits / 8);
    format.avgBytesPerSec = rate * format.blockAlign;
    return format;
}

// An output that plays nothing: the test asks for the frames itself.
struct ByHand : SoundOutput {};
FillSound g_fill;
SoundOutput* OpenByHand(FillSound fill) {
    g_fill = std::move(fill);
    return new ByHand;
}

std::vector<std::int16_t> Mixed(std::size_t frames) {
    std::vector<std::int16_t> samples(frames * 2, 0x55);
    g_fill(samples.data(), frames);
    return samples;
}

DirectSoundBuffer* NewBuffer(DirectSound* sound, const WaveFormat& format, const std::vector<std::int16_t>& samples) {
    const SoundBufferDescription description{sizeof(SoundBufferDescription), kSecondaryFlags,
                                             static_cast<std::uint32_t>(samples.size() * 2), 0, &format};
    DirectSoundBuffer* buffer = nullptr;
    sound->CreateSoundBuffer(&description, &buffer, nullptr);
    void* first = nullptr;
    void* second = nullptr;
    std::uint32_t firstBytes = 0;
    std::uint32_t secondBytes = 0;
    buffer->Lock(0, description.bytes, &first, &firstBytes, &second, &secondBytes, 0);
    std::memcpy(first, samples.data(), firstBytes);
    buffer->Unlock(first, firstBytes, second, secondBytes);
    return buffer;
}

std::string Text(const char* format, ...) {
    char buffer[256];
    va_list arguments;
    va_start(arguments, format);
    std::vsnprintf(buffer, sizeof(buffer), format, arguments);
    va_end(arguments);
    return buffer;
}

class Script {
public:
    explicit Script(DirectSound* sound) : sound_(sound) {}

    std::vector<std::string> Run(HWND window) {
        Note("no window", sound_->SetCooperativeLevel(nullptr, 1));
        Note("level", sound_->SetCooperativeLevel(reinterpret_cast<s3re::SystemWindow*>(window), 2));

        DirectSoundBuffer* const primary = Create("primary", kPrimaryFlags, 0, nullptr);
        const WaveFormat format = Format(22050, 16);
        if (primary != nullptr) {
            const WaveFormat stereo = Format(22050, 16, 2);
            Note("primary format", primary->SetFormat(&stereo));
            Note("primary not looping", primary->Play(0, 0, 0));
            Note("primary plays", primary->Play(0, 0, kLooping));
            Status("primary", primary);
            Note("primary pan", primary->SetPan(100));
        }
        Create("primary with a size", kPrimaryFlags, 1000, nullptr);
        Create("primary with a format", kPrimaryFlags, 0, &format);
        Create("without a format", kSecondaryFlags, 1000, nullptr);
        Create("empty", kSecondaryFlags, 0, &format);

        constexpr std::uint32_t kBytes = 22050 / 5 * 2;  // 0.2 s
        DirectSoundBuffer* const buffer = Create("buffer", kSecondaryFlags, kBytes, &format);
        if (buffer == nullptr) {
            return lines_;
        }
        Lock("all", buffer, 0, kBytes, 0, true);
        Lock("around the end", buffer, kBytes - 100, 300, 0, true);
        Lock("around the end, one part", buffer, kBytes - 100, 300, 0, false);
        Lock("behind the end", buffer, kBytes, 10, 0, true);
        Lock("nothing", buffer, 0, 0, 0, true);
        Lock("too much", buffer, 0, kBytes + 2, 0, true);
        Lock("entire, no size", buffer, 0, 0, 2, true);
        Lock("entire", buffer, 0, 10, 2, true);
        Volume("at the start", buffer);
        for (const std::int32_t volume : {-1000, 0, 1, -10000, -10001}) {
            Note(Text("volume %d", volume), buffer->SetVolume(volume));
            Volume("then", buffer);
        }
        buffer->SetVolume(-9000);  // (hardly heard)
        for (const std::int32_t pan : {-10000, 10000, 0, -10001, 10001}) {
            Note(Text("pan %d", pan), buffer->SetPan(pan));
        }
        Note("no status", buffer->GetStatus(nullptr));
        Note("no volume", buffer->GetVolume(nullptr));
        Note("restore", buffer->Restore());
        Status("before", buffer);
        Note("reserved", buffer->Play(1, 0, 0));
        Note("play", buffer->Play(0, 0, 0));
        Status("playing", buffer);
        DirectSoundBuffer* copy = nullptr;
        Note("duplicate", sound_->DuplicateSoundBuffer(buffer, &copy));
        if (copy != nullptr) {
            Status("duplicate", copy);
            Volume("duplicate", copy);
            Note("duplicate plays on and on", copy->Play(0, 0, kLooping));
            Status("duplicate", copy);
        }
        Sleep(600);
        Status("after its end", buffer);
        if (copy != nullptr) {
            Status("duplicate still", copy);
            Note("duplicate once", copy->Play(0, 0, 0));
            Status("duplicate", copy);
            Note("stop", copy->Stop());
            Status("duplicate", copy);
            Note("stop again", copy->Stop());
            lines_.push_back(Text("released: %u", copy->Release()));
        }
        lines_.push_back(Text("another reference: %u", buffer->AddRef()));
        lines_.push_back(Text("released: %u", buffer->Release()));
        lines_.push_back(Text("released: %u", buffer->Release()));
        if (primary != nullptr) {
            Note("no duplicate of the primary", sound_->DuplicateSoundBuffer(primary, &copy));
            primary->Release();
        }
        lines_.push_back(Text("sound released: %u", sound_->Release()));
        return lines_;
    }

private:
    void Note(const std::string& what, std::int32_t result) { lines_.push_back(Text("%s: %08x", what.c_str(), result)); }

    DirectSoundBuffer* Create(const char* what, std::uint32_t flags, std::uint32_t bytes, const WaveFormat* format) {
        const SoundBufferDescription description{sizeof(SoundBufferDescription), flags, bytes, 0, format};
        DirectSoundBuffer* buffer = nullptr;
        Note(what, sound_->CreateSoundBuffer(&description, &buffer, nullptr));
        return buffer;
    }
    void Status(const char* what, DirectSoundBuffer* buffer) {
        std::uint32_t status = 0xdddddddd;
        const std::int32_t result = buffer->GetStatus(&status);
        lines_.push_back(Text("status %s: %08x %x", what, result, status & 5));  // (playing, looping)
    }
    void Volume(const char* what, DirectSoundBuffer* buffer) {
        std::int32_t volume = 1234;
        const std::int32_t result = buffer->GetVolume(&volume);
        lines_.push_back(Text("volume %s: %08x %d", what, result, volume));
    }
    void Lock(const char* what, DirectSoundBuffer* buffer, std::uint32_t offset, std::uint32_t bytes, std::uint32_t flags,
              bool twoParts) {
        void* first = nullptr;
        void* second = nullptr;
        std::uint32_t firstBytes = 0;
        std::uint32_t secondBytes = 0;
        const std::int32_t result = buffer->Lock(offset, bytes, &first, &firstBytes, twoParts ? &second : nullptr,
                                                 twoParts ? &secondBytes : nullptr, flags);
        lines_.push_back(Text("lock %s: %08x %u %u, second part %s", what, result, firstBytes, secondBytes,
                              second != nullptr ? "yes" : "no"));
        if (result == 0) {
            std::memset(first, 0, firstBytes);
            if (second != nullptr) {
                std::memset(second, 0, secondBytes);
            }
            Note("unlock", buffer->Unlock(first, firstBytes, second, secondBytes));
        }
    }

    DirectSound* sound_;
    std::vector<std::string> lines_;
};

}  // namespace

S3RE_TEST(OwnDirectSound_MatchesWindows) {
    const HWND window = CreateWindowExA(0, "STATIC", "", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, nullptr, nullptr);
    const std::vector<std::string> ours =
        Script(CreateOwnDirectSound(
                   [](FillSound fill) -> SoundOutput* {  // time passes as with a device, unheard
                       struct Clock : SoundOutput {
                           explicit Clock(FillSound f) : fill(std::move(f)), thread(&Clock::Run, this) {}
                           ~Clock() override {
                               stop = true;
                               thread.join();
                           }
                           void Run() {
                               std::vector<std::int16_t> samples(kMixRate / 100 * 2);
                               while (!stop) {
                                   fill(samples.data(), kMixRate / 100);
                                   Sleep(10);
                               }
                           }
                           FillSound fill;
                           std::atomic<bool> stop{false};
                           std::thread thread;
                       };
                       return new Clock(std::move(fill));
                   },
                   nullptr))
            .Run(window);
    std::vector<std::string> windows;
    using CreateFn = std::int32_t(__stdcall*)(const void*, void**, void*);
    const HMODULE library = LoadLibraryA("dsound.dll");
    const auto create = library == nullptr ? nullptr
                                           : reinterpret_cast<CreateFn>(reinterpret_cast<void*>(
                                                 GetProcAddress(library, "DirectSoundCreate")));
    void* sound = nullptr;
    if (create != nullptr && create(nullptr, &sound, nullptr) == 0) {
        windows = Script(static_cast<DirectSound*>(sound)).Run(window);
    }
    DestroyWindow(window);
    if (windows.empty()) {
        S3RE_LOG("no DirectSound device here: only ours was run");
        return;
    }
    for (std::size_t k = 0; k < (std::max)(ours.size(), windows.size()); ++k) {
        const std::string a = k < windows.size() ? windows[k] : "(nothing)";
        const std::string b = k < ours.size() ? ours[k] : "(nothing)";
        if (a != b) {
            ctx.Fail(__FILE__, __LINE__, "line %zu: Windows \"%s\", ours \"%s\"", k, a.c_str(), b.c_str());
        }
    }
}

S3RE_TEST(OwnDirectSound_Mix) {
    DirectSound* const sound = CreateOwnDirectSound(&OpenByHand, nullptr);
    const auto expect = [&](const char* what, const std::vector<std::int16_t>& got, const std::vector<int>& want) {
        for (std::size_t k = 0; k < want.size(); ++k) {
            if (got[k] != want[k]) {
                ctx.Fail(__FILE__, __LINE__, "%s: sample %zu is %d, not %d", what, k, got[k], want[k]);
            }
        }
    };
    const WaveFormat full = Format(44100, 16);
    const WaveFormat half = Format(22050, 16);
    expect("nothing plays", Mixed(3), {0, 0, 0, 0, 0, 0});

    DirectSoundBuffer* const a = NewBuffer(sound, full, {1000, -2000, 3000});
    a->Play(0, 0, 0);
    expect("once", Mixed(5), {1000, 1000, -2000, -2000, 3000, 3000, 0, 0, 0, 0});
    a->Play(0, 0, kLooping);
    expect("over and over", Mixed(5), {1000, 1000, -2000, -2000, 3000, 3000, 1000, 1000, -2000, -2000});
    a->Stop();
    expect("stopped", Mixed(1), {0, 0});
    a->Play(0, 0, 0);
    expect("goes on where it was", Mixed(2), {3000, 3000, 0, 0});

    DirectSoundBuffer* const b = NewBuffer(sound, half, {1000, 2000});
    b->Play(0, 0, 0);
    expect("half the rate", Mixed(5), {1000, 1000, 1500, 1500, 2000, 2000, 2000, 2000, 0, 0});

    a->Play(0, 0, 0);
    b->Play(0, 0, 0);
    expect("both", Mixed(1), {2000, 2000});
    Mixed(10);

    // -6.02 dB is half, 20 dB a tenth.
    a->SetVolume(-2000);
    a->Play(0, 0, 0);
    expect("20 dB less", Mixed(3), {100, 100, -200, -200, 300, 300});
    Mixed(1);
    a->SetVolume(0);
    a->SetPan(-2000);
    a->Play(0, 0, 0);
    expect("to the left", Mixed(3), {1000, 100, -2000, -200, 3000, 300});
    Mixed(1);
    a->SetPan(10000);
    a->Play(0, 0, 0);
    expect("all to the right", Mixed(3), {0, 1000, 0, -2000, 0, 3000});
    Mixed(1);

    // A duplicate has the samples and settings, and plays for itself.
    DirectSoundBuffer* copy = nullptr;
    sound->DuplicateSoundBuffer(a, &copy);
    copy->Play(0, 0, 0);
    a->SetPan(0);
    expect("duplicate", Mixed(1), {0, 1000});
    a->Play(0, 0, 0);
    expect("duplicate and original", Mixed(1), {1000, -1000});
    copy->Release();
    Mixed(5);

    DirectSoundBuffer* const loud = NewBuffer(sound, full, {30000, -30000});
    DirectSoundBuffer* const loudToo = NewBuffer(sound, full, {30000, -30000});
    loud->Play(0, 0, 0);
    loudToo->Play(0, 0, 0);
    expect("too loud", Mixed(2), {32767, 32767, -32768, -32768});
    for (DirectSoundBuffer* const buffer : {a, b, loud, loudToo}) {
        buffer->Release();
    }
    sound->Release();

    // In the background: silent, but time passes.
    static bool active = false;
    DirectSound* const other = CreateOwnDirectSound(&OpenByHand, [](void*) { return active; });
    DirectSoundBuffer* const c = NewBuffer(other, full, {1000, 2000, 3000});
    c->Play(0, 0, 0);
    expect("in the background", Mixed(1), {0, 0});
    active = true;
    expect("in front again", Mixed(2), {2000, 2000, 3000, 3000});
    c->Release();
    other->Release();
    g_fill = nullptr;
}

}  // namespace s3re::host

#endif
