// The CD music's files and sound on Windows (cd_audio_tracks.h): waveOut (one stream,
// 16-bit PCM in the file's rate and channels), decoded by stb_vorbis.

#include "host/cd_audio_tracks.h"

#include <windows.h>

#include <mmsystem.h>

#define STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>

#include "system/cd_audio.h"

#include <vector>

namespace s3re::host_exe {

// The numbers and parameters of system/cd_audio.h are Windows'.
static_assert(cd_audio::kOpen == MCI_OPEN);
static_assert(cd_audio::kClose == MCI_CLOSE);
static_assert(cd_audio::kPlay == MCI_PLAY);
static_assert(cd_audio::kStop == MCI_STOP);
static_assert(cd_audio::kPause == MCI_PAUSE);
static_assert(cd_audio::kSet == MCI_SET);
static_assert(cd_audio::kStatus == MCI_STATUS);
static_assert(cd_audio::kNotify == MCI_NOTIFY);
static_assert(cd_audio::kFrom == MCI_FROM);
static_assert(cd_audio::kTo == MCI_TO);
static_assert(cd_audio::kStatusItem == MCI_STATUS_ITEM);
static_assert(cd_audio::kTimeFormat == MCI_SET_TIME_FORMAT);
static_assert(cd_audio::kDeviceType == MCI_OPEN_TYPE);
static_assert(cd_audio::kDeviceTypeIsNumber == MCI_OPEN_TYPE_ID);
static_assert(cd_audio::kMilliseconds == MCI_FORMAT_MILLISECONDS);
static_assert(cd_audio::kMinutes == MCI_FORMAT_MSF);
static_assert(cd_audio::kTracks == MCI_FORMAT_TMSF);
static_assert(cd_audio::kNumberOfTracks == MCI_STATUS_NUMBER_OF_TRACKS);
static_assert(cd_audio::kMode == MCI_STATUS_MODE);
static_assert(cd_audio::kMediaPresent == MCI_STATUS_MEDIA_PRESENT);
static_assert(cd_audio::kReady == MCI_STATUS_READY);
static_assert(cd_audio::kCurrentTrack == MCI_STATUS_CURRENT_TRACK);
static_assert(cd_audio::kModeStopped == MCI_MODE_STOP);
static_assert(cd_audio::kModePlaying == MCI_MODE_PLAY);
static_assert(cd_audio::kMissingParameter == MCIERR_MISSING_PARAMETER);
static_assert(cd_audio::kUnsupportedFunction == MCIERR_UNSUPPORTED_FUNCTION);
static_assert(cd_audio::kDeviceNotReady == MCIERR_DEVICE_NOT_READY);
static_assert(cd_audio::kOutOfRange == MCIERR_OUTOFRANGE);
static_assert(cd_audio::kBadTimeFormat == MCIERR_BAD_TIME_FORMAT);
static_assert(cd_audio::kNotifyMessage == MM_MCINOTIFY);
static_assert(cd_audio::kNotifySuccessful == MCI_NOTIFY_SUCCESSFUL);
static_assert(cd_audio::kNotifySuperseded == MCI_NOTIFY_SUPERSEDED);
static_assert(cd_audio::kNotifyAborted == MCI_NOTIFY_ABORTED);
static_assert(sizeof(cd_audio::OpenParameters) == sizeof(MCI_OPEN_PARMSA));
static_assert(sizeof(cd_audio::PlayParameters) == sizeof(MCI_PLAY_PARMS));
static_assert(sizeof(cd_audio::SetParameters) == sizeof(MCI_SET_PARMS));
static_assert(sizeof(cd_audio::StatusParameters) == sizeof(MCI_STATUS_PARMS));

namespace {

constexpr int kBuffers = 4;
constexpr int kBufferFrames = 8192;  // per buffer (about 0.19 s at 44.1 kHz)

std::filesystem::path g_musicDir;

std::filesystem::path TrackPath(int track) {
    char name[32];
    std::snprintf(name, sizeof(name), "Track%02d.ogg", track);
    return g_musicDir / name;
}

}  // namespace

void SetGameFolder(const std::filesystem::path& gameDir) { g_musicDir = gameDir / "MUSIC"; }

bool TrackExists(int track) { return GetFileAttributesW(TrackPath(track).c_str()) != INVALID_FILE_ATTRIBUTES; }

void TellWindow(void* window, std::uint32_t message, std::uintptr_t how, std::uintptr_t device) {
    PostMessageA(static_cast<HWND>(window), message, how, static_cast<LPARAM>(device));
}

std::uint32_t OtherDevice(std::uint32_t device, std::uint32_t message, std::uintptr_t flags,
                          std::uintptr_t parameters) {
    // winmm's own mciSendCommandA.
    static const auto function =
        reinterpret_cast<SendCommandFn>(GetProcAddress(LoadLibraryW(L"winmm.dll"), "mciSendCommandA"));
    return function(device, message, flags, parameters);
}

bool PlayTrack(int track, const std::atomic<bool>& stop) {
    int error = 0;
    const std::filesystem::path path = TrackPath(track);
    char narrow[MAX_PATH * 2];
    WideCharToMultiByte(CP_ACP, 0, path.c_str(), -1, narrow, sizeof(narrow), nullptr, nullptr);
    stb_vorbis* vorbis = stb_vorbis_open_filename(narrow, &error, nullptr);
    if (vorbis == nullptr) {
        CdAudioLog("cdaudio: track %d: no file (%ls)", track, path.c_str());
        return !stop;
    }
    const stb_vorbis_info info = stb_vorbis_get_info(vorbis);
    WAVEFORMATEX format = {};
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = static_cast<WORD>(info.channels);
    format.nSamplesPerSec = info.sample_rate;
    format.wBitsPerSample = 16;
    format.nBlockAlign = static_cast<WORD>(format.nChannels * 2);
    format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;
    HANDLE done = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    HWAVEOUT out = nullptr;
    if (waveOutOpen(&out, WAVE_MAPPER, &format, reinterpret_cast<DWORD_PTR>(done), 0, CALLBACK_EVENT) !=
        MMSYSERR_NOERROR) {
        CdAudioLog("cdaudio: track %d: waveOutOpen failed", track);
        stb_vorbis_close(vorbis);
        CloseHandle(done);
        return !stop;
    }
    CdAudioLog("cdaudio: track %d playing (%u Hz, %d channel(s))", track, info.sample_rate, info.channels);
    std::vector<std::vector<short>> data(kBuffers, std::vector<short>(kBufferFrames * info.channels));
    WAVEHDR headers[kBuffers] = {};
    bool queued[kBuffers] = {};
    bool ended = false;
    while (!stop) {
        int active = 0;
        for (int i = 0; i < kBuffers; ++i) {
            if (queued[i] && (headers[i].dwFlags & WHDR_DONE) != 0) {
                waveOutUnprepareHeader(out, &headers[i], sizeof(WAVEHDR));
                queued[i] = false;
            }
            if (!queued[i] && !ended) {
                const int frames = stb_vorbis_get_samples_short_interleaved(vorbis, info.channels, data[i].data(),
                                                                            kBufferFrames * info.channels);
                if (frames <= 0) {
                    ended = true;
                } else {
                    headers[i] = {};
                    headers[i].lpData = reinterpret_cast<LPSTR>(data[i].data());
                    headers[i].dwBufferLength = static_cast<DWORD>(frames * info.channels * sizeof(short));
                    waveOutPrepareHeader(out, &headers[i], sizeof(WAVEHDR));
                    waveOutWrite(out, &headers[i], sizeof(WAVEHDR));
                    queued[i] = true;
                }
            }
            active += queued[i] ? 1 : 0;
        }
        if (ended && active == 0) {
            break;
        }
        WaitForSingleObject(done, 50);
    }
    waveOutReset(out);
    for (int i = 0; i < kBuffers; ++i) {
        if (queued[i]) {
            waveOutUnprepareHeader(out, &headers[i], sizeof(WAVEHDR));
        }
    }
    waveOutClose(out);
    stb_vorbis_close(vorbis);
    CloseHandle(done);
    return !stop;
}

}  // namespace s3re::host_exe
