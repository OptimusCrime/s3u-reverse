// The music player's commands (system/media.h); films and voices: host/films/film_player.cpp.

#include "system/media.h"

#include "host/cd_audio.h"

namespace s3re {

std::uint32_t SendPlayerCommand(std::uint32_t device, std::uint32_t message, std::uintptr_t flags, void* parameters) {
    return host_exe::CdAudioLoggedSendCommand(device, message, flags, reinterpret_cast<std::uintptr_t>(parameters));
}

}  // namespace s3re
