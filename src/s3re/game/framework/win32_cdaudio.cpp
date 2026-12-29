// Win32::CCDAudio (Win32\cdaudio.cpp; RTTI name): the music player for
// the CD audio tracks (on the GOG release, mciSendCommandA is GOG's
// _INMM.dll, which plays the tracks from files). Layout and the other
// members: re/win32_framework.md.
//
// CCDAudio::CCDAudio (0x006154c0): +4, +8, +0xc, +0x14 = 0 (+0x10 is left),
//   vtable 0x65d944. EAX = this.
// SetTimeFormatTMSF (0x00615e60): mciSendCommandA(device +8, MCI_SET
//   (0x80d), MCI_SET_TIME_FORMAT (0x400), {callback (uninitialized),
//   MCI_FORMAT_TMSF (10)}); an error is logged ("CD: Error during
//   SetTimeFormat: %u"). EAX: 0, or the error (the release DebugLog is a bare
//   `ret`; Init passes EAX on).
// Play (0x00615ea0): (from, to) ret 8: with a window (+0xc),
//   PostMessageA(window, 0x600, 0, to << 16 | from (16 bits each)); the
//   window procedure plays on the thread that created it. EAX: the window
//   (0) or PostMessage's result.
// Stop (0x00615f70): with a window, PostMessageA(window, 0x601, 0, 0).
// DoStop (0x00615f90): with a device, mciSendCommandA(device, MCI_STOP
//   (0x808), 0, null); an error is logged ("CD: Error during stop: %u").
//   EAX as SetTimeFormatTMSF's (or the null device).
// GetTrackCount (0x00615fc0): with a device, mciSendCommandA(device,
//   MCI_STATUS (0x814), MCI_STATUS_ITEM (0x100), {callback (uninitialized),
//   return, MCI_STATUS_NUMBER_OF_TRACKS (3)}): MCIERR_UNSUPPORTED_FUNCTION
//   (0x106) gives 0 without a log, another error is logged ("CD: Error
//   during GetTrackCount: %u") and gives 0, success the returned count.
//   Without a device EAX = 0 (the device field).
//
// Session 58 (wip/framework-errors), with ThrowMCIError done:
// Open (0x00615740): mciSendCommandA(0, MCI_OPEN (0x803), MCI_OPEN_TYPE |
//   MCI_OPEN_SHAREABLE (0x2100), {callback = the window (+0xc), device 0,
//   type "cdaudio", no element, no alias}); an error (its low word) goes to
//   Win32::ThrowMCIError("error check", cdaudio.cpp, 83, error); then +8 =
//   the device id from the block. EAX: the device id.
// Close (0x00615e20): mciSendCommandA(device, MCI_CLOSE (0x804), 0, null);
//   an error (low word) to ThrowMCIError(..., 155, error); +8 = 0. EAX:
//   mciSendCommandA's result.
// DoPlay (0x00615ee0): (from, to) ret 8, on the CD window's thread: with a
//   device, mciSendCommandA(device, MCI_PLAY (0x806), flags, {callback =
//   the window, from = from & 0xff, to = (to + 1) & 0xff}): MCI_NOTIFY with
//   a window, MCI_FROM unless from is -1, MCI_TO when to is not -1 and less
//   than GetTrackCount() (so the last track plays to the disc's end); an
//   error is logged ("CD: Error during play: %u"). EAX: 0, the error, or
//   the null device.
// ~CCDAudio (0x00615500): vtable 0x65d944; Close when a device is open
//   (EAX: Close's, or the null device).
//
// The parameter blocks' callback fields are uninitialized locals in the
// original (MCI_NOTIFY is not set, so they are not read); ours are 0.

#include "game/framework/win32_cdaudio_layout.h"
#include "game/debug_log.h"
#include "game/globals.h"
#include "game/texts.h"
#include "game/vtables.h"
#include "hooks.h"
#include "system/cd_audio.h"
#include "system/exceptions.h"
#include "system/media.h"
#include "system/windowing.h"

#include "msvc6/catch_match.h"
#include "game/call.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace s3re::game {

