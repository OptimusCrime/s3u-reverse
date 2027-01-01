// The music player for the CD audio tracks (Win32\cdaudio.cpp, re/win32_framework.md; on the GOG release the original's
// calls go to _INMM.dll, which plays the tracks from files). Play and Stop post to the CD window, whose thread does the
// work.

#include "game/framework/win32_throwers.h"
#include "game/framework/win32_cdaudio_layout.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "registration.h"
#include "system/cd_audio.h"
#include "system/media.h"
#include "system/windowing.h"

#include "game/call.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

namespace {

using framework::CCDAudio;

constexpr std::uint32_t kMciSet = 0x80d;
constexpr std::uint32_t kMciStop = 0x808;
constexpr std::uint32_t kMciStatus = 0x814;
constexpr std::uint32_t kMciSetTimeFormat = 0x400;     // MCI_SET_TIME_FORMAT
constexpr std::uint32_t kMciStatusItem = 0x100;        // MCI_STATUS_ITEM
constexpr std::uint32_t kFormatTmsf = 10;              // MCI_FORMAT_TMSF
constexpr std::uint32_t kStatusNumberOfTracks = 3;     // MCI_STATUS_NUMBER_OF_TRACKS
constexpr std::uint32_t kUnsupportedFunction = 0x106;  // MCIERR_UNSUPPORTED_FUNCTION
constexpr std::uint32_t kMessagePlay = 0x600;          // to the CD window: play (lParam: to << 16 | from)
constexpr std::uint32_t kMessageStop = 0x601;
constexpr std::uint32_t kMciOpen = 0x803;
constexpr std::uint32_t kMciClose = 0x804;
constexpr std::uint32_t kMciPlay = 0x806;
constexpr std::uint32_t kOpenTypeShareable = 0x2100;  // MCI_OPEN_TYPE | MCI_OPEN_SHAREABLE
constexpr std::uint32_t kMciNotify = 1;               // MCI_NOTIFY
constexpr std::uint32_t kMciFrom = 4;                 // MCI_FROM
constexpr std::uint32_t kMciTo = 8;                   // MCI_TO
constexpr std::uint32_t kMciErrorMask = 0xFFFF;       // the error code part of an MCIERROR
constexpr std::uint32_t kNoTrack = 0xFFFFFFFF;        // DoPlay's "from the start" / "to the end"
constexpr std::uint32_t kTrackMask = 0xFF;            // MCI_MAKE_TMSF(track, 0, 0, 0)
constexpr std::uint32_t kLineOpen = 83;               // the checks' lines in cdaudio.cpp
constexpr std::uint32_t kLineClose = 155;

// The MCI checks: an error (its low word) is thrown as CMCIException.
void CheckMci(std::uint32_t error, std::uint32_t line) {
    if ((error & kMciErrorMask) != 0) {
        Win32_ThrowMCIError(texts::kErrorCheck.c_str(), texts::kCDAudioFile.c_str(), line, error);
    }
}

std::uint32_t SendCommand(std::uint32_t device, std::uint32_t message, std::uint32_t flags, void* parameters) {
    return SendPlayerCommand(device, message, flags, parameters);
}

// Logs the error and returns it.
std::uint32_t LogError(const GameText& format, std::uint32_t error) {
    DebugLog(format, error);
    return error;
}

}  // namespace

framework::CCDAudio g_cdAudio;

S3RE_METHOD(0x006154c0, framework::CCDAudio::CCDAudio);

// Constructor of the CD music player (not opened yet).
framework::CCDAudio::CCDAudio() : instance(nullptr), device(0), window(nullptr), notified(0) {}

S3RE_METHOD(0x00615e60, framework::CCDAudio::SetTimeFormatTMSF);

// Makes the device count in tracks (track/minute/second/frame), so that Play takes track numbers.
std::uint32_t framework::CCDAudio::SetTimeFormatTMSF() {
    cd_audio::SetParameters parameters{nullptr, kFormatTmsf, 0};
    const std::uint32_t error = SendCommand(device, kMciSet, kMciSetTimeFormat, &parameters);
    if (error != 0) {
        return LogError(texts::kCDSetTimeFormatError, error);
    }
    return 0;
}

S3RE_METHOD(0x00615ea0, framework::CCDAudio::Play);

