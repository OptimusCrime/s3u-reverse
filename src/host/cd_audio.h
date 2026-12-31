#pragma once

// The CD music of the standalone host, in place of GOG's _INMM.dll (user
// decision 2026-12-12, docs/history/standalone_plan.md "Decisions").
//
// S3.EXE imports eight functions from _INMM.dll: mciGetErrorStringA,
// timeGetTime, timeBeginPeriod, timeEndPeriod, timeSetEvent, timeKillEvent,
// mciSendCommandA and mciSendStringA. GOG's DLL is winmm with an emulated
// "cdaudio" device that plays MUSIC/TrackNN.ogg. The host resolves seven of
// them to winmm itself and mciSendCommandA to SendCommand below, which
// emulates the cdaudio device the way Win32::CCDAudio uses it
// (src/s3re/game/framework/win32_cdaudio.cpp: MCI_OPEN of type "cdaudio",
// MCI_SET time format TMSF, MCI_STATUS number of tracks, MCI_PLAY from/to
// with MCI_NOTIFY to its window, MCI_STOP, MCI_CLOSE) and passes every
// other device to winmm.

#include <cstdint>
#include <filesystem>

namespace s3re::host_exe {

using LogFn = void (*)(const char* format, ...);

// The game folder (its MUSIC folder holds the tracks) and the host's log.
void CdAudioSetup(const std::filesystem::path& gameDir, LogFn log);

// mciSendCommandA with the emulated cdaudio device.
std::uint32_t CdAudioSendCommand(std::uint32_t device, std::uint32_t message, std::uintptr_t flags,
                                 std::uintptr_t parameters);

// A logging wrapper around `target` (ours or GOG's mciSendCommandA): every
// call with its parameters and result goes to the host's log as
// "mci: ...", so that runs with GOG's DLL (S3RE_GOG_INMM=1) and with ours
// can be compared.
using SendCommandFn = std::uint32_t (*)(std::uint32_t, std::uint32_t, std::uintptr_t, std::uintptr_t);
void CdAudioSetLoggedTarget(SendCommandFn target);
std::uint32_t CdAudioLoggedSendCommand(std::uint32_t device, std::uint32_t message, std::uintptr_t flags,
                                       std::uintptr_t parameters);

}  // namespace s3re::host_exe
