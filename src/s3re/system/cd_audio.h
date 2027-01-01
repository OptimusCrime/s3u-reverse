#pragma once

// The commands that play an audio CD (SendPlayerCommand, system/media.h): Windows' MCI, whose
// numbers and parameters the original uses. Answered by host/cd_audio.cpp.

#include <cstdint>

namespace s3re::cd_audio {

// Commands (MCI_OPEN, ...).
constexpr std::uint32_t kOpen = 0x803;
constexpr std::uint32_t kClose = 0x804;
constexpr std::uint32_t kPlay = 0x806;
constexpr std::uint32_t kStop = 0x808;
constexpr std::uint32_t kPause = 0x809;
constexpr std::uint32_t kSet = 0x80d;
constexpr std::uint32_t kStatus = 0x814;

// Flags: which parameters are given, and whether the window is told of the end.
constexpr std::uintptr_t kNotify = 1;
constexpr std::uintptr_t kFrom = 4;
constexpr std::uintptr_t kTo = 8;
constexpr std::uintptr_t kStatusItem = 0x100;
constexpr std::uintptr_t kTimeFormat = 0x400;
constexpr std::uintptr_t kDeviceType = 0x2000;
constexpr std::uintptr_t kDeviceTypeIsNumber = 0x1000;

// How places on the CD are given: milliseconds, minute/second/frame, or the track first.
constexpr std::uint32_t kMilliseconds = 0;
constexpr std::uint32_t kMinutes = 2;
constexpr std::uint32_t kTracks = 10;
constexpr std::uint32_t TrackOfPosition(std::uint32_t position) { return position & 0xff; }

// What kStatus is asked for, and the answers to kMode.
constexpr std::uint32_t kNumberOfTracks = 3;
constexpr std::uint32_t kMode = 4;
constexpr std::uint32_t kMediaPresent = 5;
constexpr std::uint32_t kReady = 7;
constexpr std::uint32_t kCurrentTrack = 8;
constexpr std::uintptr_t kModeStopped = 525;
constexpr std::uintptr_t kModePlaying = 526;

// Errors (MCIERR_...).
constexpr std::uint32_t kMissingParameter = 273;
constexpr std::uint32_t kUnsupportedFunction = 274;
constexpr std::uint32_t kDeviceNotReady = 276;
constexpr std::uint32_t kOutOfRange = 282;
constexpr std::uint32_t kBadTimeFormat = 293;

// The message to the window (wParam: how it ended, lParam: the device).
constexpr std::uint32_t kNotifyMessage = 0x3b9;
constexpr std::uintptr_t kNotifySuccessful = 1;
constexpr std::uintptr_t kNotifySuperseded = 2;
constexpr std::uintptr_t kNotifyAborted = 4;

#pragma pack(push, 1)  // as Windows declares them
// What every command's parameters start with (MCI_GENERIC_PARMS).
struct CommonParameters {
    void* callback;  // the window told of the command's end
};
struct OpenParameters {
    void* callback;
    std::uint32_t device;
    const char* deviceType;
    const char* elementName;
    const char* alias;
};
struct PlayParameters {
    void* callback;
    std::uint32_t from;
    std::uint32_t to;
};
struct SetParameters {
    void* callback;
    std::uint32_t timeFormat;
    std::uint32_t audio;
};
struct StatusParameters {
    void* callback;
    std::uintptr_t result;
    std::uint32_t item;
    std::uint32_t track;
};
#pragma pack(pop)

}  // namespace s3re::cd_audio
