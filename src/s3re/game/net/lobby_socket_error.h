#pragma once

#include <cstdint>

namespace s3re::game {

void Lobby_ThrowSocketError(const char* condition, const char* file, int line, int code);

}  // namespace s3re::game