// Our replacements called here (S3RE_CALL, game/call.h).
void __fastcall Win32_ThrowMCIError(const char* text, const char* file, std::int32_t line,
                                    std::uint32_t code);  // framework/win32_throwers.cpp

namespace {

using framework::CCDAudio;
static_assert(sizeof(void*) != 4 || offsetof(CCDAudio, notified) == 0x14);

constexpr std::uint32_t kMciSet = 0x80d;
constexpr std::uint32_t kMciStop = 0x808;
constexpr std::uint32_t kMciStatus = 0x814;
constexpr std::uint32_t kMciSetTimeFormat = 0x400;  // MCI_SET_TIME_FORMAT
constexpr std::uint32_t kMciStatusItem = 0x100;     // MCI_STATUS_ITEM
constexpr std::uint32_t kFormatTmsf = 10;            // MCI_FORMAT_TMSF
constexpr std::uint32_t kStatusNumberOfTracks = 3;   // MCI_STATUS_NUMBER_OF_TRACKS
constexpr std::uint32_t kUnsupportedFunction = 0x106;  // MCIERR_UNSUPPORTED_FUNCTION
constexpr std::uint32_t kMessagePlay = 0x600;       // to the CD window: play (lParam: to << 16 | from)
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
constexpr std::uintptr_t kThrowMCIError = 0x006114f0;

using ThrowMCIErrorFn = void(__fastcall*)(const char* expression, const char* file, std::uint32_t line,
                                          std::uint32_t error);
using CDCountFn = std::uint32_t(__fastcall*)(void* self, void* edx);

// The MCI checks: an error (its low word) is thrown as CMCIException.
void CheckMci(std::uint32_t error, std::uint32_t line) {
    if ((error & kMciErrorMask) != 0) {
        S3RE_CALL(kThrowMCIError, Win32_ThrowMCIError)(texts::kErrorCheck.c_str(),
                                                                           texts::kCDAudioFile.c_str(), line, error);
    }
}

CCDAudio* AsCD(framework::CCDAudio* self) {
    return self;
}

std::uint32_t SendCommand(std::uint32_t device, std::uint32_t message, std::uint32_t flags, void* parameters) {
    return SendPlayerCommand(device, message, flags, parameters);
}

// DebugLog (0x428720) with the error. EAX: the error, which the game's
// DebugLog (a bare `ret` in the release build) leaves in EAX after the
// original's `push eax`; SetTimeFormatTMSF's EAX reaches Init's caller.
std::uint32_t LogError(const GameText& format, std::uint32_t error) {
    GameDebugLog(format, error);
    return error;
}

}  // namespace

using CDThisFn = void*(__fastcall*)(s3re::game::framework::CCDAudio* self, void* edx);
using CDValueFn = std::uint32_t(__fastcall*)(void* self, void* edx);
using CDPlayFn = std::uint32_t(__fastcall*)(void* self, void* edx, std::uint32_t from, std::uint32_t to);

void* __fastcall Win32_CCDAudio_Construct(s3re::game::framework::CCDAudio* self, void* edx);
std::uint32_t __fastcall Win32_CCDAudio_SetTimeFormatTMSF(s3re::game::framework::CCDAudio* self, void* edx);
std::uint32_t __fastcall Win32_CCDAudio_Play(s3re::game::framework::CCDAudio* self, void* edx, std::uint32_t from, std::uint32_t to);
void __fastcall Win32_CCDAudio_Stop(s3re::game::framework::CCDAudio* self, void* edx);
void __fastcall Win32_CCDAudio_DoStop(s3re::game::framework::CCDAudio* self, void* edx);
std::uint32_t __fastcall Win32_CCDAudio_GetTrackCount(s3re::game::framework::CCDAudio* self, void* edx);
std::uint32_t __fastcall Win32_CCDAudio_Open(s3re::game::framework::CCDAudio* self, void* edx);
std::uint32_t __fastcall Win32_CCDAudio_Close(s3re::game::framework::CCDAudio* self, void* edx);
void __fastcall Win32_CCDAudio_DoPlay(s3re::game::framework::CCDAudio* self, void* edx, std::uint32_t from, std::uint32_t to);
void __fastcall Win32_CCDAudio_Destroy(s3re::game::framework::CCDAudio* self, void* edx);

