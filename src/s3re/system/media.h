#pragma once

// Films, voices and music.

#include <cstdint>
#include <string>

namespace s3re {

// Plays a film over the 640x480 screen the game has set for it. The window hears of its end (kNotifyMessage of
// system/cd_audio.h). 0, or the error (PlayerErrorText).
std::uint32_t PlayFilm(const std::string& path, void* window);
void CloseFilm();

// Plays a spoken briefing. 0, or the error.
std::uint32_t PlayVoice(const std::string& path);
void CloseVoice();

// A command to the music player, as numbers.
std::uint32_t SendPlayerCommand(std::uint32_t device, std::uint32_t message, std::uintptr_t flags, void* parameters);
// The text for an error of these.
int PlayerErrorText(std::uint32_t error, char* text, std::uint32_t size);

}  // namespace s3re
