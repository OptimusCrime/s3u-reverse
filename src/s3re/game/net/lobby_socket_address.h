#pragma once

#include "game/class_types.h"

#include <cstdint>

namespace s3re::game {

void Lobby_AppendSizedBlock(framework::CLMGeneric* self, const void* bytes, std::uint32_t size);

}  // namespace s3re::game
