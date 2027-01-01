#pragma once

// What win32_exceptions.cpp offers the other files.

#include <cstdint>
#include <string>

namespace s3re::game {

void Lobby_ThrowDataError(const std::string* text, const std::string* file, std::int32_t line);
void Lobby_ThrowSyncError(const std::string* text, const std::string* file, std::int32_t line);
void Lobby_ThrowDataErrorFormatted(const std::string* text, const std::string* file, std::int32_t line,
                                   const char* format, ...);

}  // namespace s3re::game
