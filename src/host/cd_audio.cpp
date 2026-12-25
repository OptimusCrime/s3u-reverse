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
// The files and the sound itself: cd_audio_tracks.h (Windows:
// cd_audio_tracks_windows.cpp; the portable program: portable/cd_audio_tracks.cpp).

#include "host/cd_audio.h"

#include "host/cd_audio_tracks.h"
#include "msvc6/system_c.h"
#include "system/cd_audio.h"

#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <thread>

namespace s3re::host_exe {

using namespace s3re::cd_audio;

namespace {

LogFn g_log = nullptr;

}  // namespace

void CdAudioLog(const char* format, ...) {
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

namespace {

// The device id GOG's _INMM.dll gives the cdaudio device (seen in its log,
// 2026-12-12). It matters: CCDAudio's window procedure forwards
// MM_MCINOTIFY with wParam and lParam swapped (win32_cdaudio_proc.cpp), so
// CSiedlerMainWindow::OnMciNotify takes the device id's low byte as the
// notify flags, and only 1 (kNotifySuccessful) starts the next track.
// With id 0xcda the game never played a second track.
constexpr std::uint32_t kDeviceId = 257;
constexpr int kMaxTracks = 99;

SendCommandFn g_loggedTarget = nullptr;

struct Device {
    std::mutex mutex;
    int openCount = 0;
    int trackCount = 0;
    std::uint32_t timeFormat = kMinutes;
    // The pending notification of the running play (or none).
    void* notifyWindow = nullptr;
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

void PostNotify(void* window, std::uintptr_t flags) {
    if (window != nullptr) {
        TellWindow(window, kNotifyMessage, flags, kDeviceId);
    }
    CdAudioLog("cdaudio: notify %s to %p",
         flags == kNotifySuccessful   ? "successful"
         : flags == kNotifySuperseded ? "superseded"
         : flags == kNotifyAborted    ? "aborted"
                                          : "failure",
         window);
}

// Ends a pending notification with `flags` (device mutex held).
void EndPendingNotify(Device& d, std::uintptr_t flags) {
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

void PlayerThread(int from, int to) {
    Device& d = TheDevice();
    bool finished = true;
    for (int track = from; track < to; ++track) {
        d.currentTrack = track;
        if (!PlayTrack(track, d.stop)) {
            finished = false;
            break;
        }
    }
    if (finished && !d.stop) {
        std::lock_guard<std::mutex> lock(d.mutex);
        if (!d.stop) {
            d.playing = false;
            EndPendingNotify(d, kNotifySuccessful);
        }
    }
}

int CountTracks() {
    int count = 0;
    for (int track = 1; track <= kMaxTracks; ++track) {
        if (TrackExists(track)) {
            count = track;
        }
    }
    return count;
}

int TrackOf(std::uint32_t position, std::uint32_t timeFormat) {
    return timeFormat == kTracks ? static_cast<int>(TrackOfPosition(position)) : 1;
}

// After a command with kNotify that completed at once.
void NotifyDone(std::uintptr_t flags, std::uintptr_t parameters) {
    if ((flags & kNotify) != 0 && parameters != 0) {
        PostNotify(*reinterpret_cast<void**>(parameters),
                   kNotifySuccessful);
    }
}

std::uint32_t Open(std::uintptr_t flags, OpenParameters* p) {
    Device& d = TheDevice();
    std::lock_guard<std::mutex> lock(d.mutex);
    if (d.openCount == 0) {
        d.trackCount = CountTracks();
        d.timeFormat = kMinutes;
        d.currentTrack = 1;
    }
    if (d.trackCount == 0) {
        CdAudioLog("cdaudio: open: no tracks");
        return kDeviceNotReady;
    }
    ++d.openCount;
    p->device = kDeviceId;
    NotifyDone(flags, reinterpret_cast<std::uintptr_t>(p));
    return 0;
}

std::uint32_t Play(std::uintptr_t flags, PlayParameters* p) {
    Device& d = TheDevice();
    std::lock_guard<std::mutex> lock(d.mutex);
    const int first = d.trackCount >= 2 ? 2 : 1;
    int from = (flags & kFrom) != 0 && p != nullptr ? TrackOf(p->from, d.timeFormat) : first;
    int to = (flags & kTo) != 0 && p != nullptr ? TrackOf(p->to, d.timeFormat) : d.trackCount + 1;
    if (from < 1 || from > d.trackCount || to > d.trackCount + 1) {
        return kOutOfRange;
    }
    d.notifyPending = false;  // dropped without a message (GOG's DLL)
    StopPlayer(d);
    if ((flags & kNotify) != 0 && p != nullptr) {
        d.notifyWindow = p->callback;
        d.notifyPending = true;
    }
    d.playing = true;
    d.player = std::thread(PlayerThread, from, to);
    return 0;
}

std::uint32_t Stop(std::uintptr_t flags, std::uintptr_t parameters) {
    Device& d = TheDevice();
    std::lock_guard<std::mutex> lock(d.mutex);
    StopPlayer(d);
    EndPendingNotify(d, kNotifySuccessful);  // GOG's DLL; the real driver: aborted
    NotifyDone(flags, parameters);
    return 0;
}

std::uint32_t Close(std::uintptr_t flags, std::uintptr_t parameters) {
    Device& d = TheDevice();
    std::lock_guard<std::mutex> lock(d.mutex);
    if (d.openCount > 0 && --d.openCount == 0) {
        d.notifyPending = false;  // dropped without a message (GOG's DLL)
        StopPlayer(d);
    }
    NotifyDone(flags, parameters);
    return 0;
}

std::uint32_t Set(std::uintptr_t flags, SetParameters* p) {
    Device& d = TheDevice();
    std::lock_guard<std::mutex> lock(d.mutex);
    if ((flags & kTimeFormat) != 0 && p != nullptr) {
        if (p->timeFormat != kTracks && p->timeFormat != kMinutes &&
            p->timeFormat != kMilliseconds) {
            return kBadTimeFormat;
        }
        d.timeFormat = p->timeFormat;
    }
    NotifyDone(flags, reinterpret_cast<std::uintptr_t>(p));
    return 0;
}

std::uint32_t Status(std::uintptr_t flags, StatusParameters* p) {
    Device& d = TheDevice();
    std::lock_guard<std::mutex> lock(d.mutex);
    if ((flags & kStatusItem) == 0 || p == nullptr) {
        return kMissingParameter;
    }
    switch (p->item) {
    case kNumberOfTracks:
        p->result = static_cast<std::uintptr_t>(d.trackCount);
        break;
    case kMode:
        p->result = d.playing ? kModePlaying : kModeStopped;
        break;
    case kMediaPresent:
    case kReady:
        p->result = 1;
        break;
    case kCurrentTrack:
        p->result = static_cast<std::uintptr_t>(d.currentTrack.load());
        break;
    default:
        return kUnsupportedFunction;
    }
    NotifyDone(flags, reinterpret_cast<std::uintptr_t>(p));
    return 0;
}

}  // namespace

void CdAudioSetup(const std::filesystem::path& gameDir, LogFn log) {
    SetGameFolder(gameDir);
    g_log = log;
}

std::uint32_t __stdcall CdAudioSendCommand(std::uint32_t device, std::uint32_t message, std::uintptr_t flags, std::uintptr_t parameters) {
    if (message == kOpen) {
        auto* p = reinterpret_cast<OpenParameters*>(parameters);
        const bool byName = (flags & kDeviceType) != 0 && (flags & kDeviceTypeIsNumber) == 0;
        if (p != nullptr && byName && p->deviceType != nullptr && s3re::system_c::CompareIgnoringCase(p->deviceType, "cdaudio") == 0) {
            return Open(flags, p);
        }
        return OtherDevice(device, message, flags, parameters);
    }
    if (device != kDeviceId) {
        return OtherDevice(device, message, flags, parameters);
    }
    switch (message) {
    case kPlay:
        return Play(flags, reinterpret_cast<PlayParameters*>(parameters));
    case kStop:
    case kPause:
        return Stop(flags, parameters);
    case kClose:
        return Close(flags, parameters);
    case kSet:
        return Set(flags, reinterpret_cast<SetParameters*>(parameters));
    case kStatus:
        return Status(flags, reinterpret_cast<StatusParameters*>(parameters));
    default:
        return kUnsupportedFunction;
    }
}

void CdAudioSetLoggedTarget(SendCommandFn target) { g_loggedTarget = target; }

std::uint32_t __stdcall CdAudioLoggedSendCommand(std::uint32_t device, std::uint32_t message, std::uintptr_t flags, std::uintptr_t parameters) {
    const auto start = std::chrono::steady_clock::now();
    // The parameter block's fields as the game fills them (kOpen: the
    // type text; kPlay: from/to; kSet: the time format; kStatus:
    // the item).
    char details[160] = "";
    if (parameters != 0) {
        if (message == kOpen) {
            const auto* p = reinterpret_cast<const OpenParameters*>(parameters);
            std::snprintf(details, sizeof(details), " type '%s'",
                          (flags & kDeviceType) != 0 && (flags & kDeviceTypeIsNumber) == 0 && p->deviceType
                              ? p->deviceType
                              : "?");
        } else if (message == kPlay) {
            const auto* p = reinterpret_cast<const PlayParameters*>(parameters);
            std::snprintf(details, sizeof(details), " from %08lx to %08lx", static_cast<unsigned long>(p->from),
                          static_cast<unsigned long>(p->to));
        } else if (message == kSet) {
            std::snprintf(details, sizeof(details), " format %lu",
                          static_cast<unsigned long>(reinterpret_cast<const SetParameters*>(parameters)->timeFormat));
        } else if (message == kStatus) {
            std::snprintf(details, sizeof(details), " item %lu",
                          static_cast<unsigned long>(reinterpret_cast<const StatusParameters*>(parameters)->item));
        }
    }
    const std::uint32_t result = g_loggedTarget(device, message, flags, parameters);
    char returned[64] = "";
    if (result == 0 && parameters != 0) {
        if (message == kOpen) {
            std::snprintf(returned, sizeof(returned), " -> device %u",
                          reinterpret_cast<const OpenParameters*>(parameters)->device);
        } else if (message == kStatus) {
            std::snprintf(returned, sizeof(returned), " -> %lu",
                          static_cast<unsigned long>(reinterpret_cast<const StatusParameters*>(parameters)->result));
        }
    }
    CdAudioLog("mci: device %u message 0x%x flags 0x%lx%s: result 0x%lx%s (%lu ms)", device, message,
         static_cast<unsigned long>(flags), details, static_cast<unsigned long>(result), returned,
         static_cast<unsigned long>(std::chrono::duration_cast<std::chrono::milliseconds>(
             std::chrono::steady_clock::now() - start).count()));
    return result;
}

}  // namespace s3re::host_exe
