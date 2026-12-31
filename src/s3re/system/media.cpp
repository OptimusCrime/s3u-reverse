// Films, voices and music through the system's player commands.
// Each function is the system's own, reached through the original's table of them (game/globals.h).

#include "system/media.h"

#include "game/globals.h"

namespace s3re {

std::uint32_t SendPlayerText(const char* command, char* returnString, std::uint32_t returnLength,
                             void* callbackWindow) {
    return game::g_importMciSendStringA.get()(command, returnString, returnLength, callbackWindow);
}
std::uint32_t SendPlayerCommand(std::uint32_t device, std::uint32_t message, std::uintptr_t flags, void* parameters) {
    return game::g_importMciSendCommandA.get()(device, message, flags, parameters);
}
int PlayerErrorText(std::uint32_t error, char* text, std::uint32_t size) {
    return game::g_importMciGetErrorStringA.get()(error, text, size);
}

}  // namespace s3re