S3RE_HOOK(0x006154c0, Win32_CCDAudio_Construct, decltype(&Win32_CCDAudio_Construct), Original_Win32_CCDAudio_Construct, Win32_CCDAudio_Construct);

// Purpose: constructor of the CD music player (not opened yet).
void* __fastcall Win32_CCDAudio_Construct(s3re::game::framework::CCDAudio* self, void* /*edx*/) {
    return ::new (self) CCDAudio();
}

framework::CCDAudio::CCDAudio() : instance(nullptr), device(0), window(nullptr), notified(0) {  // (+0x10 is left)
    S3RE_ORIGINAL_VTABLE(this, kCCDAudio);
}

S3RE_HOOK(0x00615e60, Win32_CCDAudio_SetTimeFormatTMSF, decltype(&Win32_CCDAudio_SetTimeFormatTMSF), Original_Win32_CCDAudio_SetTimeFormatTMSF,
          Win32_CCDAudio_SetTimeFormatTMSF);

// Purpose: makes the device count in tracks (track/minute/second/frame), so
// that Play takes track numbers.
std::uint32_t __fastcall Win32_CCDAudio_SetTimeFormatTMSF(s3re::game::framework::CCDAudio* self, void* /*edx*/) {
    cd_audio::SetParameters parameters{nullptr, kFormatTmsf, 0};
    const std::uint32_t error = SendCommand(self->device, kMciSet, kMciSetTimeFormat, &parameters);
    if (error != 0) {
        return LogError(texts::kCDSetTimeFormatError, error);
    }
    return 0;
}

S3RE_HOOK(0x00615ea0, Win32_CCDAudio_Play, decltype(&Win32_CCDAudio_Play), Original_Win32_CCDAudio_Play, Win32_CCDAudio_Play);

// Purpose: asks the CD window's thread to play tracks `from` to `to`.
std::uint32_t __fastcall Win32_CCDAudio_Play(s3re::game::framework::CCDAudio* self, void* /*edx*/, std::uint32_t from, std::uint32_t to) {
    void* const window = self->window;
    if (window == nullptr) {
        return 0;
    }
    const std::uint32_t range = (to & 0xFFFF) << 16 | (from & 0xFFFF);
    return static_cast<std::uint32_t>(PostToWindow(window, kMessagePlay, 0, range));
}

S3RE_HOOK(0x00615f70, Win32_CCDAudio_Stop,decltype(&Win32_CCDAudio_Stop), Original_Win32_CCDAudio_Stop, Win32_CCDAudio_Stop);

// Purpose: asks the CD window's thread to stop the music.
void __fastcall Win32_CCDAudio_Stop(s3re::game::framework::CCDAudio* self, void* /*edx*/) {
    void* const window = self->window;
    if (window == nullptr) {
        return;
    }
    static_cast<std::uint32_t>(PostToWindow(window, kMessageStop, 0, 0));
}

S3RE_HOOK(0x00615f90, Win32_CCDAudio_DoStop,decltype(&Win32_CCDAudio_DoStop), Original_Win32_CCDAudio_DoStop, Win32_CCDAudio_DoStop);

// Purpose: stops the CD device (on the CD window's thread).
void __fastcall Win32_CCDAudio_DoStop(s3re::game::framework::CCDAudio* self, void* /*edx*/) {
    const std::uint32_t device = self->device;
    if (device == 0) {
        return;
    }
    const std::uint32_t error = SendCommand(device, kMciStop, 0, nullptr);
    if (error != 0) {
        LogError(texts::kCDStopError, error);
        return;
    }
}

S3RE_HOOK(0x00615fc0, Win32_CCDAudio_GetTrackCount, decltype(&Win32_CCDAudio_GetTrackCount), Original_Win32_CCDAudio_GetTrackCount,
          Win32_CCDAudio_GetTrackCount);

