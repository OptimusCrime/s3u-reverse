// The emulated "cdaudio" MCI device of the standalone host (cd_audio.h).
//
// Tracks: MUSIC\TrackNN.ogg in the game folder (the GOG release has
// Track02..Track14; track 1 of the CD was the data track). The disc has
// as many tracks as the highest number found. A track without a file
// plays as silence of length 0.
//
// MCI behaviour copied from GOG's _INMM.dll as far as the game uses it
// (s3re_cdaudio_probe, cd_audio_probe.cpp, prints the same output for both
// since 2026-12-12; where GOG differs from the real cdaudio driver, GOG's
// behaviour is the one the game was shipped with):
// - MCI_OPEN with MCI_OPEN_TYPE "cdaudio" opens the device (shareable: a
//   second open gives the same id); any other device goes to winmm.
// - MCI_PLAY plays from MCI_FROM's track (TMSF; without MCI_FROM: the
//   first audio track) up to, not including, MCI_TO's track (without
//   MCI_TO: to the end of the disc). With MCI_NOTIFY, MM_MCINOTIFY
//   (MCI_NOTIFY_SUCCESSFUL, device) goes to dwCallback when it ends.
// - A pending notification: MCI_STOP sends it at once as
//   MCI_NOTIFY_SUCCESSFUL (the real driver: MCI_NOTIFY_ABORTED); a new
//   MCI_PLAY (with or without MCI_NOTIFY) and MCI_CLOSE drop it without a
//   message (the real driver: SUPERSEDED / ABORTED). The game cannot tell
//   the flags apart anyway: CCDAudio's window procedure forwards
//   MM_MCINOTIFY with wParam and lParam swapped, so every notification of
//   device 257 reads as "successful" (see kDeviceId).
// - MCI_STATUS: number of tracks, mode, media present, ready, current
//   track; other items give MCIERR_UNSUPPORTED_FUNCTION (the game asks only
//   for the number of tracks, and treats that error as "no CD").
//
// Audio goes out through waveOut (one stream, 16-bit PCM in the file's rate
// and channels), decoded by stb_vorbis on a player thread.

#include "host/cd_audio.h"

#define STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>

#include <atomic>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <thread>
#include <vector>

