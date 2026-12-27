// What plays our own DirectSound's mix on Windows (sound_mixer.h): the wave
// functions of winmm, with a thread that refills small blocks. Also the choice
// between Windows' DirectSound and ours.
//
// S3RE_OWN_SOUND=1   ours instead of Windows'
// S3RE_SOUND_DUMP=x  the mix is also written to the WAV file x (to look at it)

#include "host/sound_mixer.h"

#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS

#include <windows.h>

#include <mmsystem.h>

#include <array>
#include <atomic>
#include <string>
#include <thread>
#include <utility>

#include "game/framework/direct_sound.h"
#include "host/wave_file.h"
#include "log.h"

namespace s3re::host {

namespace {

constexpr std::int32_t kNoDriver = static_cast<std::int32_t>(0x88780078);  // DSERR_NODRIVER

constexpr std::size_t kBlocks = 4;
constexpr std::size_t kBlockFrames = kMixRate / 100;  // 10 ms

std::string SettingOf(const char* name) {
    char value[MAX_PATH] = {};
    const DWORD length = GetEnvironmentVariableA(name, value, sizeof(value));
    return length < sizeof(value) ? std::string(value, length) : std::string();
}

class WaveOutput final : public SoundOutput {
public:
    explicit WaveOutput(FillSound fill) : fill_(std::move(fill)), dump_(SettingOf("S3RE_SOUND_DUMP").c_str()) {}

    bool Open() {
        WAVEFORMATEX format{};
        format.wFormatTag = WAVE_FORMAT_PCM;
        format.nChannels = 2;
        format.nSamplesPerSec = kMixRate;
        format.wBitsPerSample = 16;
        format.nBlockAlign = kFrameBytes;
        format.nAvgBytesPerSec = kMixRate * kFrameBytes;
        played_ = CreateEventA(nullptr, FALSE, FALSE, nullptr);
        const MMRESULT result = waveOutOpen(&device_, WAVE_MAPPER, &format, reinterpret_cast<DWORD_PTR>(played_), 0,
                                            CALLBACK_EVENT);
        if (result != MMSYSERR_NOERROR) {
            S3RE_LOG("sound: no device (waveOutOpen: %u)", result);
            device_ = nullptr;
            return false;
        }
        for (std::size_t k = 0; k < kBlocks; ++k) {
            headers_[k].lpData = reinterpret_cast<LPSTR>(blocks_[k].data());
            headers_[k].dwBufferLength = static_cast<DWORD>(kBlockFrames * kFrameBytes);
            waveOutPrepareHeader(device_, &headers_[k], sizeof(WAVEHDR));
            headers_[k].dwFlags |= WHDR_DONE;
        }
        thread_ = std::thread([this] { Run(); });
        return true;
    }

    ~WaveOutput() override {
        if (thread_.joinable()) {
            stop_ = true;
            SetEvent(played_);
            thread_.join();
        }
        if (device_ != nullptr) {
            waveOutReset(device_);
            for (WAVEHDR& header : headers_) {
                waveOutUnprepareHeader(device_, &header, sizeof(WAVEHDR));
            }
            waveOutClose(device_);
        }
        if (played_ != nullptr) {
            CloseHandle(played_);
        }
    }

private:
    void Run() {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
        for (std::size_t next = 0; !stop_;) {
            if ((headers_[next].dwFlags & WHDR_DONE) == 0) {
                WaitForSingleObject(played_, INFINITE);
                continue;
            }
            fill_(blocks_[next].data(), kBlockFrames);
            dump_.Add(blocks_[next].data(), kBlockFrames);
            headers_[next].dwFlags &= ~static_cast<DWORD>(WHDR_DONE);
            if (waveOutWrite(device_, &headers_[next], sizeof(WAVEHDR)) != MMSYSERR_NOERROR) {
                // (The device is gone: the sounds go on unheard, so that they end.)
                headers_[next].dwFlags |= WHDR_DONE;
                Sleep(10);
            }
            next = (next + 1) % kBlocks;
        }
    }

    FillSound fill_;
    WaveFile dump_;
    HWAVEOUT device_ = nullptr;
    HANDLE played_ = nullptr;
    std::array<WAVEHDR, kBlocks> headers_{};
    std::array<std::array<std::int16_t, kBlockFrames * 2>, kBlocks> blocks_{};
    std::atomic<bool> stop_{false};
    std::thread thread_;
};

}  // namespace

SoundOutput* OpenSoundOutput(FillSound fill) {
    auto* const output = new WaveOutput(std::move(fill));
    if (!output->Open()) {
        delete output;
        return nullptr;
    }
    return output;
}

std::int32_t __stdcall OwnDirectSoundCreate(const void*, void** sound, void*) {
    *sound = CreateOwnDirectSound(&OpenSoundOutput,
                                  [](void* window) { return GetForegroundWindow() == static_cast<HWND>(window); });
    S3RE_LOG("sound: our own DirectSound%s", *sound != nullptr ? "" : ": no device");
    return *sound != nullptr ? 0 : kNoDriver;
}

bool UseOwnDirectSound() { return SettingOf("S3RE_OWN_SOUND") == "1"; }

}  // namespace s3re::host

#endif
