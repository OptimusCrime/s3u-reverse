// Films, voices and music (system/media.h): our own players.

#include "system/media.h"

#include "host/cd_audio.h"
#include "host/films/film_player.h"

namespace s3re {

std::uint32_t SendPlayerText(const char* command, char* returnString, std::uint32_t returnLength,
                             void* callbackWindow) {
    return films::SendStringA(command, returnString, returnLength, callbackWindow);
}
std::uint32_t SendPlayerCommand(std::uint32_t device, std::uint32_t message, std::uintptr_t flags, void* parameters) {
    return host_exe::CdAudioLoggedSendCommand(device, message, flags, reinterpret_cast<std::uintptr_t>(parameters));
}
int PlayerErrorText(std::uint32_t error, char* text, std::uint32_t size) {
    return films::GetErrorStringA(error, text, size);
}

}  // namespace s3re