namespace s3re::host_exe {

namespace {

// The device id GOG's _INMM.dll gives the cdaudio device (seen in its log,
// 2026-12-12). It matters: CCDAudio's window procedure forwards
// MM_MCINOTIFY with wParam and lParam swapped (win32_cdaudio_proc.cpp), so
// CSiedlerMainWindow::OnMciNotify takes the device id's low byte as the
// notify flags, and only 1 (MCI_NOTIFY_SUCCESSFUL) starts the next track.
// With id 0xcda the game never played a second track.
constexpr MCIDEVICEID kDeviceId = 257;
constexpr int kMaxTracks = 99;
constexpr int kBuffers = 4;
constexpr int kBufferFrames = 8192;  // per buffer (about 0.19 s at 44.1 kHz)

std::wstring g_musicDir;
LogFn g_log = nullptr;
SendCommandFn g_loggedTarget = nullptr;

// winmm's own mciSendCommandA, for every other device.
SendCommandFn WinmmSendCommand() {
    static const auto function = reinterpret_cast<SendCommandFn>(
        GetProcAddress(LoadLibraryW(L"winmm.dll"), "mciSendCommandA"));
    return function;
}

void Logf(const char* format, ...) {
    if (g_log == nullptr) {
        return;
    }
    char text[512];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    g_log("%s", text);
}

std::wstring TrackPath(int track) {
    wchar_t name[32];
    std::swprintf(name, 32, L"\\Track%02d.ogg", track);
    return g_musicDir + name;
}

struct Device {
    std::mutex mutex;
    int openCount = 0;
    int trackCount = 0;
    DWORD timeFormat = MCI_FORMAT_MSF;
    // The pending notification of the running play (or none).
    HWND notifyWindow = nullptr;
    bool notifyPending = false;
    // The player.
    std::thread player;
    std::atomic<bool> stop{false};
    std::atomic<bool> playing{false};
    std::atomic<int> currentTrack{1};
};

Device& TheDevice() {
    static Device device;
    return device;
}

void PostNotify(HWND window, WPARAM flags) {
    if (window != nullptr) {
        PostMessageA(window, MM_MCINOTIFY, flags, kDeviceId);
    }
    Logf("cdaudio: notify %s to %p",
         flags == MCI_NOTIFY_SUCCESSFUL   ? "successful"
         : flags == MCI_NOTIFY_SUPERSEDED ? "superseded"
         : flags == MCI_NOTIFY_ABORTED    ? "aborted"
                                          : "failure",
         static_cast<void*>(window));
}

// Ends a pending notification with `flags` (device mutex held).
void EndPendingNotify(Device& d, WPARAM flags) {
    if (d.notifyPending) {
        d.notifyPending = false;
        PostNotify(d.notifyWindow, flags);
    }
}

// Stops the player thread (device mutex held; the thread takes the mutex
// only to end its notification, and checks `stop` first).
void StopPlayer(Device& d) {
    d.stop = true;
    if (d.player.joinable()) {
        d.mutex.unlock();
        d.player.join();
        d.mutex.lock();
    }
    d.stop = false;
    d.playing = false;
}

// Plays one file to its end or until `stop`; false when stopped.
bool PlayFile(Device& d, int track) {
    int error = 0;
    const std::wstring path = TrackPath(track);
    char narrow[MAX_PATH * 2];
    WideCharToMultiByte(CP_ACP, 0, path.c_str(), -1, narrow, sizeof(narrow), nullptr, nullptr);
    stb_vorbis* vorbis = stb_vorbis_open_filename(narrow, &error, nullptr);
    if (vorbis == nullptr) {
        Logf("cdaudio: track %d: no file (%ls)", track, path.c_str());
        return !d.stop;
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
        Logf("cdaudio: track %d: waveOutOpen failed", track);
        stb_vorbis_close(vorbis);
        CloseHandle(done);
        return !d.stop;
    }
    Logf("cdaudio: track %d playing (%u Hz, %d channel(s))", track, info.sample_rate, info.channels);
    std::vector<std::vector<short>> data(kBuffers, std::vector<short>(kBufferFrames * info.channels));
    WAVEHDR headers[kBuffers] = {};
    bool queued[kBuffers] = {};
    bool ended = false;
    while (!d.stop) {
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
    return !d.stop;
}

void PlayerThread(int from, int to) {
    Device& d = TheDevice();
    bool finished = true;
    for (int track = from; track < to; ++track) {
        d.currentTrack = track;
        if (!PlayFile(d, track)) {
            finished = false;
            break;
        }
    }
    if (finished && !d.stop) {
        std::lock_guard<std::mutex> lock(d.mutex);
        if (!d.stop) {
            d.playing = false;
            EndPendingNotify(d, MCI_NOTIFY_SUCCESSFUL);
        }
    }
}

int CountTracks() {
    int count = 0;
    for (int track = 1; track <= kMaxTracks; ++track) {
        if (GetFileAttributesW(TrackPath(track).c_str()) != INVALID_FILE_ATTRIBUTES) {
            count = track;
        }
    }
    return count;
}

int TrackOf(DWORD position, DWORD timeFormat) {
    return timeFormat == MCI_FORMAT_TMSF ? static_cast<int>(MCI_TMSF_TRACK(position)) : 1;
}

// After a command with MCI_NOTIFY that completed at once.
void NotifyDone(DWORD_PTR flags, DWORD_PTR parameters) {
    if ((flags & MCI_NOTIFY) != 0 && parameters != 0) {
        PostNotify(reinterpret_cast<HWND>(reinterpret_cast<MCI_GENERIC_PARMS*>(parameters)->dwCallback),
                   MCI_NOTIFY_SUCCESSFUL);
    }
}

MCIERROR Open(DWORD_PTR flags, MCI_OPEN_PARMSA* p) {
    Device& d = TheDevice();
    std::lock_guard<std::mutex> lock(d.mutex);
    if (d.openCount == 0) {
        d.trackCount = CountTracks();
        d.timeFormat = MCI_FORMAT_MSF;
        d.currentTrack = 1;
    }
    if (d.trackCount == 0) {
        Logf("cdaudio: open: no tracks in %ls", g_musicDir.c_str());
        return MCIERR_DEVICE_NOT_READY;
    }
    ++d.openCount;
    p->wDeviceID = kDeviceId;
    NotifyDone(flags, reinterpret_cast<DWORD_PTR>(p));
    return 0;
}

MCIERROR Play(DWORD_PTR flags, MCI_PLAY_PARMS* p) {
    Device& d = TheDevice();
    std::lock_guard<std::mutex> lock(d.mutex);
    const int first = d.trackCount >= 2 ? 2 : 1;
    int from = (flags & MCI_FROM) != 0 && p != nullptr ? TrackOf(p->dwFrom, d.timeFormat) : first;
    int to = (flags & MCI_TO) != 0 && p != nullptr ? TrackOf(p->dwTo, d.timeFormat) : d.trackCount + 1;
    if (from < 1 || from > d.trackCount || to > d.trackCount + 1) {
        return MCIERR_OUTOFRANGE;
    }
    d.notifyPending = false;  // dropped without a message (GOG's DLL)
    StopPlayer(d);
    if ((flags & MCI_NOTIFY) != 0 && p != nullptr) {
        d.notifyWindow = reinterpret_cast<HWND>(p->dwCallback);
        d.notifyPending = true;
    }
    d.playing = true;
    d.player = std::thread(PlayerThread, from, to);
    return 0;
}

MCIERROR Stop(DWORD_PTR flags, DWORD_PTR parameters) {
    Device& d = TheDevice();
    std::lock_guard<std::mutex> lock(d.mutex);
    StopPlayer(d);
    EndPendingNotify(d, MCI_NOTIFY_SUCCESSFUL);  // GOG's DLL; the real driver: aborted
    NotifyDone(flags, parameters);
    return 0;
}

MCIERROR Close(DWORD_PTR flags, DWORD_PTR parameters) {
    Device& d = TheDevice();
    std::lock_guard<std::mutex> lock(d.mutex);
    if (d.openCount > 0 && --d.openCount == 0) {
        d.notifyPending = false;  // dropped without a message (GOG's DLL)
        StopPlayer(d);
    }
    NotifyDone(flags, parameters);
    return 0;
}

MCIERROR Set(DWORD_PTR flags, MCI_SET_PARMS* p) {
    Device& d = TheDevice();
    std::lock_guard<std::mutex> lock(d.mutex);
    if ((flags & MCI_SET_TIME_FORMAT) != 0 && p != nullptr) {
        if (p->dwTimeFormat != MCI_FORMAT_TMSF && p->dwTimeFormat != MCI_FORMAT_MSF &&
            p->dwTimeFormat != MCI_FORMAT_MILLISECONDS) {
            return MCIERR_BAD_TIME_FORMAT;
        }
        d.timeFormat = p->dwTimeFormat;
    }
    NotifyDone(flags, reinterpret_cast<DWORD_PTR>(p));
    return 0;
}

MCIERROR Status(DWORD_PTR flags, MCI_STATUS_PARMS* p) {
    Device& d = TheDevice();
    std::lock_guard<std::mutex> lock(d.mutex);
    if ((flags & MCI_STATUS_ITEM) == 0 || p == nullptr) {
        return MCIERR_MISSING_PARAMETER;
    }
    switch (p->dwItem) {
    case MCI_STATUS_NUMBER_OF_TRACKS:
        p->dwReturn = static_cast<DWORD_PTR>(d.trackCount);
        break;
    case MCI_STATUS_MODE:
        p->dwReturn = d.playing ? MCI_MODE_PLAY : MCI_MODE_STOP;
        break;
    case MCI_STATUS_MEDIA_PRESENT:
    case MCI_STATUS_READY:
        p->dwReturn = TRUE;
        break;
    case MCI_STATUS_CURRENT_TRACK:
        p->dwReturn = static_cast<DWORD_PTR>(d.currentTrack.load());
        break;
    default:
        return MCIERR_UNSUPPORTED_FUNCTION;
    }
    NotifyDone(flags, reinterpret_cast<DWORD_PTR>(p));
    return 0;
}

}  // namespace

void CdAudioSetup(const std::wstring& gameDir, LogFn log) {
    g_musicDir = gameDir + L"\\MUSIC";
    g_log = log;
}

MCIERROR WINAPI CdAudioSendCommand(MCIDEVICEID device, UINT message, DWORD_PTR flags, DWORD_PTR parameters) {
    if (message == MCI_OPEN) {
        auto* p = reinterpret_cast<MCI_OPEN_PARMSA*>(parameters);
        const bool byName = (flags & MCI_OPEN_TYPE) != 0 && (flags & MCI_OPEN_TYPE_ID) == 0;
        if (p != nullptr && byName && p->lpstrDeviceType != nullptr && _stricmp(p->lpstrDeviceType, "cdaudio") == 0) {
            return Open(flags, p);
        }
        return WinmmSendCommand()(device, message, flags, parameters);
    }
    if (device != kDeviceId) {
        return WinmmSendCommand()(device, message, flags, parameters);
    }
    switch (message) {
    case MCI_PLAY:
        return Play(flags, reinterpret_cast<MCI_PLAY_PARMS*>(parameters));
    case MCI_STOP:
    case MCI_PAUSE:
        return Stop(flags, parameters);
    case MCI_CLOSE:
        return Close(flags, parameters);
    case MCI_SET:
        return Set(flags, reinterpret_cast<MCI_SET_PARMS*>(parameters));
    case MCI_STATUS:
        return Status(flags, reinterpret_cast<MCI_STATUS_PARMS*>(parameters));
    default:
        return MCIERR_UNSUPPORTED_FUNCTION;
    }
}

void CdAudioSetLoggedTarget(SendCommandFn target) { g_loggedTarget = target; }

MCIERROR WINAPI CdAudioLoggedSendCommand(MCIDEVICEID device, UINT message, DWORD_PTR flags, DWORD_PTR parameters) {
    const DWORD start = GetTickCount();
    // The parameter block's fields as the game fills them (MCI_OPEN: the
    // type text; MCI_PLAY: from/to; MCI_SET: the time format; MCI_STATUS:
    // the item).
    char details[160] = "";
    if (parameters != 0) {
        if (message == MCI_OPEN) {
            const auto* p = reinterpret_cast<const MCI_OPEN_PARMSA*>(parameters);
            std::snprintf(details, sizeof(details), " type '%s'",
                          (flags & MCI_OPEN_TYPE) != 0 && (flags & MCI_OPEN_TYPE_ID) == 0 && p->lpstrDeviceType
                              ? p->lpstrDeviceType
                              : "?");
        } else if (message == MCI_PLAY) {
            const auto* p = reinterpret_cast<const MCI_PLAY_PARMS*>(parameters);
            std::snprintf(details, sizeof(details), " from %08lx to %08lx", static_cast<unsigned long>(p->dwFrom),
                          static_cast<unsigned long>(p->dwTo));
        } else if (message == MCI_SET) {
            std::snprintf(details, sizeof(details), " format %lu",
                          static_cast<unsigned long>(reinterpret_cast<const MCI_SET_PARMS*>(parameters)->dwTimeFormat));
        } else if (message == MCI_STATUS) {
            std::snprintf(details, sizeof(details), " item %lu",
                          static_cast<unsigned long>(reinterpret_cast<const MCI_STATUS_PARMS*>(parameters)->dwItem));
        }
    }
    const MCIERROR result = g_loggedTarget(device, message, flags, parameters);
    char returned[64] = "";
    if (result == 0 && parameters != 0) {
        if (message == MCI_OPEN) {
            std::snprintf(returned, sizeof(returned), " -> device %u",
                          reinterpret_cast<const MCI_OPEN_PARMSA*>(parameters)->wDeviceID);
        } else if (message == MCI_STATUS) {
            std::snprintf(returned, sizeof(returned), " -> %lu",
                          static_cast<unsigned long>(reinterpret_cast<const MCI_STATUS_PARMS*>(parameters)->dwReturn));
        }
    }
    Logf("mci: device %u message 0x%x flags 0x%lx%s: result 0x%lx%s (%lu ms)", device, message,
         static_cast<unsigned long>(flags), details, static_cast<unsigned long>(result), returned,
         static_cast<unsigned long>(GetTickCount() - start));
    return result;
}

}  // namespace s3re::host_exe
