#pragma once

#include "game/global_access.h"

#include <cstdint>

namespace s3re::game {

[[noreturn]] void LobbyAssertFailed(const GameText& condition, std::int32_t line);

}  // namespace s3re::game
