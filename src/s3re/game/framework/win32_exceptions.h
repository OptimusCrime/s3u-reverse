#pragma once

#include <cstdint>
#include <string>

namespace s3re::game {

void Lobby_ThrowDataError(const std::string* text, const std::string* file, int line);
void Lobby_ThrowSyncError(const std::string* text, const std::string* file, int line);
void Lobby_ThrowDataErrorFormatted(const std::string* text, const std::string* file, int line, const char* format, ...);

}  // namespace s3re::game