// Purpose: the number of tracks on the CD (0 if unknown).
std::uint32_t __fastcall Win32_CCDAudio_GetTrackCount(s3re::game::framework::CCDAudio* self, void* /*edx*/) {
    const std::uint32_t device = self->device;
    if (device == 0) {
        return 0;
    }
    cd_audio::StatusParameters parameters{nullptr, 0, kStatusNumberOfTracks, 0};
    const std::uint32_t error = SendCommand(device, kMciStatus, kMciStatusItem, &parameters);
    if (error == kUnsupportedFunction) {
        return 0;
    }
    if (error != 0) {
        GameDebugLog(texts::kCDGetTrackCountError, error);
        return 0;
    }
    return static_cast<std::uint32_t>(parameters.result);  // x64-ok: a number, no address
}

S3RE_HOOK(0x00615740, Win32_CCDAudio_Open, decltype(&Win32_CCDAudio_Open), Original_Win32_CCDAudio_Open, Win32_CCDAudio_Open);

// Purpose: opens the CD audio device (on GOG: _INMM.dll's track files);
// MCI notifications go to the hidden callback window.
std::uint32_t __fastcall Win32_CCDAudio_Open(s3re::game::framework::CCDAudio* self, void* /*edx*/) {
    cd_audio::OpenParameters parameters{self->window, 0, texts::kCDAudioDevice.c_str(), nullptr, nullptr};
    const std::uint32_t error = SendCommand(0, kMciOpen, kOpenTypeShareable, &parameters);
    CheckMci(error, kLineOpen);
    self->device = parameters.device;
    return parameters.device;
}

S3RE_HOOK(0x00615e20, Win32_CCDAudio_Close, decltype(&Win32_CCDAudio_Close), Original_Win32_CCDAudio_Close, Win32_CCDAudio_Close);

// Purpose: closes the CD audio device.
std::uint32_t __fastcall Win32_CCDAudio_Close(s3re::game::framework::CCDAudio* self, void* /*edx*/) {
    const std::uint32_t result = SendCommand(self->device, kMciClose, 0, nullptr);
    CheckMci(result, kLineClose);
    self->device = 0;
    return result;
}

S3RE_HOOK(0x00615ee0, Win32_CCDAudio_DoPlay,decltype(&Win32_CCDAudio_DoPlay), Original_Win32_CCDAudio_DoPlay, Win32_CCDAudio_DoPlay);

// Purpose: plays tracks `from` to `to` (on the CD window's thread, posted by
// Play); the window is told when the music ends.
void __fastcall Win32_CCDAudio_DoPlay(s3re::game::framework::CCDAudio* self, void* /*edx*/, std::uint32_t from, std::uint32_t to) {
    CCDAudio* const cd = self;
    if (cd->device == 0) {
        return;
    }
    cd_audio::PlayParameters parameters{cd->window, from & kTrackMask, (to + 1) & kTrackMask};
    std::uint32_t flags = cd->window != nullptr ? kMciNotify : 0;
    if (from != kNoTrack) {
        flags |= kMciFrom;
    }
    if (to != kNoTrack && to < self->GetTrackCount()) {
        flags |= kMciTo;
    }
    const std::uint32_t error = SendCommand(cd->device, kMciPlay, flags, &parameters);
    if (error != 0) {
        LogError(texts::kCDPlayError, error);
        return;
    }
}

S3RE_HOOK(0x00615500, Win32_CCDAudio_Destroy,decltype(&Win32_CCDAudio_Destroy), Original_Win32_CCDAudio_Destroy, Win32_CCDAudio_Destroy);

// Purpose: destructor of the CD music player (closes the device).
void __fastcall Win32_CCDAudio_Destroy(s3re::game::framework::CCDAudio* self, void* /*edx*/) {
    self->CCDAudio::~CCDAudio();
}

framework::CCDAudio::~CCDAudio() noexcept(false) {
    S3RE_ORIGINAL_VTABLE(this, kCCDAudio);
    if (device != 0) {
        Close();
    }
}

}  // namespace s3re::game
