#pragma once

// What the emulated CD drive (cd_audio.cpp) needs from the system: the track files, their
// sound, and the MCI devices that aren't the CD drive.

#include "host/cd_audio.h"

#include <atomic>

namespace s3re::host_exe {

void SetGameFolder(const std::filesystem::path& gameDir);
bool TrackExists(int track);
// Plays MUSIC\TrackNN.ogg to its end or until `stop`; false when stopped.
bool PlayTrack(int track, const std::atomic<bool>& stop);
// A message to the game's window.
void TellWindow(void* window, std::uint32_t message, std::uintptr_t how, std::uintptr_t device);
std::uint32_t OtherDevice(std::uint32_t device, std::uint32_t message, std::uintptr_t flags, std::uintptr_t parameters);

// Into the log given to CdAudioSetup.
void CdAudioLog(const char* format, ...);

}  // namespace s3re::host_exe
