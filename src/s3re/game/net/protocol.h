#pragma once

// The failed checks of the lobby's protocol (Dirk\protocol.cpp): each throws the lobby's data error, naming the source
// file and line.

#include "game/call.h"
#include "game/global_access.h"

#include <cstdint>
#include <string>

namespace s3re::game::protocol {

// A failed check of protocol.cpp: throws the lobby's data error.
[[noreturn]] void CheckFailed(const GameText& text, std::int32_t line);
// The same with another thrower, e.g. Lobby_ThrowSyncError.
using DataErrorThrower = void (*)(const std::string* text, const std::string* file, std::int32_t line);
[[noreturn]] void CheckFailedThrowing(DataErrorThrower thrower, const GameText& text, std::int32_t line);
// The same; first logs `format` with the values.
[[noreturn]] void CheckFailedFormatted(const GameText& text, std::int32_t line, const GameText& format,
                                       std::uint32_t a);
[[noreturn]] void CheckFailedFormatted(const GameText& text, std::int32_t line, const GameText& format, std::uint32_t a,
                                       std::uint32_t b);

}  // namespace s3re::game::protocol