// Asks the CD window's thread to play tracks `from` to `to`.
std::uint32_t framework::CCDAudio::Play(std::uint32_t from, std::uint32_t to) {
    void* const window = this->window;
    if (window == nullptr) {
        return 0;
    }
    const std::uint32_t range = (to & 0xFFFF) << 16 | (from & 0xFFFF);
    return static_cast<std::uint32_t>(PostToWindow(window, kMessagePlay, 0, range));
}

S3RE_METHOD(0x00615f70, framework::CCDAudio::Stop);

// Asks the CD window's thread to stop the music.
void framework::CCDAudio::Stop() {
    void* const window = this->window;
    if (window == nullptr) {
        return;
    }
    static_cast<std::uint32_t>(PostToWindow(window, kMessageStop, 0, 0));
}

S3RE_METHOD(0x00615f90, framework::CCDAudio::DoStop);

// Stops the CD device (on the CD window's thread).
void framework::CCDAudio::DoStop() {
    const std::uint32_t device = this->device;
    if (device == 0) {
        return;
    }
    const std::uint32_t error = SendCommand(device, kMciStop, 0, nullptr);
    if (error != 0) {
        LogError(texts::kCDStopError, error);
        return;
    }
}

S3RE_METHOD(0x00615fc0, framework::CCDAudio::GetTrackCount);

// The number of tracks on the CD (0 if unknown).
std::uint32_t framework::CCDAudio::GetTrackCount() {
    const std::uint32_t device = this->device;
    if (device == 0) {
        return 0;
    }
    cd_audio::StatusParameters parameters{nullptr, 0, kStatusNumberOfTracks, 0};
    const std::uint32_t error = SendCommand(device, kMciStatus, kMciStatusItem, &parameters);
    if (error == kUnsupportedFunction) {
        return 0;
    }
    if (error != 0) {
        DebugLog(texts::kCDGetTrackCountError, error);
        return 0;
    }
    return static_cast<std::uint32_t>(parameters.result);  // x64-ok: a number, no address
}

S3RE_METHOD(0x00615740, framework::CCDAudio::Open);

// Opens the CD audio device; MCI notifications go to the hidden callback window.
std::uint32_t framework::CCDAudio::Open() {
    cd_audio::OpenParameters parameters{window, 0, texts::kCDAudioDevice.c_str(), nullptr, nullptr};
    const std::uint32_t error = SendCommand(0, kMciOpen, kOpenTypeShareable, &parameters);
    CheckMci(error, kLineOpen);
    device = parameters.device;
    return parameters.device;
}

S3RE_METHOD(0x00615e20, framework::CCDAudio::Close);

// Closes the CD audio device.
std::uint32_t framework::CCDAudio::Close() {
    const std::uint32_t result = SendCommand(device, kMciClose, 0, nullptr);
    CheckMci(result, kLineClose);
    device = 0;
    return result;
}

S3RE_METHOD(0x00615ee0, framework::CCDAudio::DoPlay);

// Plays tracks `from` to `to` (on the CD window's thread, posted by Play); the last track plays to the disc's end; the
// window is told when the music ends.
void framework::CCDAudio::DoPlay(std::uint32_t from, std::uint32_t to) {
    CCDAudio* const cd = this;
    if (cd->device == 0) {
        return;
    }
    cd_audio::PlayParameters parameters{cd->window, from & kTrackMask, (to + 1) & kTrackMask};
    std::uint32_t flags = cd->window != nullptr ? kMciNotify : 0;
    if (from != kNoTrack) {
        flags |= kMciFrom;
    }
    if (to != kNoTrack && to < GetTrackCount()) {
        flags |= kMciTo;
    }
    const std::uint32_t error = SendCommand(cd->device, kMciPlay, flags, &parameters);
    if (error != 0) {
        LogError(texts::kCDPlayError, error);
        return;
    }
}

S3RE_METHOD(0x00615500, framework::CCDAudio::~CCDAudio);

framework::CCDAudio::~CCDAudio() noexcept(false) { CloseDevice(); }

// Closes the device if it is open: the player's end.
void framework::CCDAudio::CloseDevice() {
    if (device != 0) {
        Close();
    }
}

}  // namespace s3re::game
