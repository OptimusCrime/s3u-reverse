// The CD music's files and sound on Windows (cd_audio_tracks.h): waveOut (one stream,
// 16-bit PCM in the file's rate and channels), decoded by stb_vorbis.

#include "host/cd_audio_tracks.h"

#define STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>

#include <vector>

namespace s3re::host_exe {

namespace {

constexpr int kBuffers = 4;
constexpr int kBufferFrames = 8192;  // per buffer (about 0.19 s at 44.1 kHz)

std::wstring g_musicDir;

std::wstring TrackPath(int track) {
    wchar_t name[32];
    std::swprintf(name, 32, L"\\Track%02d.ogg", track);
    return g_musicDir + name;
}

}  // namespace

void SetGameFolder(const std::wstring& gameDir) { g_musicDir = gameDir + L"\\MUSIC"; }

bool TrackExists(int track) { return GetFileAttributesW(TrackPath(track).c_str()) != INVALID_FILE_ATTRIBUTES; }

MCIERROR OtherDevice(MCIDEVICEID device, UINT message, DWORD_PTR flags, DWORD_PTR parameters) {
    // winmm's own mciSendCommandA.
    static const auto function = reinterpret_cast<SendCommandFn>(
        GetProcAddress(LoadLibraryW(L"winmm.dll"), "mciSendCommandA"));
    return function(device, message, flags, parameters);
}

bool PlayTrack(int track, const std::atomic<bool>& stop) {
    int error = 0;
    const std::wstring path = TrackPath(track);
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
                const int frames = stb_vorbis_get_samples_short_interleaved(
                    vorbis, info.channels, data[i].data(), kBufferFrames * info.channels);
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
