#pragma once

// What lobby_socket_error.cpp offers the other files.

#include <cstdint>

namespace s3re::game {

void Lobby_ThrowSocketError(const char* condition, const char* file, std::int32_t line, std::int32_t code);

}  // namespace s3re::game
